#include "renderer.h"
#include "assets.h"
#include "utf8_utils.h"
#include <iostream>
#include <algorithm>
#include <vector>

namespace renderer {

static SDL_Window*   s_window = nullptr;
static SDL_Renderer* s_renderer = nullptr;
static TTF_TextEngine* s_text_engine = nullptr;

// Persistent 950x600 canvas: every screen is drawn on it, then it is presented
// to the window with letterboxing (SDL logical presentation).
static SDL_Texture* s_canvas = nullptr;

SDL_Renderer* get_renderer() {
    return s_renderer;
}

// Makes the canvas the current render target (drawing calls start from here).
static bool begin_canvas() {
    if (!s_renderer || !s_canvas) return false;
    if (SDL_GetRenderTarget(s_renderer) != s_canvas) {
        SDL_SetRenderTarget(s_renderer, s_canvas);
    }
    return true;
}

// Draws the canvas into the window. The render target is left on the window so that
// SDL can convert mouse coordinates (SDL_ConvertEventToRenderCoordinates).
static void present_canvas() {
    if (!s_renderer || !s_canvas) return;
    SDL_SetRenderTarget(s_renderer, nullptr);
    SDL_SetRenderDrawColor(s_renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(s_renderer);
    SDL_RenderTexture(s_renderer, s_canvas, nullptr, nullptr);
    SDL_RenderPresent(s_renderer);
}

bool is_fullscreen() {
    return s_window && (SDL_GetWindowFlags(s_window) & SDL_WINDOW_FULLSCREEN) != 0;
}

void toggle_fullscreen() {
    if (!s_window) return;
    SDL_SetWindowFullscreen(s_window, !is_fullscreen());
}

void set_title(const std::string& title) {
    if (s_window) SDL_SetWindowTitle(s_window, title.c_str());
}

bool handle_common_event(SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        case SDL_EVENT_WINDOW_RESTORED:
        case SDL_EVENT_RENDER_TARGETS_RESET:
        case SDL_EVENT_RENDER_DEVICE_RESET:
            // Show the current canvas again (the back buffer content is undefined after a resize)
            present_canvas();
            return true;

        case SDL_EVENT_KEY_DOWN:
            if (event.key.key == SDLK_F11 ||
                ((event.key.mod & SDL_KMOD_ALT) &&
                 (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER))) {
                if (!event.key.repeat) toggle_fullscreen();
                return true;
            }
            break;

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
        case SDL_EVENT_MOUSE_MOTION:
            // Window coordinates -> logical 950x600 coordinates (letterboxing aware)
            if (s_renderer) {
                SDL_SetRenderTarget(s_renderer, nullptr);
                SDL_ConvertEventToRenderCoordinates(s_renderer, &event);
            }
            break;

        default:
            break;
    }
    return false;
}

bool init_video(int width, int height, const char* title) {
    if (!SDL_CreateWindowAndRenderer(title, width, height, SDL_WINDOW_RESIZABLE, &s_window, &s_renderer)) {
        std::cerr << "Unable to create window/renderer: " << SDL_GetError() << std::endl;
        return false;
    }

    SDL_SetRenderVSync(s_renderer, 1);
    SDL_SetRenderLogicalPresentation(s_renderer, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetWindowMinimumSize(s_window, 480, 320);

    s_canvas = SDL_CreateTexture(s_renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                 SCREEN_WIDTH, SCREEN_HEIGHT);
    if (!s_canvas) {
        std::cerr << "Unable to create canvas texture: " << SDL_GetError() << std::endl;
        shutdown();
        return false;
    }

    s_text_engine = TTF_CreateRendererTextEngine(s_renderer);
    if (!s_text_engine) {
        std::cerr << "Unable to create text engine: " << SDL_GetError() << std::endl;
        shutdown();
        return false;
    }

    // Text input events (SDL_EVENT_TEXT_INPUT) deliver typed characters as UTF-8
    SDL_StartTextInput(s_window);

    SDL_Surface* icon = assets::load_surface("pendu_caption.bmp");
    if (icon) {
        SDL_SetWindowIcon(s_window, icon);
        SDL_DestroySurface(icon);
    }

    return true;
}

void shutdown() {
    if (s_text_engine) {
        TTF_DestroyRendererTextEngine(s_text_engine);
        s_text_engine = nullptr;
    }
    if (s_canvas) {
        SDL_DestroyTexture(s_canvas);
        s_canvas = nullptr;
    }
    if (s_renderer) {
        SDL_DestroyRenderer(s_renderer);
        s_renderer = nullptr;
    }
    if (s_window) {
        SDL_DestroyWindow(s_window);
        s_window = nullptr;
    }
}

void present() {
    if (!begin_canvas()) return;
    present_canvas();
}

void blit(SDL_Texture* src, int x, int y) {
    if (!src || !begin_canvas()) return;
    float w = 0.0f, h = 0.0f;
    SDL_GetTextureSize(src, &w, &h);
    SDL_FRect dst = {(float)x, (float)y, w, h};
    SDL_RenderTexture(s_renderer, src, nullptr, &dst);
}

void fill(Uint8 r, Uint8 g, Uint8 b) {
    if (!begin_canvas()) return;
    SDL_SetRenderDrawColor(s_renderer, r, g, b, SDL_ALPHA_OPAQUE);
    SDL_RenderClear(s_renderer);
}

void fill_rect(int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b) {
    if (w <= 0 || h <= 0 || !begin_canvas()) return;
    SDL_FRect rect = {(float)x, (float)y, (float)w, (float)h};
    SDL_SetRenderDrawColor(s_renderer, r, g, b, SDL_ALPHA_OPAQUE);
    SDL_RenderFillRect(s_renderer, &rect);
}

void draw_rect(int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b, int border_width) {
    if (border_width <= 0 || w <= 0 || h <= 0) return;
    // Top
    fill_rect(x, y, w, border_width, r, g, b);
    // Bottom
    fill_rect(x, y + h - border_width, w, border_width, r, g, b);
    // Left
    fill_rect(x, y + border_width, border_width, h - 2 * border_width, r, g, b);
    // Right
    fill_rect(x + w - border_width, y + border_width, border_width, h - 2 * border_width, r, g, b);
}

int text_width(TTF_Font* font, const std::string& text) {
    int w = 0, h = 0;
    if (font && !text.empty()) {
        TTF_GetStringSize(font, text.c_str(), 0, &w, &h);
    }
    return w;
}

void draw_text(TTF_Font* font, const std::string& text, SDL_Color color, int x, int y) {
    if (!font || !s_text_engine || text.empty() || !begin_canvas()) return;
    TTF_Text* t = TTF_CreateText(s_text_engine, font, text.c_str(), 0);
    if (!t) return;
    TTF_SetTextColor(t, color.r, color.g, color.b, color.a);
    TTF_DrawRendererText(t, (float)x, (float)y);
    TTF_DestroyText(t);
}

void draw_text_centered(TTF_Font* font, const std::string& text, SDL_Color color, int center_x, int top_y) {
    if (!font || text.empty()) return;
    draw_text(font, text, color, center_x - text_width(font, text) / 2, top_y);
}

void draw_text_right(TTF_Font* font, const std::string& text, SDL_Color color, int right_x, int top_y) {
    if (!font || text.empty()) return;
    draw_text(font, text, color, right_x - text_width(font, text), top_y);
}

bool point_in_rect(int x, int y, int rx, int ry, int rw, int rh) {
    return (x >= rx && x <= rx + rw && y >= ry && y <= ry + rh);
}

bool point_in_rect(int x, int y, const SDL_Rect& r) {
    return point_in_rect(x, y, r.x, r.y, r.w, r.h);
}

// Pixel-perfect virtual keyboard keys layout matching clavier.bmp placed at (330, 420)
// clavier.bmp: width 600, height 154. Key size: 52x42.
static const std::vector<KeyInfo> s_keyboard_keys = {
    // Row 1 (A Z E R T Y U I O P)
    {'A', {343, 430, 52, 42}},
    {'Z', {401, 430, 52, 42}},
    {'E', {459, 430, 52, 42}},
    {'R', {517, 430, 52, 42}},
    {'T', {575, 430, 52, 42}},
    {'Y', {633, 430, 52, 42}},
    {'U', {691, 430, 52, 42}},
    {'I', {749, 430, 52, 42}},
    {'O', {807, 430, 52, 42}},
    {'P', {865, 430, 52, 42}},
    // Row 2 (Q S D F G H J K L M)
    {'Q', {343, 478, 52, 42}},
    {'S', {401, 478, 52, 42}},
    {'D', {459, 478, 52, 42}},
    {'F', {517, 478, 52, 42}},
    {'G', {575, 478, 52, 42}},
    {'H', {633, 478, 52, 42}},
    {'J', {691, 478, 52, 42}},
    {'K', {749, 478, 52, 42}},
    {'L', {807, 478, 52, 42}},
    {'M', {865, 478, 52, 42}},
    // Row 3 (W X C V B N)
    {'W', {459, 526, 52, 42}},
    {'X', {517, 526, 52, 42}},
    {'C', {575, 526, 52, 42}},
    {'V', {633, 526, 52, 42}},
    {'B', {691, 526, 52, 42}},
    {'N', {749, 526, 52, 42}}
};

const std::vector<KeyInfo>& get_keyboard_keys() {
    return s_keyboard_keys;
}

char get_clicked_key(int mouse_x, int mouse_y) {
    for (const auto& k : s_keyboard_keys) {
        if (point_in_rect(mouse_x, mouse_y, k.rect)) {
            return k.letter;
        }
    }
    return 0;
}

void draw_keyboard(const std::set<std::string>& correct, const std::set<std::string>& wrong) {
    SDL_Texture* kbd = assets::get_image("clavier.bmp");
    if (kbd) {
        blit(kbd, 330, 420);
    }

    TTF_Font* font_key = assets::font_bold(22);

    for (const auto& k : s_keyboard_keys) {
        std::string l_str(1, k.letter);
        if (correct.count(l_str)) {
            // Emerald Green stylish keycap
            fill_rect(k.rect.x, k.rect.y, k.rect.w, k.rect.h, 28, 145, 68);
            draw_rect(k.rect.x, k.rect.y, k.rect.w, k.rect.h, 70, 225, 115, 2);
            // Highlight bevel
            fill_rect(k.rect.x + 2, k.rect.y + 2, k.rect.w - 4, 1, 140, 245, 175);
            // Centered letter in crisp white
            draw_text_centered(font_key, l_str, COLOR_WHITE, k.rect.x + k.rect.w / 2, k.rect.y + 7);
        } else if (wrong.count(l_str)) {
            // Muted dark crimson / slate keycap
            fill_rect(k.rect.x, k.rect.y, k.rect.w, k.rect.h, 85, 25, 30);
            draw_rect(k.rect.x, k.rect.y, k.rect.w, k.rect.h, 175, 55, 60, 2);
            fill_rect(k.rect.x + 2, k.rect.y + 2, k.rect.w - 4, 1, 215, 100, 105);
            // Dimmed letter
            SDL_Color dim_col = {180, 145, 150, 255};
            draw_text_centered(font_key, l_str, dim_col, k.rect.x + k.rect.w / 2, k.rect.y + 7);
        }
    }
}

void draw_word_slots(TTF_Font* font, const std::vector<std::string>& secret_chars, const std::set<std::string>& guessed, int center_x, int top_y, int max_w) {
    if (secret_chars.empty() || !font) return;

    size_t count = secret_chars.size();
    int slot_h = 44;
    int gap = 6;

    // Dynamically calculate slot width based on letter count and available space
    int slot_w = (max_w - (int)(count - 1) * gap) / (int)count;
    if (slot_w > 44) slot_w = 44;
    if (slot_w < 22) slot_w = 22;

    int total_w = (int)count * slot_w + (int)(count - 1) * gap;
    int start_x = center_x - total_w / 2;

    for (size_t i = 0; i < count; ++i) {
        int x = start_x + (int)i * (slot_w + gap);
        int y = top_y;

        const std::string& ch = secret_chars[i];
        bool revealed = false;
        for (const auto& g : guessed) {
            if (utf8::letters_match(ch, g)) {
                revealed = true;
                break;
            }
        }

        // Draw card slot box
        fill_rect(x, y, slot_w, slot_h, 20, 28, 44);
        draw_rect(x, y, slot_w, slot_h, 150, 125, 70, 2);

        if (revealed) {
            // Adaptive font so letter never exceeds the slot width
            TTF_Font* render_font = font;
            if (slot_w < 28) {
                render_font = assets::font_bold(20);
            } else if (slot_w < 36) {
                render_font = assets::font_bold(26);
            }
            draw_text_centered(render_font, ch, COLOR_WHITE, x + slot_w / 2, y + 4);
        } else {
            // Draw golden underline slot
            fill_rect(x + 4, y + slot_h - 8, slot_w - 8, 3, 245, 205, 50);
        }
    }
}

} // namespace renderer
