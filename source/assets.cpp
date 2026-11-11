#include "assets.h"
#include "renderer.h"
#include <unordered_map>
#include <vector>
#include <cstdio>
#include <iostream>

namespace assets {

static std::unordered_map<std::string, SDL_Texture*> g_image_cache;
static std::unordered_map<std::string, TTF_Font*> g_font_cache;

static bool file_exists(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (f) {
        fclose(f);
        return true;
    }
    return false;
}

static std::string strip_dir(const std::string& path) {
    size_t pos = path.find_last_of("/\\");
    if (pos != std::string::npos) {
        return path.substr(pos + 1);
    }
    return path;
}

static std::string replace_extension(const std::string& path, const std::string& new_ext) {
    size_t dot = path.find_last_of('.');
    if (dot != std::string::npos) {
        return path.substr(0, dot) + new_ext;
    }
    return path + new_ext;
}

std::string resolve_path(const std::string& filename) {
    std::string base = strip_dir(filename);
    std::string bmp_base = replace_extension(base, ".bmp");
    std::string bmp_full = replace_extension(filename, ".bmp");

    std::vector<std::string> candidates = {
        filename,
        bmp_full,
        "assets/images/" + bmp_base,
        "assets/images/" + base,
        "assets/fonts/" + base,
        "assets/sounds/" + base,
        "assets/data/" + base,
        "assets/" + bmp_base,
        "assets/" + base,
        "Images/" + base,
        "Images/" + bmp_base,
        "sound/" + base,
        base
    };

    for (const auto& path : candidates) {
        if (file_exists(path)) {
            return path;
        }
    }

    return filename;
}

SDL_Surface* load_surface(const std::string& filename) {
    std::string path = resolve_path(filename);
    SDL_Surface* surf = SDL_LoadBMP(path.c_str());
    if (!surf) {
        // Try fallback with .bmp
        std::string bmp_path = resolve_path(replace_extension(filename, ".bmp"));
        surf = SDL_LoadBMP(bmp_path.c_str());
    }
    if (!surf) {
        std::cerr << "Warning: Could not load image: " << filename
                  << " (resolved to " << path << "): " << SDL_GetError() << std::endl;
    }
    return surf;
}

SDL_Texture* get_image(const std::string& filename) {
    auto it = g_image_cache.find(filename);
    if (it != g_image_cache.end()) {
        return it->second;
    }

    SDL_Renderer* r = renderer::get_renderer();
    if (!r) return nullptr;

    SDL_Surface* surf = load_surface(filename);
    if (!surf) return nullptr;

    SDL_Texture* tex = SDL_CreateTextureFromSurface(r, surf);
    SDL_DestroySurface(surf);
    if (!tex) {
        std::cerr << "Warning: Could not create texture for " << filename << ": " << SDL_GetError() << std::endl;
        return nullptr;
    }

    g_image_cache[filename] = tex;
    return tex;
}
TTF_Font* get_font(const std::string& font_name, int pt_size) {
    std::string key = font_name + ":" + std::to_string(pt_size);
    auto it = g_font_cache.find(key);
    if (it != g_font_cache.end()) {
        return it->second;
    }

    std::string path = resolve_path(font_name);
    TTF_Font* font = TTF_OpenFont(path.c_str(), (float)pt_size);

    if (!font) {
        // Fallback to DejaVuSans-Bold or DejaVuSans
        std::string fallback = resolve_path("DejaVuSans-Bold.ttf");
        font = TTF_OpenFont(fallback.c_str(), (float)pt_size);
        if (!font) {
            fallback = resolve_path("DejaVuSans.ttf");
            font = TTF_OpenFont(fallback.c_str(), (float)pt_size);
        }
    }

    if (!font) {
        std::cerr << "Warning: Could not load font: " << font_name << " at " << pt_size << "pt" << std::endl;
        return nullptr;
    }

    g_font_cache[key] = font;
    return font;
}

TTF_Font* font_title(int pt_size) {
    TTF_Font* f = get_font("BebasNeue.otf", pt_size);
    if (!f) f = get_font("DejaVuSans-Bold.ttf", pt_size);
    return f;
}

TTF_Font* font_text(int pt_size) {
    TTF_Font* f = get_font("DejaVuSans.ttf", pt_size);
    if (!f) f = get_font("DejaVuSans-Bold.ttf", pt_size);
    return f;
}

TTF_Font* font_bold(int pt_size) {
    return get_font("DejaVuSans-Bold.ttf", pt_size);
}

void clear() {
    for (auto& pair : g_image_cache) {
        if (pair.second) {
            SDL_DestroyTexture(pair.second);
        }
    }
    g_image_cache.clear();

    for (auto& pair : g_font_cache) {
        if (pair.second) {
            TTF_CloseFont(pair.second);
        }
    }
    g_font_cache.clear();
}

} // namespace assets
