#ifndef TROPHIES_H
#define TROPHIES_H

#include <string>
#include <vector>

namespace trophies {

struct Trophy {
    std::string title;
    std::string description;
    bool unlocked = false;
    int current_stars = 0; // 0 to 3
};

void init();
void show_trophies_screen();

// Progression triggers
void record_win(int errors_made, int word_length);
void record_loss();
void record_challenge_completed(int challenge_id, int score);

} // namespace trophies

#endif // TROPHIES_H
