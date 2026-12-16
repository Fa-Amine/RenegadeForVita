/*
** Renegade for Vita port.
** Stand-in for BINKMovie.cpp. The original plays cutscenes through RAD's Bink
** SDK, which is proprietary and not part of EA's release. Until the port gets
** its own video player, every movie is reported as finished straight away, so
** the game skips cutscenes and carries on.
*/

#include "BINKMovie.h"

void BINKMovie::Play(const char *, const char *, FontCharsClass *) {}
void BINKMovie::Stop() {}
void BINKMovie::Update() {}
void BINKMovie::Render() {}
void BINKMovie::Init() {}
void BINKMovie::Shutdown() {}
bool BINKMovie::Is_Complete() { return true; }
