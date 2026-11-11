#include "multiplayer.h"
#include "renderer.h"
#include "assets.h"
#include "audio.h"
#include "utf8_utils.h"
#include <vector>
#include <string>
#include <set>
#include <iostream>
#include <algorithm>

namespace multiplayer {

static int select_player_count() {
    renderer::resize(renderer::SCREEN_WIDTH, renderer::SCREEN_HEIGHT);
    bool choosing = true;

    while (choosing) {
        SDL_Surface* bg = assets::get_image("fond_multi.bmp");
        if (bg) {
            renderer::blit(bg, 0, 0);
        } else {
            renderer::fill(26, 36, 56);
        }

        TTF_Font* title_font = assets::font_title(32);
        TTF_Font* btn_font = assets::font_bold(26);
        TTF_Font* sub_font = assets::font_text(18);

        // Centered inside the top header frame (150, 20, 800, 95)
        renderer::draw_text_centered(title_font, "CHOIX DU NOMBRE DE JOUEURS", renderer::COLOR_GOLD, 475, 42);

        // 3 player choice buttons: 2, 3, 4 joueurs
        int btn_w = 200;
        int btn_h = 70;
        int y = 240;

        // Button 2 joueurs
        renderer::fill_rect(125, y, btn_w, btn_h, 45, 62, 90);
        renderer::draw_rect(125, y, btn_w, btn_h, 180, 150, 90, 2);
        renderer::draw_text_centered(btn_font, "2 JOUEURS", renderer::COLOR_WHITE, 125 + btn_w / 2, y + 20);

        // Button 3 joueurs
        renderer::fill_rect(375, y, btn_w, btn_h, 45, 62, 90);
        renderer::draw_rect(375, y, btn_w, btn_h, 180, 150, 90, 2);
        renderer::draw_text_centered(btn_font, "3 JOUEURS", renderer::COLOR_WHITE, 375 + btn_w / 2, y + 20);

        // Button 4 joueurs
        renderer::fill_rect(625, y, btn_w, btn_h, 45, 62, 90);
        renderer::draw_rect(625, y, btn_w, btn_h, 180, 150, 90, 2);
        renderer::draw_text_centered(btn_font, "4 JOUEURS", renderer::COLOR_WHITE, 625 + btn_w / 2, y + 20);

        // Return button
        SDL_Surface* ret = assets::get_image("retour.bmp");
        if (ret) renderer::blit(ret, 30, 510);
        renderer::draw_text(sub_font, "Retour au menu principal (Échap)", renderer::COLOR_GRAY, 110, 535);

        renderer::present();

        SDL_Event event;
        while (SDL_WaitEvent(&event)) {
            if (renderer::handle_common_event(event)) {
                break;
            }
            if (event.type == SDL_QUIT) {
                return 0;
            } else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 0;
                } else if (event.key.keysym.sym == SDLK_2 || event.key.keysym.sym == SDLK_KP2) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 2;
                } else if (event.key.keysym.sym == SDLK_3 || event.key.keysym.sym == SDLK_KP3) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 3;
                } else if (event.key.keysym.sym == SDLK_4 || event.key.keysym.sym == SDLK_KP4) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 4;
                }
            } else if (event.type == SDL_MOUSEBUTTONUP) {
                int mx = event.button.x;
                int my = event.button.y;

                if (renderer::point_in_rect(mx, my, 30, 510, 68, 68)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 0;
                }
                if (renderer::point_in_rect(mx, my, 125, y, btn_w, btn_h)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 2;
                }
                if (renderer::point_in_rect(mx, my, 375, y, btn_w, btn_h)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 3;
                }
                if (renderer::point_in_rect(mx, my, 625, y, btn_w, btn_h)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return 4;
                }
            }
        }
    }

    return 0;
}

// Secret word input dialog
static bool input_secret_word(int player_turn, std::string& out_word) {
    out_word.clear();
    bool typing = true;

    while (typing) {
        SDL_Surface* bg = assets::get_image("fond_multi.bmp");
        if (bg) {
            renderer::blit(bg, 0, 0);
        } else {
            renderer::fill(26, 36, 56);
        }

        TTF_Font* title_font = assets::font_title(28);
        TTF_Font* input_font = assets::font_bold(28);
        TTF_Font* hint_font = assets::font_text(18);

        std::string prompt = "JOUEUR " + std::to_string(player_turn) + " : SAISISSEZ LE MOT SECRET";
        // Centered inside the top header frame (150, 20, 800, 95)
        renderer::draw_text_centered(title_font, prompt, renderer::COLOR_GOLD, 475, 42);

        // Input box (802x67 centered at x=74, y=118)
        SDL_Surface* box = assets::get_image("back_motmys_util.bmp");
        if (box) {
            renderer::blit(box, 74, 118);
        } else {
            renderer::fill_rect(74, 118, 802, 67, 35, 48, 72);
            renderer::draw_rect(74, 118, 802, 67, 190, 160, 100, 2);
        }

        // Render masked characters (e.g. * * *)
        std::string display_str;
        auto chars = utf8::split_chars(out_word);
        for (size_t i = 0; i < chars.size(); ++i) {
            display_str += "* ";
        }
        if (display_str.empty()) {
            display_str = "Tapez les lettres au clavier...";
            renderer::draw_text(hint_font, display_str, renderer::COLOR_GRAY, 100, 140);
        } else {
            renderer::draw_text(input_font, display_str, renderer::COLOR_WHITE, 100, 136);
        }

        renderer::draw_text_centered(hint_font, "Entrée pour valider (min. 3 lettres)  |  Échap pour annuler", renderer::COLOR_GRAY, 475, 198);
        renderer::draw_text_centered(hint_font, "Seules les lettres de l'alphabet (A-Z) et accents sont acceptés", renderer::COLOR_GOLD, 475, 224);

        // Display the full hangman artwork (350x320) centered below the instructions
        SDL_Surface* hm_full = assets::get_image("9.bmp");
        if (hm_full) {
            renderer::blit(hm_full, 300, 256);
        }

        renderer::present();

        SDL_Event event;
        while (SDL_WaitEvent(&event)) {
            if (renderer::handle_common_event(event)) {
                break;
            }
            if (event.type == SDL_QUIT) {
                return false;
            } else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return false;
                } else if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
                    if (utf8::length(out_word) >= 3) {
                        audio::play_sound(audio::SOUND_CLICK);
                        return true;
                    } else {
                        audio::play_sound(audio::SOUND_WRONG);
                    }
                    break;
                } else if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    if (!out_word.empty()) {
                        auto chars_list = utf8::split_chars(out_word);
                        chars_list.pop_back();
                        out_word.clear();
                        for (const auto& c : chars_list) out_word += c;
                        audio::play_sound(audio::SOUND_CLICK);
                    }
                    break;
                } else {
                    // Check Unicode character typed
                    uint16_t u = event.key.keysym.unicode;
                    std::string ch;
                    if (u != 0) {
                        ch = utf8::from_unicode(u);
                    } else if (event.key.keysym.sym >= SDLK_a && event.key.keysym.sym <= SDLK_z) {
                        ch = std::string(1, 'A' + (event.key.keysym.sym - SDLK_a));
                    }

                    if (!ch.empty()) {
                        ch = utf8::to_upper(ch);
                        // STRICT VALIDATION: Only allow letters and their accents (no " = ? symbols etc.)
                        if (utf8::is_alpha(ch)) {
                            if (utf8::length(out_word) < 20) {
                                out_word += ch;
                                audio::play_sound(audio::SOUND_CLICK);
                            }
                        } else {
                            // Reject invalid character with audible wrong sound
                            audio::play_sound(audio::SOUND_WRONG);
                        }
                    }
                    break;
                }
            }
        }
    }

    return false;
}

// Guessing round
static bool play_guessing_round(int guesser_player, const std::string& secret_word, int& out_score_earned) {
    renderer::resize(950, 600);
    int strikes_left = 9;
    std::set<std::string> guessed_letters;
    std::set<std::string> wrong_letters;
    std::set<std::string> correct_letters;

    auto secret_chars = utf8::split_chars(secret_word);
    bool round_active = true;
    out_score_earned = 0;

    while (round_active) {
        SDL_Surface* bg = assets::get_image("nice.bmp");
        if (bg) {
            renderer::blit(bg, 0, 0);
        } else {
            renderer::fill(24, 32, 48);
        }

        // Draw Hangman
        int hangman_step = 9 - strikes_left;
        if (hangman_step < 1) hangman_step = 1;
        if (hangman_step > 9) hangman_step = 9;
        std::string hm_name = std::to_string(hangman_step) + ".bmp";
        SDL_Surface* hm_surf = assets::get_image(hm_name);
        if (hm_surf) {
            renderer::blit(hm_surf, 20, 20);
        }

        // Draw Player Banner
        TTF_Font* title_font = assets::font_title(28);
        TTF_Font* word_font = assets::font_bold(34);
        TTF_Font* info_font = assets::font_text(18);

        std::string banner = "JOUEUR " + std::to_string(guesser_player) + " DEVINE LE MOT !";
        renderer::draw_text(title_font, banner, renderer::COLOR_GOLD, 400, 30);

        std::string strikes_str = "Erreurs restantes : " + std::to_string(strikes_left);
        renderer::draw_text_right(info_font, strikes_str, (strikes_left <= 2) ? renderer::COLOR_RED : renderer::COLOR_GREEN, 920, 35);

        // Draw Word letters with stylish card slots
        renderer::draw_word_slots(word_font, secret_chars, guessed_letters, 660, 96, 510);

        // Check if all letters found
        bool all_found = true;
        for (const auto& sc : secret_chars) {
            bool found = false;
            for (const auto& g : guessed_letters) {
                if (utf8::letters_match(sc, g)) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                all_found = false;
                break;
            }
        }

        // Virtual Keyboard with synchronized key overlays
        renderer::draw_keyboard(correct_letters, wrong_letters);

        // Check victory / defeat
        if (all_found) {
            audio::play_sound(audio::SOUND_WIN);
            out_score_earned = 100 + strikes_left * 10;
            SDL_Surface* win_banner = assets::get_image("backspace.bmp");
            if (win_banner) renderer::blit(win_banner, 0, 160);
            renderer::draw_text_centered(title_font, "VICTOIRE ! MOT TROUVE !", renderer::COLOR_GOLD, 475, 220);
            renderer::draw_text_centered(info_font, "Points gagnes : " + std::to_string(out_score_earned) + "  (Appuyez sur une touche)", renderer::COLOR_WHITE, 475, 270);
            renderer::present();

            SDL_Event ev;
            while (SDL_WaitEvent(&ev)) {
                if (renderer::handle_common_event(ev)) continue;
                if (ev.type == SDL_QUIT) return false;
                if (ev.type == SDL_KEYDOWN || ev.type == SDL_MOUSEBUTTONUP) break;
            }
            return true;
        }

        if (strikes_left <= 0) {
            audio::play_sound(audio::SOUND_WRONG);
            SDL_Surface* def_banner = assets::get_image("backspace.bmp");
            if (def_banner) renderer::blit(def_banner, 0, 160);
            renderer::draw_text_centered(title_font, "PENDU ! DEFAITE !", renderer::COLOR_RED, 475, 220);
            renderer::draw_text_centered(info_font, "Le mot etait : " + secret_word + "  (Appuyez sur une touche)", renderer::COLOR_WHITE, 475, 270);
            renderer::present();

            SDL_Event ev;
            while (SDL_WaitEvent(&ev)) {
                if (renderer::handle_common_event(ev)) continue;
                if (ev.type == SDL_QUIT) return false;
                if (ev.type == SDL_KEYDOWN || ev.type == SDL_MOUSEBUTTONUP) break;
            }
            return true;
        }

        renderer::present();

        SDL_Event event;
        while (SDL_WaitEvent(&event)) {
            if (renderer::handle_common_event(event)) {
                break;
            }
            if (event.type == SDL_QUIT) {
                return false;
            } else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return false;
                }
                uint16_t u = event.key.keysym.unicode;
                std::string typed_char;
                if (u != 0) {
                    typed_char = utf8::to_upper(utf8::from_unicode(u));
                } else if (event.key.keysym.sym >= SDLK_a && event.key.keysym.sym <= SDLK_z) {
                    typed_char = std::string(1, 'A' + (event.key.keysym.sym - SDLK_a));
                }

                if (!typed_char.empty() && utf8::is_alpha(typed_char) && !guessed_letters.count(typed_char)) {
                    guessed_letters.insert(typed_char);
                    bool hit = false;
                    for (const auto& sc : secret_chars) {
                        if (utf8::letters_match(sc, typed_char)) {
                            hit = true;
                            break;
                        }
                    }
                    if (hit) {
                        audio::play_sound(audio::SOUND_RIGHT);
                        correct_letters.insert(typed_char);
                    } else {
                        audio::play_sound(audio::SOUND_WRONG);
                        wrong_letters.insert(typed_char);
                        strikes_left--;
                    }
                    break;
                }
            } else if (event.type == SDL_MOUSEBUTTONUP) {
                int mx = event.button.x;
                int my = event.button.y;

                char clicked_letter = renderer::get_clicked_key(mx, my);
                if (clicked_letter != 0) {
                    std::string l_str(1, clicked_letter);
                    if (!guessed_letters.count(l_str)) {
                        guessed_letters.insert(l_str);
                        bool hit = false;
                        for (const auto& sc : secret_chars) {
                            if (utf8::letters_match(sc, l_str)) {
                                hit = true;
                                break;
                            }
                        }
                        if (hit) {
                            audio::play_sound(audio::SOUND_RIGHT);
                            correct_letters.insert(l_str);
                        } else {
                            audio::play_sound(audio::SOUND_WRONG);
                            wrong_letters.insert(l_str);
                            strikes_left--;
                        }
                        break;
                    }
                }
            }
        }
    }

    return true;
}

void run_multiplayer_game() {
    int num_players = select_player_count();
    if (num_players < 2) return;

    std::vector<int> scores(num_players, 0);
    int match_round = 1;
    bool match_running = true;

    while (match_running) {
        // Run a cycle of words where each player has a turn to propose and guess
        for (int r = 0; r < num_players; ++r) {
            int proposer = ((match_round - 1 + r) % num_players) + 1;
            int guesser = ((match_round + r) % num_players) + 1;

            std::string secret_word;
            if (!input_secret_word(proposer, secret_word)) {
                return; // cancelled
            }

            int score_earned = 0;
            if (!play_guessing_round(guesser, secret_word, score_earned)) {
                return; // cancelled
            }

            scores[guesser - 1] += score_earned;
        }

        // Show Scoreboard & Options to chain / replay words or restart
        renderer::resize(renderer::SCREEN_WIDTH, renderer::SCREEN_HEIGHT);
        bool viewing_results = true;

        while (viewing_results) {
            SDL_Surface* bg = assets::get_image("fond_multi.bmp");
            if (bg) {
                renderer::blit(bg, 0, 0);
            } else {
                renderer::fill(26, 36, 56);
            }

            TTF_Font* title_font = assets::font_title(34);
            TTF_Font* row_font = assets::font_bold(24);
            TTF_Font* sub_font = assets::font_text(18);
            TTF_Font* btn_font = assets::font_bold(20);

            std::string title_str = "CLASSEMENT MULTIJOUEURS - MANCHE " + std::to_string(match_round);
            renderer::draw_text_centered(title_font, title_str, renderer::COLOR_GOLD, 475, 45);

            // Sort player indices by score descending
            std::vector<int> rank_indices(num_players);
            for (int i = 0; i < num_players; ++i) rank_indices[i] = i;
            std::stable_sort(rank_indices.begin(), rank_indices.end(), [&](int a, int b) {
                return scores[a] > scores[b];
            });

            // Display ranked players
            for (int rank = 0; rank < num_players; ++rank) {
                int p_idx = rank_indices[rank];
                int y = 110 + rank * 64;

                if (rank == 0) {
                    renderer::fill_rect(190, y, 570, 52, 60, 52, 25);
                    renderer::draw_rect(190, y, 570, 52, 255, 215, 0, 2);
                } else {
                    renderer::fill_rect(190, y, 570, 52, 45, 62, 90);
                    renderer::draw_rect(190, y, 570, 52, 140, 160, 190, 2);
                }

                std::string rank_label = "#" + std::to_string(rank + 1);
                renderer::draw_text(row_font, rank_label, (rank == 0) ? renderer::COLOR_GOLD : renderer::COLOR_WHITE, 215, y + 12);

                std::string p_name = "Joueur " + std::to_string(p_idx + 1);
                if (rank == 0) p_name += " [EN TETE]";
                renderer::draw_text(row_font, p_name, renderer::COLOR_WHITE, 290, y + 12);

                renderer::draw_text_right(row_font, std::to_string(scores[p_idx]) + " pts", (rank == 0) ? renderer::COLOR_GOLD : renderer::COLOR_WHITE, 730, y + 12);
            }

            // Interactive Buttons at bottom:
            // Button 1: Rejouer / Enchainer (R / Entree)
            int btn1_x = 85, btn1_y = 430, btn1_w = 245, btn1_h = 58;
            renderer::fill_rect(btn1_x, btn1_y, btn1_w, btn1_h, 34, 110, 60);
            renderer::draw_rect(btn1_x, btn1_y, btn1_w, btn1_h, 80, 220, 120, 2);
            renderer::draw_text_centered(btn_font, "ENCHAINER (R)", renderer::COLOR_WHITE, btn1_x + btn1_w / 2, btn1_y + 16);

            // Button 2: Nouvelle partie / Reset (N)
            int btn2_x = 352, btn2_y = 430, btn2_w = 245, btn2_h = 58;
            renderer::fill_rect(btn2_x, btn2_y, btn2_w, btn2_h, 45, 62, 90);
            renderer::draw_rect(btn2_x, btn2_y, btn2_w, btn2_h, 180, 150, 90, 2);
            renderer::draw_text_centered(btn_font, "RESET SCORES (N)", renderer::COLOR_WHITE, btn2_x + btn2_w / 2, btn2_y + 16);

            // Button 3: Menu principal (Echap)
            int btn3_x = 620, btn3_y = 430, btn3_w = 245, btn3_h = 58;
            renderer::fill_rect(btn3_x, btn3_y, btn3_w, btn3_h, 110, 40, 40);
            renderer::draw_rect(btn3_x, btn3_y, btn3_w, btn3_h, 220, 90, 90, 2);
            renderer::draw_text_centered(btn_font, "MENU (Echap)", renderer::COLOR_WHITE, btn3_x + btn3_w / 2, btn3_y + 16);

            // Explanatory hint
            renderer::draw_text_centered(sub_font, "Enchainez les mots pour accumuler vos scores sur plusieurs manches !", renderer::COLOR_GRAY, 475, 520);

            // Return icon at bottom-left
            SDL_Surface* ret = assets::get_image("retour.bmp");
            if (ret) renderer::blit(ret, 25, 520);

            renderer::present();

            SDL_Event event;
            while (SDL_WaitEvent(&event)) {
                if (renderer::handle_common_event(event)) {
                    break;
                }
                if (event.type == SDL_QUIT) {
                    return;
                } else if (event.type == SDL_KEYDOWN) {
                    if (event.key.keysym.sym == SDLK_ESCAPE) {
                        audio::play_sound(audio::SOUND_CLICK);
                        viewing_results = false;
                        match_running = false;
                        break;
                    } else if (event.key.keysym.sym == SDLK_r || event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
                        // Replay / chain words while keeping scores!
                        audio::play_sound(audio::SOUND_CLICK);
                        viewing_results = false;
                        match_round++;
                        break;
                    } else if (event.key.keysym.sym == SDLK_n) {
                        // Reset scores and restart match
                        audio::play_sound(audio::SOUND_CLICK);
                        std::fill(scores.begin(), scores.end(), 0);
                        match_round = 1;
                        viewing_results = false;
                        break;
                    }
                } else if (event.type == SDL_MOUSEBUTTONUP) {
                    int mx = event.button.x;
                    int my = event.button.y;

                    // Button 1: Rejouer / Enchainer
                    if (renderer::point_in_rect(mx, my, btn1_x, btn1_y, btn1_w, btn1_h)) {
                        audio::play_sound(audio::SOUND_CLICK);
                        viewing_results = false;
                        match_round++;
                        break;
                    }
                    // Button 2: Reset scores
                    if (renderer::point_in_rect(mx, my, btn2_x, btn2_y, btn2_w, btn2_h)) {
                        audio::play_sound(audio::SOUND_CLICK);
                        std::fill(scores.begin(), scores.end(), 0);
                        match_round = 1;
                        viewing_results = false;
                        break;
                    }
                    // Button 3: Menu principal
                    if (renderer::point_in_rect(mx, my, btn3_x, btn3_y, btn3_w, btn3_h) ||
                        renderer::point_in_rect(mx, my, 25, 520, 68, 68)) {
                        audio::play_sound(audio::SOUND_CLICK);
                        viewing_results = false;
                        match_running = false;
                        break;
                    }
                }
            }
        }
    }
}

} // namespace multiplayer
