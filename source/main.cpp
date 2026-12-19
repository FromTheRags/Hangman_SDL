#if defined(_MSC_VER) && (_MSC_VER >= 1900)
#include <cstdio>
extern "C" {
    FILE * __cdecl __iob_func(void)
    {
        return __acrt_iob_func(0);
    }
}
#endif

#include <cstdlib>
#include <cstdio>
#include <iostream>

#if defined(_WIN32)
#include <windows.h>
#endif

#define SDL_MAIN_HANDLED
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

#undef main

#include "renderer.h"
#include "assets.h"
#include "audio.h"
#include "game.h"
#include "challenges.h"
#include "multiplayer.h"
#include "scores.h"
#include "trophies.h"

#include "version.h"

#include <string>

// "v2.0 - SDL 1.2.15" (SDL version actually linked at runtime).
// Development builds ("dev-<sha>") are shown without the "v" prefix.
static std::string build_version_label() {
    const std::string app_version = PENDU_VERSION;
    const bool numeric = !app_version.empty() && app_version[0] >= '0' && app_version[0] <= '9';
    std::string label = (numeric ? "v" : "") + app_version + "  -  SDL ";
    const SDL_version* v = SDL_Linked_Version();
    if (v) {
        label += std::to_string((int)v->major) + "." + std::to_string((int)v->minor) + "." + std::to_string((int)v->patch);
    } else {
        label += std::to_string((int)SDL_MAJOR_VERSION) + "." + std::to_string((int)SDL_MINOR_VERSION) + "." + std::to_string((int)SDL_PATCHLEVEL);
    }
    return label;
}

static int run_app(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

#if defined(_WIN32)
    SDL_SetModuleHandle(GetModuleHandle(NULL));
#endif

    // Initialize SDL subsystems
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) < 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << std::endl;
        return 1;
    }

    if (TTF_Init() < 0) {
        std::cerr << "TTF_Init failed: " << TTF_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }

    // Enable Unicode keyboard translation for accented character input
    SDL_EnableUNICODE(1);

    // Initialize audio, trophies and video
    audio::init();
    trophies::init();

    if (!renderer::init_video(renderer::SCREEN_WIDTH, renderer::SCREEN_HEIGHT, "Pendu(view)")) {
        std::cerr << "Failed to initialize renderer window" << std::endl;
        renderer::shutdown();
        assets::clear();
        audio::quit();
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    bool running = true;
    const std::string version_label = build_version_label();
    const std::string window_title = std::string("Pendu(view) ") + version_label;
    SDL_WM_SetCaption(window_title.c_str(), nullptr);

    while (running) {
        renderer::resize(renderer::SCREEN_WIDTH, renderer::SCREEN_HEIGHT);

        // Draw title background (950x600)
        SDL_Surface* bg = assets::get_image("demarrage_con_title.bmp");
        if (bg) {
            renderer::blit(bg, 0, 0);
        } else {
            renderer::fill(28, 38, 56);
        }

        // Draw menu panel at x=410, y=165
        SDL_Surface* menu_surf = assets::get_image("menu.bmp");
        if (menu_surf) {
            renderer::blit(menu_surf, 410, 165);
        }

        // Draw sound controls panel at x=40, y=440
        SDL_Surface* sound_panel = assets::get_image("essai4.bmp");
        if (sound_panel) {
            renderer::blit(sound_panel, 40, 440);
        }

        // Indicators for Sound & Music ON/OFF state
        if (audio::is_music_enabled()) {
            renderer::draw_rect(40 + 140, 440 + 18, 70, 34, 255, 215, 0, 3);
        } else {
            renderer::draw_rect(40 + 225, 440 + 18, 70, 34, 255, 215, 0, 3);
        }

        if (audio::is_sound_enabled()) {
            renderer::draw_rect(40 + 140, 440 + 68, 70, 34, 255, 215, 0, 3);
        } else {
            renderer::draw_rect(40 + 225, 440 + 68, 70, 34, 255, 215, 0, 3);
        }

        // Version label (application + SDL), bottom-right corner of the main menu
        renderer::draw_text_right(assets::font_text(14), version_label, renderer::COLOR_GRAY,
                                  renderer::SCREEN_WIDTH - 12, renderer::SCREEN_HEIGHT - 24);

        renderer::present();

        SDL_Event event;
        while (SDL_WaitEvent(&event)) {
            if (renderer::handle_common_event(event)) {
                break;
            }
            if (event.type == SDL_QUIT) {
                running = false;
                break;
            } else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    running = false;
                    break;
                } else if (event.key.keysym.sym == SDLK_1 || event.key.keysym.sym == SDLK_c) {
                    audio::play_sound(audio::SOUND_CLICK);
                    game::run_campaign();
                    break;
                } else if (event.key.keysym.sym == SDLK_2 || event.key.keysym.sym == SDLK_m) {
                    audio::play_sound(audio::SOUND_CLICK);
                    multiplayer::run_multiplayer_game();
                    break;
                } else if (event.key.keysym.sym == SDLK_3 || event.key.keysym.sym == SDLK_d) {
                    audio::play_sound(audio::SOUND_CLICK);
                    int ch_id = challenges::show_challenge_selection();
                    if (ch_id > 0) {
                        game::run_challenge(ch_id);
                    }
                    break;
                } else if (event.key.keysym.sym == SDLK_4 || event.key.keysym.sym == SDLK_s) {
                    audio::play_sound(audio::SOUND_CLICK);
                    scores::show_scores_screen();
                    break;
                } else if (event.key.keysym.sym == SDLK_5 || event.key.keysym.sym == SDLK_t) {
                    audio::play_sound(audio::SOUND_CLICK);
                    trophies::show_trophies_screen();
                    break;
                }
            } else if (event.type == SDL_MOUSEBUTTONUP) {
                int mx = event.button.x;
                int my = event.button.y;

                // Sound & Music toggles (panel at x=40, y=440)
                // Musique ON: 180..250, 458..492
                if (renderer::point_in_rect(mx, my, 180, 458, 70, 34)) {
                    audio::set_music_enabled(true);
                    audio::play_sound(audio::SOUND_CLICK);
                    break;
                }
                // Musique OFF: 265..335, 458..492
                if (renderer::point_in_rect(mx, my, 265, 458, 70, 34)) {
                    audio::set_music_enabled(false);
                    audio::play_sound(audio::SOUND_CLICK);
                    break;
                }
                // Sons ON: 180..250, 508..542
                if (renderer::point_in_rect(mx, my, 180, 508, 70, 34)) {
                    audio::set_sound_enabled(true);
                    audio::play_sound(audio::SOUND_CLICK);
                    break;
                }
                // Sons OFF: 265..335, 508..542
                if (renderer::point_in_rect(mx, my, 265, 508, 70, 34)) {
                    audio::set_sound_enabled(false);
                    audio::play_sound(audio::SOUND_CLICK);
                    break;
                }

                // Fullscreen button inside right panel
                if (renderer::point_in_rect(mx, my, 725, 480, 180, 65)) {
                    renderer::toggle_fullscreen();
                    audio::play_sound(audio::SOUND_CLICK);
                    break;
                }

                // Menu items (menu.bmp at x=410, y=165):
                // 1. Campagne (y: 167..232)
                if (renderer::point_in_rect(mx, my, 414, 167, 260, 65)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    game::run_campaign();
                    break;
                }
                // 2. Multijoueurs (y: 241..306)
                if (renderer::point_in_rect(mx, my, 414, 241, 260, 65)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    multiplayer::run_multiplayer_game();
                    break;
                }
                // 3. Défis (y: 315..380)
                if (renderer::point_in_rect(mx, my, 414, 315, 260, 65)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    int ch_id = challenges::show_challenge_selection();
                    if (ch_id > 0) {
                        game::run_challenge(ch_id);
                    }
                    break;
                }
                // 4. Scores (y: 389..454)
                if (renderer::point_in_rect(mx, my, 414, 389, 260, 65)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    scores::show_scores_screen();
                    break;
                }
                // 5. Trophées (y: 463..528)
                if (renderer::point_in_rect(mx, my, 414, 463, 260, 65)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    trophies::show_trophies_screen();
                    break;
                }
            }
        }
    }

    // Graceful cleanup
    assets::clear();
    renderer::shutdown();
    audio::quit();
    TTF_Quit();
    SDL_Quit();

    return 0;
}

#if defined(_WIN32)
extern "C" int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hInstance; (void)hPrevInstance; (void)lpCmdLine; (void)nCmdShow;
    return run_app(__argc, __argv);
}
#endif

#undef main
extern "C" int main(int argc, char* argv[]) {
    return run_app(argc, argv);
}
