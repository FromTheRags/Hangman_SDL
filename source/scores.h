#ifndef SCORES_H
#define SCORES_H

#include <string>
#include <vector>

namespace scores {

struct ScoreEntry {
    std::string pseudo;
    int score = 0;
};

// Mode 0: Campagne, 1: Défi 15, 2: Défi 5, 3: Contre-la-montre
std::vector<ScoreEntry> load_scores(int mode);
void save_scores(int mode, const std::vector<ScoreEntry>& entries);

// Returns true if new score qualifies for top 10
bool qualifies_for_top(int mode, int score);

// Adds score and saves; returns rank achieved (1 to 10), or 0 if not ranked
int add_score(int mode, const std::string& pseudo, int score);

// Interactive screen for viewing leaderboards
void show_scores_screen();

} // namespace scores

#endif // SCORES_H
