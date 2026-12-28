#pragma once

#if defined( __APPLE__ )

#include <filesystem>
#include <vector>

// The parts of the port that only exist on macOS: where the game is installed,
// where the user's files go and what to say when the game cannot be found.
namespace PlatformMac {

// "Test Drive Unlimited 2" folders of the Steam installs on this Mac: every
// CrossOver bottle, the default Wine prefix and the native Steam client, with
// the extra library folders each Steam knows (steamapps/libraryfolders.vdf).
// The folders exist, but whether the game data is complete is up to the caller.
std::vector<std::filesystem::path> FindSteamGameFolders();

// True when the executable sits in an .app bundle (started from the Finder:
// there is no terminal to read the log in, and the current folder is '/').
bool IsAppBundle();

// The folder of the saves, the settings and the log before GSFile exists:
// -userdata, OTDU2_USER_DIR, or ~/Library/Application Support/OpenTDU2/OpenTDU2.
std::filesystem::path GetUserDataFolder();

// The game folder the player picked in ChooseGameFolder (empty = never asked).
std::filesystem::path GetSavedGameFolder();

// Explains that the game was not found and lets the player pick its folder.
// The choice is saved for the next start. Empty = the player gave up.
std::filesystem::path ChooseGameFolder( bool ( *pIsGameFolder )( const std::filesystem::path & ) );

// True while Cocoa runs its own loop on the main thread (an open menu, a window
// being resized, an alert). The frame loop then stands still without being hung.
bool IsMainThreadInCocoaLoop();

// Milliseconds that do not count the time the Mac was asleep.
int64_t GetAwakeMs();

} // namespace PlatformMac

#endif
