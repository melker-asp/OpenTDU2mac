#include "shared.h"
#include "platform_mac.h"

#if defined( __APPLE__ )

#include "cmd_line.h"
#include "core/watchdog.h"

#include <CoreFoundation/CoreFoundation.h>
#include <SDL3/SDL.h>

#include <ctime>

namespace {
constexpr const char *kGameFolderName = "Test Drive Unlimited 2";
constexpr const char *kSavedFolderFile = "game_folder.txt";

// The "path" values of a libraryfolders.vdf, as written (a Windows Steam writes
// "C:\\Program Files (x86)\\Steam", with every backslash doubled).
std::vector<std::string> ReadLibraryPaths( const std::filesystem::path &vdf ) {
    std::vector<std::string> paths;
    std::ifstream file( vdf );
    std::string line;
    while ( std::getline( file, line ) ) {
        // "path"  "<value>"
        const size_t key = line.find( "\"path\"" );
        if ( key == std::string::npos ) {
            continue;
        }
        const size_t first = line.find( '"', key + 6 );
        const size_t last = line.rfind( '"' );
        if ( first == std::string::npos || last <= first ) {
            continue;
        }
        std::string value;
        for ( size_t i = first + 1; i < last; i++ ) {
            if ( line[i] == '\\' && i + 1 < last && line[i + 1] == '\\' ) {
                i++;
            }
            value += line[i];
        }
        paths.push_back( value );
    }
    return paths;
}

void AddGameFolder( const std::filesystem::path &steam, std::vector<std::filesystem::path> &out ) {
    std::error_code ec;
    const std::filesystem::path folder = steam / "steamapps" / "common" / kGameFolderName;
    if ( std::filesystem::is_directory( folder, ec ) &&
         std::find( out.begin(), out.end(), folder ) == out.end() ) {
        out.push_back( folder );
    }
}

// A Wine prefix (a CrossOver bottle is one): Steam on its drive C, and the
// libraries on other drives through the prefix's drive letter links.
void AddWinePrefix( const std::filesystem::path &prefix, std::vector<std::filesystem::path> &out ) {
    for ( const char *pProgramFiles : { "Program Files (x86)", "Program Files" } ) {
        const std::filesystem::path steam = prefix / "drive_c" / pProgramFiles / "Steam";
        AddGameFolder( steam, out );
        for ( std::string library : ReadLibraryPaths( steam / "steamapps" / "libraryfolders.vdf" ) ) {
            if ( library.size() < 2 || library[1] != ':' ) {
                continue;
            }
            const char drive = static_cast<char>( tolower( static_cast<unsigned char>( library[0] ) ) );
            std::replace( library.begin(), library.end(), '\\', '/' );
            const size_t rest = library.find_first_not_of( '/', 2 );
            const std::filesystem::path root = drive == 'c' ? prefix / "drive_c"
                                                            : prefix / "dosdevices" / ( std::string( 1, drive ) + ":" );
            AddGameFolder( rest == std::string::npos ? root : root / library.substr( rest ), out );
        }
    }
}

struct FolderDialog {
    std::atomic<bool> bDone{ false };
    std::string Path;
};

void SDLCALL OnFolderChosen( void *pUserData, const char *const *ppFiles, int ) {
    FolderDialog &dialog = *static_cast<FolderDialog *>( pUserData );
    if ( ppFiles != nullptr && ppFiles[0] != nullptr ) {
        dialog.Path = ppFiles[0];
    }
    dialog.bDone = true;
}
} // namespace

std::vector<std::filesystem::path> PlatformMac::FindSteamGameFolders() {
    std::vector<std::filesystem::path> folders;
    const char *pHome = getenv( "HOME" );
    if ( pHome == nullptr ) {
        return folders;
    }
    const std::filesystem::path home( pHome );
    const std::filesystem::path support = home / "Library" / "Application Support";

    std::vector<std::filesystem::path> prefixes;
    std::error_code ec;
    for ( const auto &entry : std::filesystem::directory_iterator( support / "CrossOver" / "Bottles", ec ) ) {
        prefixes.push_back( entry.path() );
    }
    std::sort( prefixes.begin(), prefixes.end() );
    prefixes.push_back( home / ".wine" );
    for ( const std::filesystem::path &prefix : prefixes ) {
        AddWinePrefix( prefix, folders );
    }

    const std::filesystem::path steam = support / "Steam";
    AddGameFolder( steam, folders );
    for ( const std::string &library : ReadLibraryPaths( steam / "steamapps" / "libraryfolders.vdf" ) ) {
        AddGameFolder( library, folders );
    }
    return folders;
}

bool PlatformMac::IsAppBundle() {
    CFBundleRef bundle = CFBundleGetMainBundle();
    CFURLRef url = bundle != nullptr ? CFBundleCopyBundleURL( bundle ) : nullptr;
    if ( url == nullptr ) {
        return false;
    }
    char path[1024] = {};
    CFURLGetFileSystemRepresentation( url, true, reinterpret_cast<UInt8 *>( path ), sizeof( path ) );
    CFRelease( url );
    return std::filesystem::path( path ).extension() == ".app";
}

std::filesystem::path PlatformMac::GetUserDataFolder() {
    const char *pFolder = CmdLine::GetArgValue( "-userdata" );
    if ( pFolder == nullptr ) {
        pFolder = SDL_getenv( "OTDU2_USER_DIR" );
    }
    std::filesystem::path folder;
    if ( pFolder != nullptr ) {
        folder = pFolder;
    } else if ( char *pPrefPath = SDL_GetPrefPath( "OpenTDU2", "OpenTDU2" ) ) {
        folder = pPrefPath;
        SDL_free( pPrefPath );
    }
    std::error_code ec;
    std::filesystem::create_directories( folder, ec );
    return folder;
}

std::filesystem::path PlatformMac::GetSavedGameFolder() {
    std::ifstream file( GetUserDataFolder() / kSavedFolderFile );
    std::string line;
    std::getline( file, line );
    return line;
}

std::filesystem::path PlatformMac::ChooseGameFolder( bool ( *pIsGameFolder )( const std::filesystem::path & ) ) {
    if ( !SDL_Init( SDL_INIT_VIDEO ) ) {
        return {};
    }
    const char *pMessage = "OpenTDU2 needs the files of your own copy of Test Drive Unlimited 2 and did not find them.\n\n"
                           "Choose the folder \"Test Drive Unlimited 2\", the one that holds the folder \"Euro\". "
                           "With CrossOver it is in the bottle, under "
                           "drive_c/Program Files (x86)/Steam/steamapps/common.";
    while ( true ) {
        const SDL_MessageBoxButtonData buttons[] = {
            { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Choose Folder" },
            { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Quit" },
        };
        SDL_MessageBoxData box = {};
        box.flags = SDL_MESSAGEBOX_INFORMATION;
        box.title = "The game files were not found";
        box.message = pMessage;
        box.numbuttons = 2;
        box.buttons = buttons;
        int button = 0;
        if ( !SDL_ShowMessageBox( &box, &button ) || button != 1 ) {
            return {};
        }

        // The panel opens in the bottles folder: the Finder hides ~/Library.
        const char *pHome = getenv( "HOME" );
        std::filesystem::path start = std::filesystem::path( pHome != nullptr ? pHome : "/" );
        const std::filesystem::path bottles = start / "Library" / "Application Support" / "CrossOver" / "Bottles";
        std::error_code ec;
        if ( std::filesystem::is_directory( bottles, ec ) ) {
            start = bottles;
        }
        FolderDialog dialog;
        SDL_ShowOpenFolderDialog( OnFolderChosen, &dialog, nullptr, start.c_str(), false );
        while ( !dialog.bDone ) {
            SDL_Event event;
            SDL_WaitEventTimeout( &event, 50 );
            Watchdog::Beat( "folder dialog", 0 );
        }
        if ( dialog.Path.empty() ) {
            continue; // cancelled: back to the message, which can quit
        }
        if ( pIsGameFolder( dialog.Path ) ) {
            std::ofstream( GetUserDataFolder() / kSavedFolderFile ) << dialog.Path << "\n";
            return dialog.Path;
        }
        pMessage = "That folder does not hold the game: there is no folder \"Euro/Bnk\" in it.\n\n"
                   "Choose the folder \"Test Drive Unlimited 2\" itself.";
    }
}

bool PlatformMac::IsMainThreadInCocoaLoop() {
    CFStringRef mode = CFRunLoopCopyCurrentMode( CFRunLoopGetMain() );
    if ( mode == nullptr ) {
        return false;
    }
    const bool bCocoaLoop = CFStringCompare( mode, CFSTR( "NSEventTrackingRunLoopMode" ), 0 ) == kCFCompareEqualTo ||
                            CFStringCompare( mode, CFSTR( "NSModalPanelRunLoopMode" ), 0 ) == kCFCompareEqualTo;
    CFRelease( mode );
    return bCocoaLoop;
}

int64_t PlatformMac::GetAwakeMs() {
    return static_cast<int64_t>( clock_gettime_nsec_np( CLOCK_UPTIME_RAW ) / 1000000 );
}

#endif
