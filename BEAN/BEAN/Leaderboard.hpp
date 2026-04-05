//Nichelle
#pragma once

#include <string>
#include <vector>

// Leaderboard Data Structures

// Represents a single high-score record.
// Stores the player's name and their final calculated score 
// for the local ranking table.
struct LeaderboardEntry {
    std::string name;
    int score;
};

// Data Persistence Functions

// Writes the player's performance to the local save file.
// It opens the "highscores.txt" file, inserts the new entry, 
// and sorts the list so only the top players are kept.
void SaveScore(const std::string& name, int score);

// Reads the stored high scores from the hard drive.
// Returns a vector of LeaderboardEntry structs, which is 
// then used by the Game Over screen to display the Top 10.
std::vector<LeaderboardEntry> LoadLeaderboard();