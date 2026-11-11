#ifndef RENDERER_H
#define RENDERER_H

#include <string>
#include <vector>
#include <set>

#if defined(__APPLE__)
    #include <SDL/SDL.h>
    #include <SDL/SDL_ttf.h>
#elif defined(__linux__) || defined(__unix__)
    #if __has_include(<SDL/SDL.h>)
        #include <SDL/SDL.h>
    #else
        #include <SDL.h>
    #endif
    #if __has_include(<SDL/SDL_ttf.h>)
        #include <SDL/SDL_ttf.h>
    #else
        #include <SDL_ttf.h>
    #endif
#else
    #if __has_include(<SDL/SDL.h>)
        #include <SDL/SDL.h>
    #else
        #include <SDL.h>
    #endif
    #if __has_include(<SDL/SDL_ttf.h>)
        #include <SDL/SDL_ttf.h>
    #else
        #include <SDL_ttf.h>
    #endif
#endif

namespace renderer {

extern SDL_Surface* g_screen;

// Standard unified resolution
const int SCREEN_WIDTH  = 950;
const int SCREEN_HEIGHT = 600;

// Colors
const SDL_Color COLOR_WHITE    = {255, 255, 255};
const SDL_Color COLOR_BLACK    = {0, 0, 0};
const SDL_Color COLOR_GOLD     = {245, 215, 110};
const SDL_Color COLOR_GREEN    = {100, 225, 120};
const SDL_Color COLOR_RED      = {235, 75, 75};
const SDL_Color COLOR_GRAY     = {180, 190, 205};
const SDL_Color COLOR_ORANGE   = {255, 140, 40};
const SDL_Color COLOR_INDIGO   = {10, 206, 212};

// Window and screen management
bool init_video(int width, int height, const char* title);
void shutdown();
void resize(int width, int height);
void present();
bool is_fullscreen();
void toggle_fullscreen();
bool handle_common_event(SDL_Event& event);

// Drawing helpers
void blit(SDL_Surface* src, int x, int y);
void blit_rect(SDL_Surface* src, const SDL_Rect* src_rect, int x, int y);
void fill(Uint8 r, Uint8 g, Uint8 b);
void fill_rect(int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b);
void draw_rect(int x, int y, int w, int h, Uint8 r, Uint8 g, Uint8 b, int border_width = 1);

// UTF-8 Text rendering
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
