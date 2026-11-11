#include "scores.h"
#include "renderer.h"
#include "assets.h"
#include "audio.h"
#include "utf8_utils.h"
#include <cstdio>
#include <algorithm>
#include <iostream>

namespace scores {

static std::string get_index_path(int mode) {
    std::string name = (mode == 0) ? "index.xrp" : ("index" + std::to_string(mode) + ".xrp");
    return assets::resolve_path(name);
}

static std::string get_data_path(int mode) {
    std::string name = (mode == 0) ? "data.xrp" : ("data" + std::to_string(mode) + ".xrp");
    return assets::resolve_path(name);
}

std::vector<ScoreEntry> load_scores(int mode) {
    std::vector<ScoreEntry> list;
    std::string ipath = get_index_path(mode);
    std::string dpath = get_data_path(mode);

    std::vector<int> numbers;
    FILE* fi = fopen(ipath.c_str(), "r");
    if (fi) {
        int val;
        while (fscanf(fi, "%d", &val) == 1 && numbers.size() < 10) {
            numbers.push_back(val);
        }
        fclose(fi);
    }

    std::vector<std::string> names;
    FILE* fd = fopen(dpath.c_str(), "r");
    if (fd) {
        char buf[64];
        while (fscanf(fd, "%63s", buf) == 1 && names.size() < 10) {
            names.push_back(buf);
        }
        fclose(fd);
    }

    for (size_t i = 0; i < 10; ++i) {
        ScoreEntry e;
        e.pseudo = (i < names.size() && !names[i].empty()) ? names[i] : "NOBODY";
        e.score = (i < numbers.size()) ? numbers[i] : 0;
        list.push_back(e);
    }

    return list;
}

void save_scores(int mode, const std::vector<ScoreEntry>& entries) {
    std::string iname = (mode == 0) ? "index.xrp" : ("index" + std::to_string(mode) + ".xrp");
    std::string dname = (mode == 0) ? "data.xrp" : ("data" + std::to_string(mode) + ".xrp");

    std::string ipath = "assets/data/" + iname;
    std::string dpath = "assets/data/" + dname;

    FILE* fi = fopen(ipath.c_str(), "w");
    if (!fi) fi = fopen(iname.c_str(), "w");
    if (fi) {
        for (const auto& e : entries) {
            fprintf(fi, "%d ", e.score);
        }
        fclose(fi);
    }

    FILE* fd = fopen(dpath.c_str(), "w");
    if (!fd) fd = fopen(dname.c_str(), "w");
    if (fd) {
        for (const auto& e : entries) {
            std::string p = e.pseudo;
            if (p.empty()) p = "NOBODY";
            while (p.length() < 10) p += ' ';
            fprintf(fd, "%-10s\n", p.c_str());
        }
        fclose(fd);
    }
}

bool qualifies_for_top(int mode, int score) {
    auto list = load_scores(mode);
    if (list.empty()) return true;
    return score > list.back().score;
}

int add_score(int mode, const std::string& pseudo, int score) {
    auto list = load_scores(mode);
    ScoreEntry new_entry;
    new_entry.pseudo = pseudo.empty() ? "JOUEUR" : pseudo;
    new_entry.score = score;

    list.push_back(new_entry);
    std::sort(list.begin(), list.end(), [](const ScoreEntry& a, const ScoreEntry& b) {
        return a.score > b.score;
    });

    int rank = 0;
    for (size_t i = 0; i < list.size() && i < 10; ++i) {
        if (list[i].score == score && list[i].pseudo == new_entry.pseudo) {
            rank = static_cast<int>(i + 1);
            break;
        }
    }

    if (list.size() > 10) {
        list.resize(10);
    }

    save_scores(mode, list);
    return rank;
}

void show_scores_screen() {
    renderer::resize(renderer::SCREEN_WIDTH, renderer::SCREEN_HEIGHT);
    int current_mode = 0;
    bool running = true;

    const char* mode_titles[] = {
        "MODE CAMPAGNE",
        "DÉFI 15 MOTS",
        "DÉFI 5 MOTS",
        "CONTRE-LA-MONTRE"
    };

    while (running) {
        auto entries = load_scores(current_mode);

        // Draw background
        SDL_Surface* bg = assets::get_image("scores_fond.bmp");
        if (bg) {
            renderer::blit(bg, 0, 0);
        } else {
            renderer::fill(24, 32, 48);
        }

        TTF_Font* title_font = assets::font_title(32);
        TTF_Font* row_font = assets::font_bold(20);
        TTF_Font* sub_font = assets::font_text(18);

        // Mode title banner (centered in the header plate)
        renderer::draw_text_centered(title_font, mode_titles[current_mode], renderer::COLOR_GOLD, 475, 45);

        // Render table
        int start_y = 175;
        int row_height = 32;
        for (size_t i = 0; i < entries.size(); ++i) {
            int y = start_y + (int)i * row_height;
            SDL_Color num_col = (i == 0) ? renderer::COLOR_GOLD : ((i < 3) ? renderer::COLOR_WHITE : renderer::COLOR_GRAY);
            
            std::string rank_str = std::to_string(i + 1) + ".";
            renderer::draw_text(row_font, rank_str, num_col, 130, y);
            renderer::draw_text(row_font, entries[i].pseudo, renderer::COLOR_WHITE, 380, y);
            renderer::draw_text_right(row_font, std::to_string(entries[i].score), renderer::COLOR_GREEN, 780, y);

            // Subtle divider line
            if (i < entries.size() - 1) {
                renderer::fill_rect(100, y + 30, 750, 1, 40, 52, 75);
            }
        }

        // Navigation buttons
        SDL_Surface* btn_prev = assets::get_image("retour.bmp");
        SDL_Surface* btn_next = assets::get_image("avance.bmp");
        if (btn_prev) renderer::blit(btn_prev, 30, 520);
        if (btn_next) renderer::blit(btn_next, 850, 520);

        renderer::draw_text(sub_font, "Mode précédent", renderer::COLOR_GRAY, 110, 542);
        renderer::draw_text_right(sub_font, "Mode suivant", renderer::COLOR_GRAY, 835, 542);
        renderer::draw_text_centered(sub_font, "Échap ou Clic retour pour quitter", renderer::COLOR_GRAY, 475, 542);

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
                } else if (event.key.keysym.sym == SDLK_LEFT) {
                    audio::play_sound(audio::SOUND_CHANGE);
                    current_mode = (current_mode + 3) % 4;
                    break;
                } else if (event.key.keysym.sym == SDLK_RIGHT) {
                    audio::play_sound(audio::SOUND_CHANGE);
                    current_mode = (current_mode + 1) % 4;
                    break;
                }
            } else if (event.type == SDL_MOUSEBUTTONUP) {
                int mx = event.button.x;
                int my = event.button.y;

                if (renderer::point_in_rect(mx, my, 30, 520, 68, 68)) {
                    audio::play_sound(audio::SOUND_CHANGE);
                    if (current_mode == 0) {
                        running = false; // exit back to main menu
                    } else {
                        current_mode = (current_mode + 3) % 4;
                    }
                    break;
                } else if (renderer::point_in_rect(mx, my, 850, 520, 68, 68)) {
                    audio::play_sound(audio::SOUND_CHANGE);
                    current_mode = (current_mode + 1) % 4;
                    break;
                }
            }
        }
    }
}

} // namespace scores
