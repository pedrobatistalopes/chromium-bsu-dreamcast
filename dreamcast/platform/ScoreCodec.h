#pragma once
#include <cstddef>
#include <cstdint>
namespace dc {
constexpr unsigned ScoreSkills = 9, ScoreRanks = 5;
constexpr unsigned ScorePayloadSize = 24 + ScoreSkills * ScoreRanks * 8;
struct ScoreEntry { float score; uint32_t date; bool player; };
struct ScoreTable {
    ScoreEntry entries[ScoreSkills][ScoreRanks];
    float lastScore;
    uint8_t lastSkill; // 0 means no finished run yet.
};
bool encodeScores(const ScoreTable& table, uint8_t* data, size_t size);
// Validate the entire payload before replacing the caller's table.
bool decodeScores(const uint8_t* data, size_t size, ScoreTable& table);
}
