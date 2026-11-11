#include "challenges.h"
#include "renderer.h"
#include "assets.h"
#include "audio.h"

namespace challenges {

int show_challenge_selection() {
    bool running = true;
    int selected = 0;

    while (running) {
        SDL_Texture* bg = assets::get_image("connexion_challenge.bmp");
        if (bg) {
            renderer::blit(bg, 0, 0);
        } else {
            renderer::fill(25, 34, 52);
        }

        // Return button at (30, 515)
        SDL_Texture* ret = assets::get_image("retour.bmp");
        if (ret) renderer::blit(ret, 30, 515);

        TTF_Font* font_info = assets::font_text(16);
        renderer::draw_text(font_info, "Cliquez sur un défi pour commencer (ou Échap pour retour)", renderer::COLOR_GRAY, 115, 540);

        renderer::present();

        SDL_Event event;
        while (SDL_WaitEvent(&event)) {
            if (renderer::handle_common_event(event)) {
                break;
            }
            if (event.type == SDL_EVENT_QUIT) {
                return 0;
            } else if (event.type == SDL_EVENT_KEY_DOWN) {
                if (event.key.key == SDLK_ESCAPE) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 0;
                } else if (event.key.key == SDLK_1 || event.key.key == SDLK_KP_1) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 1;
                } else if (event.key.key == SDLK_2 || event.key.key == SDLK_KP_2) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 2;
                } else if (event.key.key == SDLK_3 || event.key.key == SDLK_KP_3) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 3;
                }
            } else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
                int mx = event.button.x;
                int my = event.button.y;

                if (renderer::point_in_rect(mx, my, 30, 515, 68, 68)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 0;
                }
                // Challenge 1: y: 120..220
                if (renderer::point_in_rect(mx, my, 100, 120, 750, 100)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 1;
                }
                // Challenge 2: y: 245..345
                if (renderer::point_in_rect(mx, my, 100, 245, 750, 100)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 2;
                }
                // Challenge 3: y: 370..470
                if (renderer::point_in_rect(mx, my, 100, 370, 750, 100)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 3;
                }
            }
        }
    }

    return selected;
}

} // namespace challenges
