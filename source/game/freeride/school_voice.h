#pragma once

#include <memory>
#include <string>

// The racing school instructors' end-of-test lines (docs/re/licenses_spec.md 12.4 / 12.5): pack_racingschool__<lang>.bnk holds
// sound/voices/<lang>/rs{a,b,c}/rs?_endtest_win_01..02 and rs?_endtest_loose_01..04 (Marco / Jane / Todd) [DATA]. Retail plays one
// with the end-of-test cinematic (M_<SCHOOL>_WIN_nn / _LOOSE_nn); the port plays the line under the result cart [INF: the pick
// among the numbered lines is random]. -noschoolvoice turns it off.
namespace SchoolVoice {

// letter: the school (A asphalt / B dirt / C classic); bWon: the test passed.
void PlayEndOfTest( char letter, bool bWon );
// One storyline line of scenarics/packs/<pack>__<lang>.bnk, by its name without "_VOICE_STORYLINE.wav" (Todd's FROG lesson,
// Marco's drive home on Hawaii). Returns its length in seconds, 0 when it could not be played.
float PlayPackLine( const std::string &pack, const std::string &line );
void Stop();

} // namespace SchoolVoice
