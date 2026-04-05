//Nichelle
#include "Leaderboard.hpp"
#include <fstream>
#include <algorithm>

void SaveScore(const std::string& name, int score) {
    // std::ios::app means "Append" - it adds to the end of the file
    std::ofstream outFile("Assets/leaderboard.txt", std::ios::app);
    if (outFile.is_open()) {
        outFile << name << " " << score << std::endl;
        outFile.close();
    }
}

std::vector<LeaderboardEntry> LoadLeaderboard() {
    std::vector<LeaderboardEntry> scores;
    std::ifstream inFile("Assets/leaderboard.txt");
    std::string name;
    int score;

    // Read every name-score pair in the file
    while (inFile >> name >> score) {
        scores.push_back({ name, score });
    }
    inFile.close();

    // Sort: Highest score at index 0
    std::sort(scores.begin(), scores.end(), [](const LeaderboardEntry& a, const LeaderboardEntry& b) {
        return a.score > b.score;
        });

    return scores;
}