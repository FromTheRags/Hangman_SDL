#ifndef RENDERER_H
#define RENDERER_H

#include <string>
#include <vector>
#include <set>

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

namespace renderer {

// Standard unified resolution (logical size; SDL scales it to the window with letterboxing)
const int SCREEN_WIDTH  = 950;
const int SCREEN_HEIGHT = 600;

// Colors (RGBA)
const SDL_Color COLOR_WHITE    = {255, 255, 255, 255};
const SDL_Color COLOR_BLACK    = {0, 0, 0, 255};
const SDL_Color COLOR_GOLD     = {245, 215, 110, 255};
const SDL_Color COLOR_GREEN    = {100, 225, 120, 255};
const SDL_Color COLOR_RED      = {235, 75, 75, 255};
const SDL_Color COLOR_GRAY     = {180, 190, 205, 255};
const SDL_Color COLOR_ORANGE   = {255, 140, 40, 255};
const SDL_Color COLOR_INDIGO   = {10, 206, 212, 255};

// Window and renderer management
bool init_video(int width, int height, const char* title);
void shutdown();
SDL_Renderer* get_renderer();
void set_title(const std::string& title);
void present();
bool is_fullscreen();
void toggle_fullscreen();

// Handles events shared by every screen (fullscreen shortcut, window exposure, mouse coordinates).
// Mouse positions are converted to the 950x600 logical space. Returns true when the current
// screen should be redrawn.
bool handle_common_event(SDL_Event& event);

// Drawing helpers (everything is drawn on a persistent 950x600 canvas)
void blit(SDL_Texture* src, int x, int y);
void fill(Uint8 r, Uint8 g, Uint8 b);
void fill_rect(int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b);
void draw_rect(int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b, int border_width = 1);

// UTF-8 Text rendering
int  text_width(TTF_Font* font, const std::string& text);
void draw_text(TTF_Font* font, const std::string& text, SDL_Color color, int x, int y);
void draw_text_centered(TTF_Font* font, const std::string& text, SDL_Color color, int center_x, int top_y);
void draw_text_right(TTF_Font* font, const std::string& text, SDL_Color color, int right_x, int top_y);

// Utility
bool point_in_rect(int x, int y, int rx, int ry, int rw, int rh);
bool point_in_rect(int x, int y, const SDL_Rect& r);

// Keyboard layout
struct KeyInfo {
    char letter;
    SDL_Rect rect; // Screen hitbox
};

const std::vector<KeyInfo>& get_keyboard_keys();
char get_clicked_key(int mouse_x, int mouse_y);
void draw_keyboard(const std::set<std::string>& correct, const std::set<std::string>& wrong);
void draw_word_slots(TTF_Font* font, const std::vector<std::string>& secret_chars, const std::set<std::string>& guessed, int center_x, int top_y, int max_w);

} // namespace renderer

#endif // RENDERER_H
