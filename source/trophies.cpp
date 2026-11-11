#include "trophies.h"
#include "renderer.h"
#include "assets.h"
#include "audio.h"
#include <cstdio>
#include <vector>

namespace trophies {

static std::vector<Trophy> g_trophies = {
    {"PERFECTIONNISTE", "Trouver un mot sans commettre la moindre erreur", false, 0},
    {"SÉRIE DE VICTOIRES", "Aligner 5 victoires consécutives en mode Campagne", false, 0},
    {"MAÎTRE DU VOCABULAIRE", "Deviner avec succès un mot de 10 lettres ou plus", false, 0},
    {"CHAMPION DES DÉFIS", "Remporter le défi des 15 mots", false, 0},
    {"SPRINTER DU CHRONO", "Marquer plus de 100 points en mode Contre-la-montre", false, 0},
    {"VÉTÉRAN DU PENDU", "Débloquer tous les succès et trophées", false, 0}
};

static int g_current_streak = 0;

void init() {
    FILE* f = fopen("assets/data/root.xrp", "r");
    if (!f) f = fopen("Images/root.xrp", "r");
    if (f) {
        int val[8] = {0};
        for (int i = 0; i < 6; ++i) {
            if (fscanf(f, "%d", &val[i]) == 1) {
                g_trophies[i].unlocked = (val[i] > 0);
                g_trophies[i].current_stars = val[i];
            }
        }
        fclose(f);
    }
}

static void save() {
    FILE* f = fopen("assets/data/root.xrp", "w");
    if (!f) f = fopen("Images/root.xrp", "w");
    if (f) {
        for (int i = 0; i < 6; ++i) {
            fprintf(f, "%d ", g_trophies[i].current_stars);
        }
        fprintf(f, "0 0\n");
        fclose(f);
    }
}

void record_win(int errors_made, int word_length) {
    g_current_streak++;
    bool changed = false;

    if (errors_made == 0) {
        g_trophies[0].unlocked = true;
        g_trophies[0].current_stars = 3;
        changed = true;
    }

    if (g_current_streak >= 5) {
        g_trophies[1].unlocked = true;
        g_trophies[1].current_stars = 3;
        changed = true;
    } else if (g_current_streak >= 3 && g_trophies[1].current_stars < 2) {
        g_trophies[1].current_stars = 2;
        changed = true;
    }

    if (word_length >= 10) {
        g_trophies[2].unlocked = true;
        g_trophies[2].current_stars = 3;
        changed = true;
    }

    // Check veteran
    int unlocked_count = 0;
    for (int i = 0; i < 5; ++i) {
        if (g_trophies[i].unlocked) unlocked_count++;
    }
    if (unlocked_count == 5) {
        g_trophies[5].unlocked = true;
        g_trophies[5].current_stars = 3;
        changed = true;
    }

    if (changed) save();
}

void record_loss() {
    g_current_streak = 0;
}

void record_challenge_completed(int challenge_id, int score) {
    bool changed = false;
    if (challenge_id == 1) { // 15 words
        g_trophies[3].unlocked = true;
        g_trophies[3].current_stars = 3;
        changed = true;
    } else if (challenge_id == 3 && score >= 100) { // Chrono
        g_trophies[4].unlocked = true;
        g_trophies[4].current_stars = 3;
        changed = true;
    }
    if (changed) save();
}

void show_trophies_screen() {
    renderer::resize(renderer::SCREEN_WIDTH, renderer::SCREEN_HEIGHT);
    bool running = true;

    while (running) {
        SDL_Surface* bg = assets::get_image("trophes_fond.bmp");
        if (bg) {
            renderer::blit(bg, 0, 0);
        } else {
            renderer::fill(22, 30, 46);
        }

        TTF_Font* title_font = assets::font_title(32);
        TTF_Font* name_font = assets::font_bold(19);
        TTF_Font* desc_font = assets::font_text(15);

        renderer::draw_text_centered(title_font, "SALLE DES TROPHÉES ET EXPLOITS", renderer::COLOR_GOLD, 475, 26);

        SDL_Surface* star_full = assets::get_image("etoile.bmp");
        SDL_Surface* star_empty = assets::get_image("etoile_vide.bmp");

        int start_y = 88;
        int card_h = 56;
        int step_y = 68;

        for (size_t i = 0; i < g_trophies.size(); ++i) {
            int y = start_y + (int)i * step_y;
            
            // Trophy Card Box (width 860, centered from x=45 to 905)
            renderer::fill_rect(45, y, 860, card_h, 32, 44, 68);
            renderer::draw_rect(45, y, 860, card_h, 
                               g_trophies[i].unlocked ? 190 : 80, 
                               g_trophies[i].unlocked ? 160 : 70, 
                               g_trophies[i].unlocked ? 95 : 55, 2);

            // Title and Description
            SDL_Color title_col = g_trophies[i].unlocked ? renderer::COLOR_GOLD : renderer::COLOR_GRAY;
            renderer::draw_text(name_font, g_trophies[i].title, title_col, 65, y + 8);
            renderer::draw_text(desc_font, g_trophies[i].description, renderer::COLOR_WHITE, 65, y + 30);

            // Stars on the right
            int star_x = 760;
            int star_y = y + 14;
            for (int s = 0; s < 3; ++s) {
                if (s < g_trophies[i].current_stars && star_full) {
                    renderer::blit(star_full, star_x + s * 34, star_y);
                } else if (star_empty) {
                    renderer::blit(star_empty, star_x + s * 34, star_y);
                }
            }
        }

        // Return button at x=30, y=515
        SDL_Surface* btn_ret = assets::get_image("retour.bmp");
        if (btn_ret) {
            renderer::blit(btn_ret, 30, 515);
        }
        renderer::draw_text(desc_font, "Retour au menu principal (Échap)", renderer::COLOR_GRAY, 115, 540);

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
                    audio::play_sound(audio::SOUND_CLICK);
                    running = false;
                    break;
                }
            } else if (event.type == SDL_MOUSEBUTTONUP) {
                int mx = event.button.x;
                int my = event.button.y;
                if (renderer::point_in_rect(mx, my, 30, 515, 68, 68)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    running = false;
                    break;
                }
            }
        }
    }
}

} // namespace trophies
