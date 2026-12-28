#pragma once

#include "flash/flash_player.h"
#include "input/gs_input.h"

// Gives a movie this frame's mouse (FlashPlayer::updateMouse). True when the
// pointer is on one of its buttons.
inline bool SendMouse( FlashPlayer &player ) {
    return gpInput != nullptr && player.updateMouse( gpInput->getMouseX(), gpInput->getMouseY(), gpInput->wasMouseMoved(),
                                                     gpInput->wasMouseClicked(), gpInput->wasMouseReleased() );
}
