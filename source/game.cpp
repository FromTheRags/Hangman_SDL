#include "game.h"
#include "renderer.h"
#include "assets.h"
#include "audio.h"
#include "scores.h"
#include "trophies.h"
#include "utf8_utils.h"

#include <vector>
#include <string>
#include <set>
#include <fstream>
#include <random>
#include <ctime>
#include <algorithm>
#include <cstdlib>
#include <iostream>

namespace game {

static std::vector<std::string> g_dictionary;
static std::mt19937 g_rng((unsigned int)time(nullptr));

static const std::vector<std::string> g_citations = {
    "Patience et longueur de temps font plus que force ni que rage. - Jean de La Fontaine",
    "Le succès, c'est d'aller d'échec en échec sans perdre son enthousiasme. - Winston Churchill",
    "La vie est un mystère qu'il faut vivre, non un problème à résoudre. - Gandhi",
    "Celui qui déplace la montagne commence par déplacer de petites pierres. - Confucius",
    "Le courage n'est pas l'absence de peur, mais la capacité de la vaincre. - Nelson Mandela",
    "L'imagination est plus importante que le savoir. - Albert Einstein",
    "Fais de ta vie un rêve, et d'un rêve, une réalité. - Antoine de Saint-Exupéry",
    "Rien n'est impossible à qui sait attendre et persévérer. - Victor Hugo",
    "Le plus grand secret du bonheur, c'est d'être bien avec soi-même. - Bernard de Fontenelle",
    "Dans vingt ans vous serez plus déçus par les choses que vous n'avez pas faites. - Mark Twain",
    "Il n'y a qu'une façon d'échouer, c'est d'abandonner avant d'avoir réussi. - Georges Clemenceau",
    "La seule limite à notre épanouissement de demain sera nos doutes d'aujourd'hui. - Franklin D. Roosevelt",
    "Chaque difficulté rencontrée doit être l'occasion d'un nouveau progrès. - Pierre de Coubertin",
    "Ce n'est pas parce que les choses sont difficiles que nous n'osons pas. - Sénèque",
    "La simplicité est la sophistication suprême. - Léonard de Vinci"
};

static std::vector<size_t> g_citation_deck;
static size_t g_citation_deck_pos = 0;

static size_t get_next_citation_idx() {
    if (g_citations.empty()) return 0;
    if (g_citation_deck.empty() || g_citation_deck_pos >= g_citation_deck.size()) {
        g_citation_deck.resize(g_citations.size());
        for (size_t i = 0; i < g_citations.size(); ++i) {
            g_citation_deck[i] = i;
        }
        std::shuffle(g_citation_deck.begin(), g_citation_deck.end(), g_rng);
        g_citation_deck_pos = 0;
    }
    return g_citation_deck[g_citation_deck_pos++];
}

static void load_dictionary() {
    if (!g_dictionary.empty()) return;

    std::string path = assets::resolve_path("words.txt");
    std::ifstream file(path);
    if (!file.is_open()) {
        path = assets::resolve_path("shadows.xrp");
        file.open(path);
    }

    if (file.is_open()) {
        std::string word;
        while (file >> word) {
            word = utf8::trim(word);
            if (utf8::length(word) >= 3) {
                g_dictionary.push_back(utf8::to_upper(word));
            }
        }
        file.close();
    }

    if (g_dictionary.empty()) {
        // Fallback default list
        g_dictionary = {
            "MYSTÈRE", "ÉLÉPHANT", "CHÂTEAU", "FORÊT", "FENÊTRE",
            "BÂTIMENT", "ÉCOLE", "THÉÂTRE", "HÔTEL", "LUMIÈRE",
            "POÉSIE", "RÉFLEXION", "ÉTOILE", "PLANÈTE", "MÉMOIRE",
            "GÉNÉRAL", "CRÉATION", "DÉCOUVERTE", "PENDU", "AVION",
            "HELICOPTERE", "ANANAS", "CHOCOLAT", "VACANCES", "VOYAGE"
        };
    }
}

static std::string get_random_word() {
    load_dictionary();
    std::uniform_int_distribution<size_t> dist(0, g_dictionary.size() - 1);
    return g_dictionary[dist(g_rng)];
}

// Pseudo input dialog
static std::string prompt_pseudo(int score, int rank) {
    std::string pseudo;
    bool typing = true;

    while (typing) {
        SDL_Surface* bg = assets::get_image("nice.bmp");
        if (bg) {
            renderer::blit(bg, 0, 0);
        } else {
            renderer::fill(24, 32, 48);
        }

        TTF_Font* title_font = assets::font_title(32);
        TTF_Font* input_font = assets::font_bold(26);
        TTF_Font* hint_font = assets::font_text(18);

        // Frame
        SDL_Surface* banner = assets::get_image("backspace.bmp");
        if (banner) {
            renderer::blit(banner, 0, 160);
        } else {
            renderer::fill_rect(75, 160, 800, 260, 30, 42, 64);
            renderer::draw_rect(75, 160, 800, 260, 200, 170, 100, 3);
        }

        std::string congrats = "NOUVEAU RECORD ! RANG : " + std::to_string(rank) + " (" + std::to_string(score) + " PTS)";
        renderer::draw_text_centered(title_font, congrats, renderer::COLOR_GOLD, 475, 190);
        renderer::draw_text_centered(hint_font, "Entrez votre pseudo (max 10 caractères) :", renderer::COLOR_WHITE, 475, 240);

        // Input field box
        renderer::fill_rect(325, 275, 300, 45, 45, 60, 85);
        renderer::draw_rect(325, 275, 300, 45, 160, 140, 85, 2);

        std::string disp = pseudo.empty() ? "_" : (pseudo + "_");
        renderer::draw_text_centered(input_font, disp, renderer::COLOR_GOLD, 475, 282);

        renderer::draw_text_centered(hint_font, "Appuyez sur Entrée pour enregistrer", renderer::COLOR_GRAY, 475, 350);

        renderer::present();

        SDL_Event event;
        while (SDL_WaitEvent(&event)) {
            if (renderer::handle_common_event(event)) {
                break;
            }
            if (event.type == SDL_QUIT) {
                return pseudo.empty() ? "JOUEUR" : pseudo;
            } else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_KP_ENTER) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return pseudo.empty() ? "JOUEUR" : pseudo;
                } else if (event.key.keysym.sym == SDLK_BACKSPACE) {
                    if (!pseudo.empty()) {
                        auto chars = utf8::split_chars(pseudo);
                        chars.pop_back();
                        pseudo.clear();
                        for (const auto& c : chars) pseudo += c;
                        audio::play_sound(audio::SOUND_CLICK);
                    }
                    break;
                } else {
                    uint16_t u = event.key.keysym.unicode;
                    if (u != 0 && utf8::length(pseudo) < 10) {
                        std::string ch = utf8::to_upper(utf8::from_unicode(u));
                        // unsigned comparison: multi-byte UTF-8 (accents) must not be rejected
                        if (!ch.empty() && static_cast<unsigned char>(ch[0]) >= 32) {
                            pseudo += ch;
                            audio::play_sound(audio::SOUND_CLICK);
                        }
                    }
                    break;
                }
            }
        }
    }

    return pseudo.empty() ? "JOUEUR" : pseudo;
}

// Single round play
enum RoundResult {
    RESULT_WIN,
    RESULT_LOSS,
    RESULT_EXIT
};

// Campaign: number of lives; each lost word costs one, the campaign ends at zero
static const int CAMPAIGN_LIVES = 3;

// Draws the lives as hearts (top-right, under the remaining errors)
static void draw_lives(int lives) {
    static const std::string heart = "\xE2\x99\xA5"; // U+2665
    const SDL_Color lost_color = {80, 90, 110, 0};
    TTF_Font* label_font = assets::font_text(18);
    TTF_Font* heart_font = assets::font_bold(22);
    int heart_w = 0, heart_h = 0;
    if (heart_font) TTF_SizeUTF8(heart_font, heart.c_str(), &heart_w, &heart_h);
    const int gap = 4;
    const int first_x = 920 - CAMPAIGN_LIVES * (heart_w + gap) + gap;
    renderer::draw_text_right(label_font, "Vies :", renderer::COLOR_WHITE, first_x - 8, 56);
    for (int i = 0; i < CAMPAIGN_LIVES; ++i) {
        renderer::draw_text(heart_font, heart, (i < lives) ? renderer::COLOR_RED : lost_color,
                            first_x + i * (heart_w + gap), 52);
    }
}

// lives: remaining campaign lives, or -1 outside the campaign
static RoundResult play_one_word(int mode, const std::string& secret_word, int& total_score, int& streak, int time_limit_sec, int& elapsed_sec, int lives = -1) {
    renderer::resize(renderer::SCREEN_WIDTH, renderer::SCREEN_HEIGHT);
    int strikes_left = 9;
    std::set<std::string> guessed_letters;
    std::set<std::string> wrong_letters;
    std::set<std::string> correct_letters;

    auto secret_chars = utf8::split_chars(secret_word);
    size_t citation_idx = get_next_citation_idx();
    Uint32 start_time = SDL_GetTicks();
    Uint32 last_timer_tick = start_time;
    Uint32 quote_timer = start_time;

    bool active = true;

    while (active) {
        Uint32 now = SDL_GetTicks();
        if (now - quote_timer >= 20000) {
            quote_timer = now;
            citation_idx = get_next_citation_idx();
        }

        if (time_limit_sec > 0) {
            if (now - last_timer_tick >= 1000) {
                last_timer_tick = now;
                elapsed_sec++;
                if (elapsed_sec >= time_limit_sec) {
                    // Time out
                    return RESULT_LOSS;
                }
            }
        }

        // Draw Background
        SDL_Surface* bg = assets::get_image("nice.bmp");
        if (bg) {
            renderer::blit(bg, 0, 0);
        } else {
            renderer::fill(24, 32, 48);
        }

        // Hangman state drawing (step 1 to 9)
        int step = 9 - strikes_left;
        if (step < 1) step = 1;
        if (step > 9) step = 9;
        std::string hm_file = std::to_string(step) + ".bmp";
        SDL_Surface* hm = assets::get_image(hm_file);
        if (hm) {
            renderer::blit(hm, 20, 20);
        }

        // Top info bar
        TTF_Font* title_font = assets::font_title(26);
        TTF_Font* word_font = assets::font_bold(36);
        TTF_Font* info_font = assets::font_text(18);

        std::string mode_label = (mode == 0) ? "CAMPAGNE" : ("DÉFI " + std::to_string(mode));
        renderer::draw_text(title_font, mode_label, renderer::COLOR_GOLD, 400, 25);

        std::string score_str = "Score : " + std::to_string(total_score) + "  |  Série : " + std::to_string(streak);
        renderer::draw_text(info_font, score_str, renderer::COLOR_WHITE, 400, 60);

        if (time_limit_sec > 0) {
            int remaining_sec = time_limit_sec - elapsed_sec;
            if (remaining_sec < 0) remaining_sec = 0;
            std::string time_str = "Temps restant : " + std::to_string(remaining_sec) + " s";
            renderer::draw_text_right(info_font, time_str, (remaining_sec <= 20) ? renderer::COLOR_RED : renderer::COLOR_GOLD, 920, 25);
        } else {
            std::string strikes_str = "Erreurs restantes : " + std::to_string(strikes_left);
            renderer::draw_text_right(info_font, strikes_str, (strikes_left <= 2) ? renderer::COLOR_RED : renderer::COLOR_GREEN, 920, 25);
        }
        if (lives >= 0) {
            // The heart is shown as lost as soon as the word is lost (defeat banner)
            draw_lives(strikes_left <= 0 ? lives - 1 : lives);
        }

        // Return button (68x68 at x=25, y=520)
        SDL_Surface* ret_btn = assets::get_image("retour.bmp");
        if (ret_btn) renderer::blit(ret_btn, 25, 520);

        // Sound button (compact 54x54 at x=105, y=527)
        SDL_Surface* snd_btn = audio::is_sound_enabled() ? 
                               assets::get_image("musique-son-haut-parleur-icone-4449-96.bmp") : 
                               assets::get_image("stop_musique.bmp");
        if (snd_btn) renderer::blit(snd_btn, 105, 527);

        // Fullscreen toggle button (68x68 at x=175, y=520)
        renderer::fill_rect(175, 520, 68, 68, 32, 45, 68);
        renderer::draw_rect(175, 520, 68, 68, 160, 130, 65, 2);
        renderer::draw_text_centered(assets::font_bold(18), "F11", renderer::COLOR_GOLD, 209, 532);
        renderer::draw_text_centered(assets::font_text(10), "PLEIN ÉCRAN", renderer::COLOR_WHITE, 209, 558);

        // Word Letters display with stylish card slots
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

        // Citation banner with automatic word-wrap to prevent text overflowing
        // Positioned at (385, 175) to align with top card (385..930) and leave 15px gap with hangman (20..370)
        if (!g_citations.empty()) {
            SDL_Surface* cit_box = assets::get_image("citation_eff.bmp");
            if (cit_box) renderer::blit(cit_box, 385, 175);
            TTF_Font* cit_font = assets::font_text(15);
            TTF_Font* author_font = assets::font_bold(14);
            const std::string& cit = g_citations[citation_idx];
            int cit_center_x = 385 + 545 / 2; // 657
            size_t sep = cit.find(" - ");
            if (sep != std::string::npos) {
                std::string quote = "« " + cit.substr(0, sep) + " »";
                std::string author = "— " + cit.substr(sep + 3);
                int qw = 0, qh = 0;
                TTF_SizeUTF8(cit_font, quote.c_str(), &qw, &qh);
                if (qw > 480) {
                    // Split quote into two balanced lines at middle space
                    size_t mid = quote.length() / 2;
                    size_t best_space = std::string::npos;
                    for (size_t i = 1; i < quote.length() - 1; ++i) {
                        if (quote[i] == ' ') {
                            if (best_space == std::string::npos || 
                                std::abs((int)i - (int)mid) < std::abs((int)best_space - (int)mid)) {
                                best_space = i;
                            }
                        }
                    }
                    if (best_space != std::string::npos) {
                        std::string q1 = quote.substr(0, best_space);
                        std::string q2 = quote.substr(best_space + 1);
                        renderer::draw_text_centered(cit_font, q1, renderer::COLOR_WHITE, cit_center_x, 205);
                        renderer::draw_text_centered(cit_font, q2, renderer::COLOR_WHITE, cit_center_x, 227);
                        renderer::draw_text_centered(author_font, author, renderer::COLOR_GOLD, cit_center_x, 257);
                    } else {
                        renderer::draw_text_centered(cit_font, quote, renderer::COLOR_WHITE, cit_center_x, 218);
                        renderer::draw_text_centered(author_font, author, renderer::COLOR_GOLD, cit_center_x, 258);
                    }
                } else {
                    renderer::draw_text_centered(cit_font, quote, renderer::COLOR_WHITE, cit_center_x, 218);
                    renderer::draw_text_centered(author_font, author, renderer::COLOR_GOLD, cit_center_x, 258);
                }
            } else {
                renderer::draw_text_centered(cit_font, cit, renderer::COLOR_WHITE, cit_center_x, 230);
            }
        }

        // Virtual Keyboard with synchronized key overlays
        renderer::draw_keyboard(correct_letters, wrong_letters);

        // Check Victory
        if (all_found) {
            audio::play_sound(audio::SOUND_WIN);
            int earned = 50 + strikes_left * 15 + (int)secret_chars.size() * 5;
            total_score += earned;
            streak++;
            trophies::record_win(9 - strikes_left, (int)secret_chars.size());

            SDL_Surface* banner = assets::get_image("nice_in_factory.bmp");
            if (banner) renderer::blit(banner, 0, 0);
            renderer::draw_text_centered(title_font, "BRAVO ! MOT TROUVÉ !", renderer::COLOR_GOLD, 475, 230);
            renderer::draw_text_centered(word_font, secret_word, renderer::COLOR_WHITE, 475, 280);
            renderer::draw_text_centered(info_font, "+" + std::to_string(earned) + " points  (Appuyez pour continuer)", renderer::COLOR_GREEN, 475, 340);
            renderer::present();

            SDL_Event ev;
            while (SDL_WaitEvent(&ev)) {
                if (renderer::handle_common_event(ev)) continue;
                if (ev.type == SDL_QUIT) {
                    SDL_PushEvent(&ev); // let the caller / main menu see the quit request
                    return RESULT_EXIT;
                }
                if (ev.type == SDL_KEYDOWN || ev.type == SDL_MOUSEBUTTONUP) break;
            }
            return RESULT_WIN;
        }

        // Check Defeat
        if (strikes_left <= 0) {
            audio::play_sound(audio::SOUND_WRONG);
            streak = 0;
            trophies::record_loss();

            SDL_Surface* banner = assets::get_image("backspace.bmp");
            if (banner) renderer::blit(banner, 0, 160);
            const bool campaign_over = (lives == 1);
            renderer::draw_text_centered(title_font, campaign_over ? "PENDU ! FIN DE LA CAMPAGNE !" : "PENDU ! DÉFAITE !",
                                         renderer::COLOR_RED, 475, 210);
            renderer::draw_text_centered(word_font, secret_word, renderer::COLOR_GOLD, 475, 260);
            if (lives > 0) {
                const int lives_left = lives - 1;
                std::string lives_str = campaign_over
                    ? "Plus aucune vie  -  Score final : " + std::to_string(total_score) + " pts"
                    : "Une vie perdue ! Il vous reste " + std::to_string(lives_left) + (lives_left > 1 ? " vies" : " vie");
                renderer::draw_text_centered(info_font, lives_str, campaign_over ? renderer::COLOR_RED : renderer::COLOR_GOLD, 475, 315);
                renderer::draw_text_centered(info_font, "Appuyez sur une touche pour continuer", renderer::COLOR_WHITE, 475, 350);
            } else {
                renderer::draw_text_centered(info_font, "Appuyez sur une touche pour continuer", renderer::COLOR_WHITE, 475, 320);
            }
            renderer::present();

            SDL_Event ev;
            while (SDL_WaitEvent(&ev)) {
                if (renderer::handle_common_event(ev)) continue;
                if (ev.type == SDL_QUIT) {
                    SDL_PushEvent(&ev);
                    return RESULT_EXIT;
                }
                if (ev.type == SDL_KEYDOWN || ev.type == SDL_MOUSEBUTTONUP) break;
            }
            return RESULT_LOSS;
        }

        renderer::present();

        // Event Handling
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (renderer::handle_common_event(event)) {
                break;
            }
            if (event.type == SDL_QUIT) {
                return RESULT_EXIT;
            } else if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return RESULT_EXIT;
                }
                uint16_t u = event.key.keysym.unicode;
                std::string typed;
                if (u != 0) {
                    typed = utf8::to_upper(utf8::from_unicode(u));
                } else if (event.key.keysym.sym >= SDLK_a && event.key.keysym.sym <= SDLK_z) {
                    typed = std::string(1, 'A' + (event.key.keysym.sym - SDLK_a));
                }

                if (!typed.empty() && utf8::is_alpha(typed) && !guessed_letters.count(typed)) {
                    guessed_letters.insert(typed);
                    bool hit = false;
                    for (const auto& sc : secret_chars) {
                        if (utf8::letters_match(sc, typed)) {
                            hit = true;
                            break;
                        }
                    }
                    if (hit) {
                        audio::play_sound(audio::SOUND_RIGHT);
                        correct_letters.insert(typed);
                    } else {
                        audio::play_sound(audio::SOUND_WRONG);
                        wrong_letters.insert(typed);
                        strikes_left--;
                    }
                }
            } else if (event.type == SDL_MOUSEBUTTONUP) {
                int mx = event.button.x;
                int my = event.button.y;

                if (renderer::point_in_rect(mx, my, 25, 520, 68, 68)) {
                    audio::play_sound(audio::SOUND_CLICK);
                    return RESULT_EXIT;
                }
                if (renderer::point_in_rect(mx, my, 105, 527, 54, 54)) {
                    audio::toggle_sound();
                    audio::play_sound(audio::SOUND_CLICK);
                    break;
                }
                if (renderer::point_in_rect(mx, my, 175, 520, 68, 68)) {
                    renderer::toggle_fullscreen();
                    audio::play_sound(audio::SOUND_CLICK);
                    break;
                }

                char clicked = renderer::get_clicked_key(mx, my);
                if (clicked != 0) {
                    std::string l_str(1, clicked);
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
                    }
                }
            }
        }

        SDL_Delay(16);
    }

    return RESULT_EXIT;
}

void run_campaign() {
    int total_score = 0;
    int streak = 0;
    int elapsed = 0;
    int lives = CAMPAIGN_LIVES;

    while (lives > 0) {
        std::string secret = get_random_word();
        RoundResult res = play_one_word(0, secret, total_score, streak, 0, elapsed, lives);

        if (res == RESULT_EXIT) {
            break;
        }
        if (res == RESULT_LOSS) {
            lives--; // the campaign stops after the third lost word
        }
    }

    if (total_score > 0) {
        if (scores::qualifies_for_top(0, total_score)) {
            int rank = scores::add_score(0, prompt_pseudo(total_score, 1), total_score);
            (void)rank;
        }
    }
}

void run_challenge(int challenge_id) {
    int total_score = 0;
    int streak = 0;
    int elapsed = 0;
    int max_words = (challenge_id == 1) ? 15 : ((challenge_id == 2) ? 5 : 999);
    int time_limit = (challenge_id == 3) ? 120 : 0; // 2 minutes for chrono

    int words_played = 0;

    while (words_played < max_words) {
        std::string secret = get_random_word();
        RoundResult res = play_one_word(challenge_id, secret, total_score, streak, time_limit, elapsed);

        if (res == RESULT_EXIT) {
            break;
        }

        words_played++;
        if (challenge_id == 3 && elapsed >= time_limit) {
            break; // Time out
        }
        if (challenge_id == 2 && res == RESULT_LOSS) {
            break; // Défi 5: 0 error allowed
        }
    }

    trophies::record_challenge_completed(challenge_id, total_score);

    if (total_score > 0) {
        if (scores::qualifies_for_top(challenge_id, total_score)) {
            int rank = scores::add_score(challenge_id, prompt_pseudo(total_score, 1), total_score);
            (void)rank;
        }
    }
}

} // namespace game
