#pragma once
#include <string>
#include <vector>

struct LeaderboardEntry {
    std::string name;
    int score;
};

// Functions to handle the data
void SaveScore(const std::string& name, int score);
std::vector<LeaderboardEntry> LoadLeaderboard();