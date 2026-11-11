#ifndef ASSETS_H
#define ASSETS_H

#include <string>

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

namespace assets {

// Locates an asset file across candidate directories
std::string resolve_path(const std::string& filename);

// Loads an image (cached internally; callers should NOT free it)
SDL_Surface* get_image(const std::string& filename);

// Loads an image with a specific colorkey (e.g. green 0,255,0 or pink)
SDL_Surface* get_image_keyed(const std::string& filename, Uint8 r, Uint8 g, Uint8 b);

// Returns a cached TTF font at the given point size
TTF_Font* get_font(const std::string& font_name, int pt_size);

// Standard convenience font getters
TTF_Font* font_title(int pt_size);
TTF_Font* font_text(int pt_size);
TTF_Font* font_bold(int pt_size);

// Cleans up all cached textures and fonts
void clear();

} // namespace assets

#endif // ASSETS_H
