#include "renderer.h"
#include "assets.h"
#include "utf8_utils.h"
#include <iostream>
#include <algorithm>
#include <vector>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <SDL_syswm.h>

static WNDPROC s_original_wndproc = nullptr;

static LRESULT CALLBACK GameWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (s_original_wndproc) {
        return CallWindowProc(s_original_wndproc, hwnd, uMsg, wParam, lParam);
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

static void hook_window_maximize() {
    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    HWND hwnd = nullptr;
    if (SDL_GetWMInfo(&info)) {
        hwnd = info.window;
    }
    if (!hwnd) {
        hwnd = GetActiveWindow();
    }
    if (hwnd) {
        WNDPROC current_wndproc = (WNDPROC)GetWindowLongPtr(hwnd, GWLP_WNDPROC);
        if (current_wndproc != (WNDPROC)GameWndProc) {
            s_original_wndproc = current_wndproc;
            SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)GameWndProc);
        }
        LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);
        style |= WS_MAXIMIZEBOX | WS_THICKFRAME;
        SetWindowLongPtr(hwnd, GWL_STYLE, style);
        SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }
}
#endif

namespace renderer {

SDL_Surface* g_screen = nullptr;
static SDL_Surface* s_real_screen = nullptr;
static bool s_fullscreen = false;
static int s_window_width = SCREEN_WIDTH;
static int s_window_height = SCREEN_HEIGHT;

static float s_scale = 1.0f;
static int s_view_w = SCREEN_WIDTH;
static int s_view_h = SCREEN_HEIGHT;
static int s_offset_x = 0;
static int s_offset_y = 0;

static void update_viewport() {
    // Always trust the surface actually granted by SDL: the requested size may differ
    // (fullscreen mode adjustment, window manager constraints...).
    if (s_real_screen) {
        s_window_width = s_real_screen->w;
        s_window_height = s_real_screen->h;
    }
    if (s_window_width <= 0 || s_window_height <= 0) return;
    float sx = (float)s_window_width / (float)SCREEN_WIDTH;
    float sy = (float)s_window_height / (float)SCREEN_HEIGHT;
    s_scale = std::min(sx, sy);
    s_view_w = (int)(SCREEN_WIDTH * s_scale);
    s_view_h = (int)(SCREEN_HEIGHT * s_scale);
    s_offset_x = (s_window_width - s_view_w) / 2;
    s_offset_y = (s_window_height - s_view_h) / 2;
}

// Nearest-neighbour scaling of one row/pixel type. T must match the destination bytes-per-pixel.
template <typename T>
static void scale_rows(const SDL_Surface* src, SDL_Surface* dst, int ox, int oy, int dw, int dh) {
    const int sw = src->w;
    const int sh = src->h;
    const Uint8* src_base = static_cast<const Uint8*>(src->pixels);
    Uint8* dst_base = static_cast<Uint8*>(dst->pixels);

    std::vector<int> x_map(dw);
    for (int x = 0; x < dw; ++x) {
        x_map[x] = (x * sw) / dw;
    }

    for (int y = 0; y < dh; ++y) {
        int sy = (y * sh) / dh;
        const T* s_row = reinterpret_cast<const T*>(src_base + sy * src->pitch);
        T* d_row = reinterpret_cast<T*>(dst_base + (oy + y) * dst->pitch) + ox;
        for (int x = 0; x < dw; ++x) {
            d_row[x] = s_row[x_map[x]];
        }
    }
}

static void scale_canvas_to_screen(SDL_Surface* src, SDL_Surface* dst, int ox, int oy, int dw, int dh) {
    if (!src || !dst || dw <= 0 || dh <= 0) return;

    // Never write outside of the destination surface.
    if (ox < 0 || oy < 0 || ox + dw > dst->w || oy + dh > dst->h) return;

    const int bpp = dst->format->BytesPerPixel;
    if (bpp != 2 && bpp != 4) return;

    // The canvas is 32-bit; if the window ended up with another pixel format (16-bit fallback),
    // convert first so that raw pixel copies stay valid.
    SDL_Surface* converted = nullptr;
    SDL_Surface* source = src;
    if (src->format->BytesPerPixel != bpp) {
        converted = SDL_ConvertSurface(src, dst->format, SDL_SWSURFACE);
        if (!converted) return;
        source = converted;
    }

    if (SDL_MUSTLOCK(dst)) SDL_LockSurface(dst);
    if (SDL_MUSTLOCK(source)) SDL_LockSurface(source);

    if (bpp == 4) {
        scale_rows<Uint32>(source, dst, ox, oy, dw, dh);
    } else {
        scale_rows<Uint16>(source, dst, ox, oy, dw, dh);
    }

    if (SDL_MUSTLOCK(source)) SDL_UnlockSurface(source);
    if (SDL_MUSTLOCK(dst)) SDL_UnlockSurface(dst);

    if (converted) SDL_FreeSurface(converted);
}

bool is_fullscreen() {
    return s_fullscreen;
}

void toggle_fullscreen() {
    s_fullscreen = !s_fullscreen;
    Uint32 flags = SDL_HWSURFACE | SDL_DOUBLEBUF | SDL_RESIZABLE | (s_fullscreen ? SDL_FULLSCREEN : 0);
    SDL_Surface* new_screen = SDL_SetVideoMode(s_window_width, s_window_height, 32, flags);
    if (!new_screen) {
        flags = SDL_SWSURFACE | SDL_RESIZABLE | (s_fullscreen ? SDL_FULLSCREEN : 0);
        new_screen = SDL_SetVideoMode(s_window_width, s_window_height, 16, flags);
    }
    if (new_screen) {
        s_real_screen = new_screen;
        update_viewport();
#if defined(_WIN32)
        hook_window_maximize();
#endif
    } else {
        s_fullscreen = !s_fullscreen; // revert if failed
    }
}

bool handle_common_event(SDL_Event& event) {
    if (event.type == SDL_VIDEORESIZE) {
        int new_w = std::max(480, (int)event.resize.w);
        int new_h = std::max(320, (int)event.resize.h);
        s_window_width = new_w;
        s_window_height = new_h;
        Uint32 flags = SDL_HWSURFACE | SDL_DOUBLEBUF | SDL_RESIZABLE | (s_fullscreen ? SDL_FULLSCREEN : 0);
        SDL_Surface* new_screen = SDL_SetVideoMode(new_w, new_h, 32, flags);
        if (!new_screen) {
            flags = SDL_SWSURFACE | SDL_RESIZABLE | (s_fullscreen ? SDL_FULLSCREEN : 0);
            new_screen = SDL_SetVideoMode(new_w, new_h, 16, flags);
        }
        if (new_screen) {
            s_real_screen = new_screen;
            update_viewport();
#if defined(_WIN32)
            hook_window_maximize();
#endif
        }
        return true; // Force redraw of current frame with new dimensions
    }

    if (event.type == SDL_KEYDOWN) {
        if (event.key.keysym.sym == SDLK_F11 || 
            ((event.key.keysym.mod & KMOD_ALT) && 
             (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER))) {
            toggle_fullscreen();
            return true;
        }
    }

    // Map mouse click and motion coordinates to 950x600 virtual canvas space
    if (event.type == SDL_MOUSEBUTTONDOWN || event.type == SDL_MOUSEBUTTONUP) {
        int vx = (int)((event.button.x - s_offset_x) / s_scale);
        int vy = (int)((event.button.y - s_offset_y) / s_scale);
        event.button.x = (Uint16)std::clamp(vx, 0, SCREEN_WIDTH - 1);
        event.button.y = (Uint16)std::clamp(vy, 0, SCREEN_HEIGHT - 1);
    } else if (event.type == SDL_MOUSEMOTION) {
        int vx = (int)((event.motion.x - s_offset_x) / s_scale);
        int vy = (int)((event.motion.y - s_offset_y) / s_scale);
        event.motion.x = (Uint16)std::clamp(vx, 0, SCREEN_WIDTH - 1);
        event.motion.y = (Uint16)std::clamp(vy, 0, SCREEN_HEIGHT - 1);
    }

    return false;
}

bool init_video(int width, int height, const char* title) {
    s_window_width = width;
    s_window_height = height;
    s_fullscreen = false; // Launch in WINDOWED mode by default

    if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL_InitSubSystem(VIDEO) failed: " << SDL_GetError() << std::endl;
        return false;
    }

    SDL_Surface* icon = assets::get_image("pendu_caption.bmp");
    if (icon) {
        SDL_WM_SetIcon(icon, nullptr);
    }
    SDL_WM_SetCaption(title, nullptr);

    // Create 950x600 virtual drawing canvas
    if (!g_screen) {
        g_screen = SDL_CreateRGBSurface(SDL_SWSURFACE, SCREEN_WIDTH, SCREEN_HEIGHT, 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0);
    }

    // Create physical window in windowed mode with standard resizing controls
    Uint32 flags = SDL_HWSURFACE | SDL_DOUBLEBUF | SDL_RESIZABLE;
    s_real_screen = SDL_SetVideoMode(width, height, 32, flags);
    if (!s_real_screen) {
        flags = SDL_SWSURFACE | SDL_RESIZABLE;
        s_real_screen = SDL_SetVideoMode(width, height, 16, flags);
    }

    if (!s_real_screen || !g_screen) {
        std::cerr << "Unable to set video mode: " << SDL_GetError() << std::endl;
        return false;
    }

    update_viewport();

#if defined(_WIN32)
    hook_window_maximize();
#endif

    return true;
}

void shutdown() {
    if (g_screen) {
        SDL_FreeSurface(g_screen);
        g_screen = nullptr;
    }
    // s_real_screen is owned by SDL (released by SDL_Quit), never freed manually.
    s_real_screen = nullptr;
}

void resize(int width, int height) {
    (void)width;
    (void)height;
    // Logical canvas is always fixed at 950x600; physical window handles resizing cleanly without resets!
}

void present() {
    if (!g_screen || !s_real_screen) return;

    if (s_window_width == SCREEN_WIDTH && s_window_height == SCREEN_HEIGHT) {
        SDL_BlitSurface(g_screen, nullptr, s_real_screen, nullptr);
    } else {
        // Clear black bars if aspect ratio doesn't perfectly match
        if (s_offset_x > 0) {
            SDL_Rect left_bar = {0, 0, (Uint16)s_offset_x, (Uint16)s_real_screen->h};
            SDL_Rect right_bar = {(Sint16)(s_offset_x + s_view_w), 0, (Uint16)(s_real_screen->w - (s_offset_x + s_view_w)), (Uint16)s_real_screen->h};
            SDL_FillRect(s_real_screen, &left_bar, 0);
            SDL_FillRect(s_real_screen, &right_bar, 0);
        }
        if (s_offset_y > 0) {
            SDL_Rect top_bar = {0, 0, (Uint16)s_real_screen->w, (Uint16)s_offset_y};
            SDL_Rect bottom_bar = {0, (Sint16)(s_offset_y + s_view_h), (Uint16)s_real_screen->w, (Uint16)(s_real_screen->h - (s_offset_y + s_view_h))};
            SDL_FillRect(s_real_screen, &top_bar, 0);
            SDL_FillRect(s_real_screen, &bottom_bar, 0);
        }
        scale_canvas_to_screen(g_screen, s_real_screen, s_offset_x, s_offset_y, s_view_w, s_view_h);
    }
    SDL_Flip(s_real_screen);
}

void blit(SDL_Surface* src, int x, int y) {
    if (!src || !g_screen) return;
    SDL_Rect dst;
    dst.x = static_cast<Sint16>(x);
    dst.y = static_cast<Sint16>(y);
    SDL_BlitSurface(src, nullptr, g_screen, &dst);
}

void blit_rect(SDL_Surface* src, const SDL_Rect* src_rect, int x, int y) {
    if (!src || !g_screen) return;
    SDL_Rect dst;
    dst.x = static_cast<Sint16>(x);
    dst.y = static_cast<Sint16>(y);
    SDL_BlitSurface(src, const_cast<SDL_Rect*>(src_rect), g_screen, &dst);
}

void fill(Uint8 r, Uint8 g, Uint8 b) {
    if (!g_screen) return;
    Uint32 color = SDL_MapRGB(g_screen->format, r, g, b);
    SDL_FillRect(g_screen, nullptr, color);
}

void fill_rect(int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b) {
    if (!g_screen || w <= 0 || h <= 0) return;
    SDL_Rect rect;
    rect.x = static_cast<Sint16>(x);
    rect.y = static_cast<Sint16>(y);
    rect.w = static_cast<Uint16>(w);
    rect.h = static_cast<Uint16>(h);
    Uint32 color = SDL_MapRGB(g_screen->format, r, g, b);
    SDL_FillRect(g_screen, &rect, color);
}

void draw_rect(int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b, int border_width) {
    if (!g_screen || border_width <= 0 || w <= 0 || h <= 0) return;
    // Top
    fill_rect(x, y, w, border_width, r, g, b);
    // Bottom
    fill_rect(x, y + h - border_width, w, border_width, r, g, b);
    // Left
    fill_rect(x, y + border_width, border_width, h - 2 * border_width, r, g, b);
    // Right
    fill_rect(x + w - border_width, y + border_width, border_width, h - 2 * border_width, r, g, b);
}

void draw_text(TTF_Font* font, const std::string& text, SDL_Color color, int x, int y) {
    if (!font || !g_screen || text.empty()) return;
    SDL_Surface* text_surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (text_surf) {
        SDL_Rect dst;
        dst.x = static_cast<Sint16>(x);
        dst.y = static_cast<Sint16>(y);
        SDL_BlitSurface(text_surf, nullptr, g_screen, &dst);
        SDL_FreeSurface(text_surf);
    }
}

void draw_text_centered(TTF_Font* font, const std::string& text, SDL_Color color, int center_x, int top_y) {
    if (!font || !g_screen || text.empty()) return;
    int w = 0, h = 0;
    TTF_SizeUTF8(font, text.c_str(), &w, &h);
    draw_text(font, text, color, center_x - w / 2, top_y);
}

void draw_text_right(TTF_Font* font, const std::string& text, SDL_Color color, int right_x, int top_y) {
    if (!font || !g_screen || text.empty()) return;
    int w = 0, h = 0;
    TTF_SizeUTF8(font, text.c_str(), &w, &h);
    draw_text(font, text, color, right_x - w, top_y);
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
    SDL_Surface* kbd = assets::get_image("clavier.bmp");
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
            SDL_Color dim_col = {180, 145, 150};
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
