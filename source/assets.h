#ifndef ASSETS_H
#define ASSETS_H

#include <string>

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

namespace assets {

// Resolves a resource file name against the known asset directories.
std::string resolve_path(const std::string& filename);

// Loads (and caches) a BMP image as a GPU texture of the main renderer.
SDL_Texture* get_image(const std::string& filename);

// Loads a BMP image as a SDL surface (not cached, caller owns it with SDL_DestroySurface).
SDL_Surface* load_surface(const std::string& filename);

// Loads (and caches) a font.
TTF_Font* get_font(const std::string& font_name, int pt_size);

// Shortcuts for the three bundled fonts
TTF_Font* font_title(int pt_size);
TTF_Font* font_text(int pt_size);
TTF_Font* font_bold(int pt_size);

// Frees every cached texture and font (call before renderer::shutdown() and TTF_Quit()).
void clear();

} // namespace assets

#endif // ASSETS_H
