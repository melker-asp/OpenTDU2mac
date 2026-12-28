#pragma once

#include "flash/flash_player.h"

// The prompt text of a menu the port draws itself: the keyboard's keys or the pad's buttons, by the same rule as the
// movies' button icons (the "Button prompts" option; Auto = the device used last).
inline bool AreKeyHintsShown() { return FlashPlayer::GetPromptPlatform() == 1; }
inline const char *KeyHint( const char *pPad, const char *pKeys ) { return AreKeyHintsShown() ? pKeys : pPad; }
