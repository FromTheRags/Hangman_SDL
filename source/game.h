#ifndef GAME_H
#define GAME_H

#include <string>

namespace game {

// Runs the main campaign game mode
void run_campaign();

// Runs a specific challenge (1: 15 words, 2: 5 words, 3: Contre-la-montre)
void run_challenge(int challenge_id);

} // namespace game

#endif // GAME_H
