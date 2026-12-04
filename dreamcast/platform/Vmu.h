#pragma once
#include "ScoreCodec.h"
namespace dc {
bool vmuLoadScores(ScoreTable& table);
bool vmuSaveScores(const ScoreTable& table);
// Checks attachment once a second; only sends LCD data on connection/retry.
void vmuPollDisplay();
const char* vmuStatus();
}
