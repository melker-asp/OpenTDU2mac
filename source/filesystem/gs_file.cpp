#include "shared.h"
#include "gs_file.h"

#include "big_archive.h"
#include "mod_folder.h"
#include "core/path_utf8.h"

#include "system/cmd_line.h"
#include "system/platform_mac.h"

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_stdinc.h>

#include <unordered_set>

GSFile *gpFile = nullptr;

namespace {
std::string NormalizeGamePath( const char *pPath ) {
    std::string normalized;
    normalized.reserve( strlen( pPath ) );
    for ( const char *p = pPath; *p != '\0'; p++ ) {
        char c = ( *p == '\\' ) ? '/' : *p;
        if ( c == '/' && !normalized.empty() && normalized.back() == '/' ) {
            continue;
        }
        normalized += c;
    }
    while ( normalized.size() > 2 && normalized[0] == '.' &&
            normalized[1] == '/' ) {
        normalized.erase( 0, 2 );
    }
    return normalized;
}

bool HasBankFolder( const std::filesystem::path &root ) {
    std::error_code ec;
    if ( !std::filesystem::is_directory( root, ec ) ) {
        return false;
    }
    for ( const auto &entry : std::filesystem::directory_iterator( root, ec ) ) {
        if ( entry.is_directory() &&
             ToLower( entry.path().filename().string() ) == "euro" ) {
            for ( const auto &sub :
                  std::filesystem::directory_iterator( entry.path(), ec ) ) {
                if ( sub.is_directory() &&
                     ToLower( sub.path().filename().string() ) == "bnk" ) {
                    return true;
                }
            }
        }
    }
    return false;
}
} // namespace

GSFile::GSFile() { gpFile = this; }

GSFile::~GSFile() { gpFile = nullptr; }

bool GSFile::findGameRoot() {
    std::vector<std::filesystem::path> candidates;

    const char *pGameDirArg = CmdLine::GetArgValue( "-game" );
    if ( pGameDirArg != nullptr ) {
        candidates.push_back( pGameDirArg );
    }

    const char *pGameDirEnv = SDL_getenv( "OTDU2_GAME_DIR" );
    if ( pGameDirEnv != nullptr ) {
        candidates.push_back( pGameDirEnv );
    }

    std::error_code ec;
    candidates.push_back( std::filesystem::current_path( ec ) );

    const char *pBasePath = SDL_GetBasePath();
    if ( pBasePath != nullptr ) {
        std::filesystem::path basePath( pBasePath );
        for ( uint32_t i = 0; i < 5 && !basePath.empty(); i++ ) {
            candidates.push_back( basePath );
            basePath = basePath.parent_path();
        }
    }
#if defined( __APPLE__ )
    // Then the folder picked in an earlier start, and the installed Steam games.
    if ( const std::filesystem::path saved = PlatformMac::GetSavedGameFolder(); !saved.empty() ) {
        candidates.push_back( saved );
    }
    const std::vector<std::filesystem::path> steamFolders = PlatformMac::FindSteamGameFolders();
    candidates.insert( candidates.end(), steamFolders.begin(), steamFolders.end() );
#endif

    for ( const auto &candidate : candidates ) {
        if ( HasBankFolder( candidate ) ) {
            gameRoot = std::filesystem::absolute( candidate, ec );
            return true;
        }
    }
#if defined( __APPLE__ )
    // Started from the Finder: nobody sees the log, so ask.
    if ( PlatformMac::IsAppBundle() ) {
        gameRoot = PlatformMac::ChooseGameFolder( HasBankFolder );
        return !gameRoot.empty();
    }
#endif
    return false;
}

// Mounts every .map / .big pair of a folder (the game root, a mod). The names are searched from the
// last to the first, so an update archive ("TDU2v*") would win over the base
// ones ("bigfile_*") [INF]; the five retail Steam archives share no entry [DATA].
void GSFile::mountArchives( const std::filesystem::path &folder, std::vector<MountedArchive> &outArchives ) {
    if ( CmdLine::HasArg( "-nobigfiles" ) ) {
        return;
    }
    std::vector<std::filesystem::path> maps;
    std::error_code ec;
    for ( const auto &entry : std::filesystem::directory_iterator( folder, ec ) ) {
        if ( ToLower( PathToUtf8( entry.path().extension() ) ) == ".map" &&
             PathToUtf8( entry.path().filename() )[0] != '.' ) {
            maps.push_back( entry.path() );
        }
    }
    std::sort( maps.begin(), maps.end(), []( const auto &a, const auto &b ) {
        return ToLower( PathToUtf8( a.filename() ) ) > ToLower( PathToUtf8( b.filename() ) );
    } );
    size_t numEntries = 0, numMounted = 0;
    for ( const std::filesystem::path &map : maps ) {
        MountedArchive mounted;
        mounted.Name = PathToUtf8( map.stem() );
        mounted.pArchive = std::make_unique<BigArchive>();
        std::string error;
        if ( !mounted.pArchive->open( map, error ) ) {
            OTDU_LOG_WARN( "Bigfile '%s' ignored: %s\n", mounted.Name.c_str(), error.c_str() );
            continue;
        }
        numEntries += mounted.pArchive->getEntries().size();
        outArchives.push_back( std::move( mounted ) );
        numMounted++;
    }
    if ( numMounted > 0 ) {
        OTDU_LOG_INFO( "Bigfiles: %zu archives, %zu files in '%s'\n", numMounted, numEntries,
                       PathToUtf8( folder ).c_str() );
    }
}

bool GSFile::initialize( TestDriveGameInstance *pInstance ) {
    GameSystem::initialize( pInstance );

    if ( !findGameRoot() ) {
        OTDU_LOG_ERROR(
            "Could not find the TDU2 game folder (a folder containing "
            "Euro/Bnk). Use '-game <path>' or set OTDU2_GAME_DIR.\n" );
#if defined( __APPLE__ )
        OTDU_LOG_ERROR( "Steam in a CrossOver bottle and the Steam app of this Mac were searched too: "
                        "is the game installed there?\n" );
#endif
        return false;
    }
    OTDU_LOG_INFO( "Game root: '%s'\n", gameRoot.string().c_str() );
    mountArchives( gameRoot, archives );

    // -userdata <path> / OTDU2_USER_DIR: override the save and settings folder.
    // SDL_GetPrefPath() returns a single folder per user, shared by every copy
    // of the game, so two working trees would overwrite each other's saves.
    std::error_code ec;
    const char *pUserDataArg = CmdLine::GetArgValue( "-userdata" );
    const char *pUserDataEnv = SDL_getenv( "OTDU2_USER_DIR" );
    const char *pUserData =
        pUserDataArg != nullptr ? pUserDataArg : pUserDataEnv;
    if ( pUserData != nullptr ) {
        userDataFolder = std::filesystem::absolute( pUserData, ec );
    } else {
        char *pPrefPath = SDL_GetPrefPath( "OpenTDU2", "OpenTDU2" );
        if ( pPrefPath != nullptr ) {
            userDataFolder = pPrefPath;
            SDL_free( pPrefPath );
        } else {
            userDataFolder = gameRoot / "OpenTDU2";
        }
    }
    std::filesystem::create_directories( userDataFolder, ec );
    OTDU_LOG_INFO( "User data folder: '%s'\n",
                   userDataFolder.string().c_str() );

    // Mod overlay: '<modsRoot>/<game path>' shadows the game file with the
    // same path on every read. Defaults to '<user data>/mods' so two game
    // copies with different -userdata do not share mods; '-mods <dir>' or
    // OTDU2_MODS_DIR overrides it, -nomods disables the overlay entirely.
    if ( !CmdLine::HasArg( "-nomods" ) ) {
        const char *pModsArg = CmdLine::GetArgValue( "-mods" );
        const char *pModsEnv = SDL_getenv( "OTDU2_MODS_DIR" );
        const char *pMods = pModsArg != nullptr ? pModsArg : pModsEnv;
        if ( pMods != nullptr ) {
            modsRoot = std::filesystem::absolute( pMods, ec );
        } else {
            modsRoot = userDataFolder / "mods";
        }
        ec.clear();
        std::filesystem::create_directories( modsRoot, ec );
        if ( !std::filesystem::is_directory( modsRoot, ec ) ) {
            OTDU_LOG_WARN( "Mod overlay folder '%s' is unusable, disabled\n",
                           modsRoot.string().c_str() );
            modsRoot.clear();
        } else {
            OTDU_LOG_INFO( "Mod overlay folder: '%s'\n",
                           modsRoot.string().c_str() );
            // Enabled mod packages ('<mods>/enabled.txt', written by the launcher's Mods page).
            std::ifstream enabledList( modsRoot / "enabled.txt" );
            std::string line;
            addModLayers( modsRoot );
            while ( std::getline( enabledList, line ) ) {
                if ( line.rfind( "\xEF\xBB\xBF", 0 ) == 0 ) {
                    line.erase( 0, 3 ); // the UTF-8 mark some editors write
                }
                const size_t first = line.find_first_not_of( " \t\r\n" );
                const size_t last = line.find_last_not_of( " \t\r\n" );
                if ( first == std::string::npos || line[first] == '#' ) {
                    continue;
                }
                const std::string name = line.substr( first, last - first + 1 );
                // A package name is one folder name: no separators, no '..'.
                if ( name.find_first_of( "/\\:" ) != std::string::npos || name == ".." || name == "." ) {
                    OTDU_LOG_WARN( "Mod package '%s' ignored: not a plain folder name\n", name.c_str() );
                    continue;
                }
                const std::filesystem::path folder = modsRoot / "packages" / name;
                if ( std::filesystem::is_directory( folder, ec ) ) {
                    modPackages.push_back( folder );
                    addModLayers( folder );
                    OTDU_LOG_INFO( "Mod package enabled: '%s'\n", name.c_str() );
                } else {
                    OTDU_LOG_WARN( "Mod package '%s' is enabled but its folder is missing\n", name.c_str() );
                }
            }
            logMods();
        }
    }
    return true;
}

void GSFile::addModLayers( const std::filesystem::path &folder ) {
    for ( const std::filesystem::path &root : FindModRoots( folder ) ) {
        modLayers.push_back( root );
        mountArchives( root, modArchives );
        if ( root != folder ) {
            OTDU_LOG_INFO( "Mod folder with its own game folders: '%s'\n",
                           PathToUtf8( root.lexically_relative( modsRoot ) ).c_str() );
        }
    }
}

void GSFile::logMods() {
    std::error_code ec;
    for ( const auto &entry : std::filesystem::directory_iterator( modsRoot / "packages", ec ) ) {
        if ( entry.is_directory( ec ) && !isModEnabled( PathToUtf8( entry.path().filename() ).c_str() ) ) {
            OTDU_LOG_INFO( "Mod package '%s' is not enabled (enabled.txt does not name it)\n",
                           PathToUtf8( entry.path().filename() ).c_str() );
        }
    }
    // The Euro folders: which files replace one of the game's.
    for ( const std::filesystem::path &layer : modLayers ) {
        const auto euro = resolveCaseInsensitive( layer, "euro" );
        if ( !euro.has_value() ) {
            continue;
        }
        size_t numReplaced = 0, numNew = 0;
        auto it = std::filesystem::recursive_directory_iterator( *euro, ec );
        for ( ; !ec && it != std::filesystem::recursive_directory_iterator(); it.increment( ec ) ) {
            if ( !it->is_regular_file( ec ) || PathToUtf8( it->path().filename() )[0] == '.' ) {
                continue;
            }
            const std::string gamePath =
                ToLower( "euro/" + it->path().lexically_relative( *euro ).generic_u8string() );
            const uint64_t hash = BigPathHash( gamePath );
            const bool bInGame =
                std::any_of( archives.begin(), archives.end(),
                             [&]( const MountedArchive &mounted ) {
                                 return mounted.pArchive->findHash( hash ) != nullptr;
                             } ) ||
                resolveCaseInsensitive( gameRoot, gamePath ).has_value();
            numReplaced += bInGame ? 1 : 0;
            numNew += bInGame ? 0 : 1;
            constexpr size_t kMaxNamed = 10;
            if ( !bInGame && numNew <= kMaxNamed ) {
                OTDU_LOG_INFO( "Mod file '%s' is new: the game has no file of that name\n", gamePath.c_str() );
            }
        }
        OTDU_LOG_INFO( "Mods in '%s': %zu file(s) replace one of the game's, %zu new\n", PathToUtf8( layer ).c_str(),
                       numReplaced, numNew );
    }
    // Files beside them that cannot work where they are.
    std::vector<std::filesystem::path> folders = modPackages;
    folders.insert( folders.begin(), modsRoot );
    for ( const std::filesystem::path &folder : folders ) {
        auto it = std::filesystem::recursive_directory_iterator( folder, ec );
        for ( ; !ec && it != std::filesystem::recursive_directory_iterator(); it.increment( ec ) ) {
            const std::string name = ToLower( PathToUtf8( it->path().filename() ) );
            if ( it->is_directory( ec ) ) {
                if ( name == "euro" || name == "__macosx" || ( folder == modsRoot && name == "packages" ) ) {
                    it.disable_recursion_pending();
                }
                continue;
            }
            // "Physics.cpr" and the like do lie beside the Euro folder.
            const bool bGameFile =
                std::find( modLayers.begin(), modLayers.end(), it->path().parent_path() ) != modLayers.end() &&
                resolveCaseInsensitive( gameRoot, name ).has_value();
            const std::string problem = FindStrayFileProblem( it->path() );
            if ( !problem.empty() && !bGameFile ) {
                OTDU_LOG_WARN( "Mod file '%s' is not used: %s\n",
                               PathToUtf8( it->path().lexically_relative( modsRoot ) ).c_str(), problem.c_str() );
            }
        }
    }
}

bool GSFile::isModEnabled( const char *pId ) const {
    if ( pId == nullptr ) {
        return false;
    }
    for ( const std::filesystem::path &folder : modPackages ) {
        if ( folder.filename().string() == pId ) {
            return true;
        }
    }
    return false;
}

void GSFile::terminate() {
    stopPrefetch();
    resolvedPathCache.clear();
}

std::optional<std::filesystem::path>
GSFile::resolveCaseInsensitive( const std::filesystem::path &base,
                                const std::string &normalizedPath ) {
    std::filesystem::path current = base;
    size_t start = 0;
    std::error_code ec;
    while ( start < normalizedPath.size() ) {
        size_t end = normalizedPath.find( '/', start );
        if ( end == std::string::npos ) {
            end = normalizedPath.size();
        }
        std::string component = normalizedPath.substr( start, end - start );
        start = end + 1;
        if ( component.empty() || component == "." ) {
            continue;
        }

        std::filesystem::path direct = current / component;
        if ( std::filesystem::exists( direct, ec ) ) {
            current = direct;
            continue;
        }

        const std::string lowerComponent = ToLower( component );
        bool bFound = false;
        for ( const auto &entry :
              std::filesystem::directory_iterator( current, ec ) ) {
            if ( ToLower( entry.path().filename().string() ) ==
                 lowerComponent ) {
                current = entry.path();
                bFound = true;
                break;
            }
        }
        if ( !bFound ) {
            return std::nullopt;
        }
    }
    return current;
}

std::optional<std::filesystem::path> GSFile::resolvePath( const char *pPath ) {
    auto resolved = resolveLoose( pPath );
    return resolved.has_value() ? std::optional( std::move( resolved->Path ) ) : std::nullopt;
}

std::optional<GSFile::ResolvedPath> GSFile::resolveLoose( const char *pPath ) {
    if ( pPath == nullptr || *pPath == '\0' ) {
        return std::nullopt;
    }

    std::filesystem::path asIs( pPath );
    std::error_code ec;
    if ( asIs.is_absolute() && std::filesystem::exists( asIs, ec ) ) {
        return ResolvedPath{ asIs, false };
    }

    std::string normalized = NormalizeGamePath( pPath );
    std::string key = ToLower( normalized );
    {
        std::lock_guard<std::mutex> lock( cacheMutex );
        auto it = resolvedPathCache.find( key );
        if ( it != resolvedPathCache.end() ) {
            return it->second;
        }
    }

    // Mod overlay first: a file with the same game path inside the mods
    // folder replaces the game file. The result is cached like any other
    // resolution, so files added to the mods folder after a path was already
    // resolved (or looked up and missed) are only seen after a restart.
    for ( const std::filesystem::path &layer : modLayers ) {
        auto modded = resolveCaseInsensitive( layer, normalized );
        if ( !modded.has_value() ) {
            continue;
        }
        {
            std::lock_guard<std::mutex> lock( cacheMutex );
            if ( badModFiles.count( ToLower( PathToUtf8( *modded ) ) ) != 0 ) {
                continue;
            }
        }
        const std::string problem = FindModFileProblem( *modded );
        std::lock_guard<std::mutex> lock( cacheMutex );
        if ( !problem.empty() ) {
            if ( badModFiles.insert( ToLower( PathToUtf8( *modded ) ) ).second ) {
                OTDU_LOG_WARN( "Mod file '%s' is not used: %s\n", PathToUtf8( *modded ).c_str(), problem.c_str() );
            }
            continue;
        }
        const ResolvedPath resolved = { *modded, true };
        if ( resolvedPathCache.emplace( key, resolved ).second ) {
            OTDU_LOG_INFO( "Mod overlay: '%s' -> '%s'\n", normalized.c_str(), PathToUtf8( *modded ).c_str() );
        }
        return resolved;
    }

    auto resolved = resolveCaseInsensitive( gameRoot, normalized );
    if ( !resolved.has_value() ) {
        return std::nullopt;
    }
    std::lock_guard<std::mutex> lock( cacheMutex );
    return resolvedPathCache[key] = ResolvedPath{ *resolved, false };
}

bool GSFile::rejectModFile( const char *pPath, const char *pReason ) {
    const auto resolved = resolveLoose( pPath );
    if ( !resolved.has_value() || !resolved->bMod ) {
        return false;
    }
    std::lock_guard<std::mutex> lock( cacheMutex );
    if ( badModFiles.insert( ToLower( PathToUtf8( resolved->Path ) ) ).second ) {
        OTDU_LOG_WARN( "Mod file '%s' is not used: %s\n", PathToUtf8( resolved->Path ).c_str(), pReason );
    }
    resolvedPathCache.erase( ToLower( NormalizeGamePath( pPath ) ) );
    return true;
}

namespace {
bool ReadWholeFile( const std::filesystem::path &path, std::vector<uint8_t> &outBuffer ) {
    std::ifstream stream( path, std::ios::binary | std::ios::ate );
    if ( !stream.is_open() ) {
        return false;
    }
    const std::streamsize size = stream.tellg();
    stream.seekg( 0, std::ios::beg );
    outBuffer.resize( static_cast<size_t>( size ) );
    return static_cast<bool>( stream.read( reinterpret_cast<char *>( outBuffer.data() ), size ) );
}
} // namespace

bool GSFile::locate( const char *pPath, FileSource &outSource ) {
    outSource = FileSource();
    if ( pPath == nullptr || *pPath == '\0' ) {
        return false;
    }
    const std::string normalized = ToLower( NormalizeGamePath( pPath ) );
    const auto locateIn = [&]( const std::vector<MountedArchive> &mountedArchives ) {
        const uint64_t hash = mountedArchives.empty() ? 0 : BigPathHash( normalized );
        for ( const MountedArchive &mounted : mountedArchives ) {
            if ( const BigEntry *pEntry = mounted.pArchive->findHash( hash ) ) {
                outSource.pMounted = &mounted;
                outSource.pEntry = pEntry;
                outSource.Key = "bigfile:" + normalized;
                outSource.FileName = normalized.substr( normalized.rfind( '/' ) + 1 );
                return true;
            }
        }
        return false;
    };
    auto resolved = resolveLoose( pPath );
    if ( ( !resolved.has_value() || !resolved->bMod ) && locateIn( modArchives ) ) {
        return true;
    }
    if ( resolved.has_value() ) {
        outSource.Key = ToLower( resolved->Path.string() );
        outSource.FileName = ToLower( resolved->Path.filename().string() );
        outSource.Path = std::move( resolved->Path );
        return true;
    }
    return locateIn( archives );
}

bool GSFile::readSource( const FileSource &source, std::vector<uint8_t> &outBuffer ) {
    if ( source.pMounted == nullptr ) {
        return ReadWholeFile( source.Path, outBuffer );
    }
    if ( !source.pMounted->pArchive->readFile( *source.pEntry, outBuffer ) ) {
        OTDU_LOG_WARN( "Failed to read '%s' from the bigfile '%s'\n", source.FileName.c_str(),
                       source.pMounted->Name.c_str() );
        return false;
    }
    return true;
}

bool GSFile::fileExists( const char *pPath ) {
    FileSource source;
    std::error_code ec;
    return locate( pPath, source ) &&
           ( source.pMounted != nullptr || std::filesystem::is_regular_file( source.Path, ec ) );
}

std::string GSFile::describeSource( const char *pPath ) {
    FileSource source;
    if ( !locate( pPath, source ) ) {
        return std::string();
    }
    if ( source.pMounted == nullptr ) {
        return PathToUtf8( source.Path );
    }
    char hash[17];
    snprintf( hash, sizeof( hash ), "%016llX", static_cast<unsigned long long>( source.pEntry->Hash ) );
    return source.pMounted->Name + ":" + hash;
}

bool GSFile::loadFile( const char *pPath,
                       void **ppOutBuffer,
                       uint32_t *pOutSize ) {
    *ppOutBuffer = nullptr;
    *pOutSize = 0;

    FileSource source;
    if ( !locate( pPath, source ) ) {
        OTDU_LOG_DEBUG( "File not found: '%s'\n", pPath );
        return false;
    }

    std::ifstream stream;
    std::streamsize size = 0;
    if ( source.pMounted != nullptr ) {
        if ( !source.pMounted->pArchive->isInside( *source.pEntry ) ) { // before the allocation
            OTDU_LOG_WARN( "'%s' lies outside the bigfile '%s'\n", pPath, source.pMounted->Name.c_str() );
            return false;
        }
        size = source.pEntry->Size;
    } else {
        stream.open( source.Path, std::ios::binary | std::ios::ate );
        if ( !stream.is_open() ) {
            OTDU_LOG_WARN( "Failed to open '%s'\n", source.Path.string().c_str() );
            return false;
        }
        size = stream.tellg();
        stream.seekg( 0, std::ios::beg );
    }

    void *pBuffer = TestDrive::AllocAligned( static_cast<size_t>( size ) + 16, 16 );
    if ( pBuffer == nullptr ) {
        return false;
    }
    const bool bRead =
        source.pMounted != nullptr
            ? source.pMounted->pArchive->read( *source.pEntry, 0, pBuffer, source.pEntry->Size )
            : static_cast<bool>( stream.read( static_cast<char *>( pBuffer ), size ) );
    if ( !bRead ) {
        TestDrive::FreeAligned( pBuffer );
        return false;
    }
    memset( static_cast<uint8_t *>( pBuffer ) + size, 0, 16 );

    *ppOutBuffer = pBuffer;
    *pOutSize = static_cast<uint32_t>( size );
    return true;
}

void GSFile::prefetchFile( const char *pPath ) {
    if ( fileCacheBudget == 0 ) {
        // A Mac with 8 GB swapped the 768 MB out again (it filled at ~40 MB a minute of driving), and macOS keeps the big
        // files in its own cache anyway. 192 MB holds the banks around the car (113 MB at a start in an Ibiza town).
#if defined( __APPLE__ )
        constexpr int32_t kDefaultBudgetMb = 192;
#else
        constexpr int32_t kDefaultBudgetMb = 768;
#endif
        static const int32_t budgetMb = CmdLine::GetArgInt( "-filecachemb", kDefaultBudgetMb );
        if ( budgetMb <= 0 ) {
            return;
        }
        fileCacheBudget = static_cast<uint64_t>( budgetMb ) << 20;
    }
    // The path is resolved by the worker (resolvePath is locked): the first
    // lookup of a path walks the folders case-insensitively, ~0.3 ms each,
    // which on the main thread was 6.5 ms per ring of 25 banks.
    const std::string request = ToLower( pPath );
    std::lock_guard<std::mutex> lock( fileCacheMutex );
    if ( std::find( prefetchQueue.begin(), prefetchQueue.end(), request ) != prefetchQueue.end() ) {
        return;
    }
    prefetchQueue.push_back( request );
    if ( !prefetchThread.joinable() ) {
        bStopPrefetch = false;
        prefetchThread = std::thread( [this]() { prefetchLoop(); } );
    }
    fileCacheSignal.notify_one();
}

void GSFile::prefetchLoop() {
    for ( ;; ) {
        std::string request;
        {
            std::unique_lock<std::mutex> lock( fileCacheMutex );
            fileCacheSignal.wait( lock, [this]() { return bStopPrefetch || !prefetchQueue.empty(); } );
            if ( bStopPrefetch ) {
                return;
            }
            request = std::move( prefetchQueue.front() );
            prefetchQueue.pop_front();
        }
        FileSource source;
        if ( !locate( request.c_str(), source ) ) {
            continue;
        }
        const std::string &key = source.Key;
        {
            std::lock_guard<std::mutex> lock( fileCacheMutex );
            auto it = fileCache.find( key );
            if ( it != fileCache.end() ) {
                it->second.LastUse = ++fileCacheClock; // wanted again: keep it from eviction
                continue;
            }
            fileCache[key].LastUse = ++fileCacheClock;
            inFlightKey = key;
        }
        std::vector<uint8_t> data;
        const bool bRead = readSource( source, data );
        std::lock_guard<std::mutex> lock( fileCacheMutex );
        inFlightKey.clear();
        auto it = fileCache.find( key );
        if ( it != fileCache.end() ) {
            if ( bRead ) {
                fileCacheBytes += data.size();
                it->second.Data = std::move( data );
                it->second.bReady = true;
                evictFileCache();
            } else {
                fileCache.erase( it );
            }
        }
        fileCacheSignal.notify_all(); // a loadFile may be waiting for this one
    }
}

void GSFile::evictFileCache() {
    while ( fileCacheBytes > fileCacheBudget ) {
        auto oldest = fileCache.end();
        for ( auto it = fileCache.begin(); it != fileCache.end(); ++it ) {
            if ( it->second.bReady && ( oldest == fileCache.end() || it->second.LastUse < oldest->second.LastUse ) ) {
                oldest = it;
            }
        }
        if ( oldest == fileCache.end() ) {
            return;
        }
        fileCacheBytes -= oldest->second.Data.size();
        fileCache.erase( oldest );
    }
}

void GSFile::stopPrefetch() {
    {
        std::lock_guard<std::mutex> lock( fileCacheMutex );
        bStopPrefetch = true;
        prefetchQueue.clear();
    }
    fileCacheSignal.notify_all();
    if ( prefetchThread.joinable() ) {
        prefetchThread.join();
    }
    fileCache.clear();
    fileCacheBytes = 0;
}

GSFile::FileCacheStats GSFile::getFileCacheStats() {
    std::lock_guard<std::mutex> lock( fileCacheMutex );
    FileCacheStats stats = fileCacheStats;
    stats.Bytes = fileCacheBytes;
    stats.Entries = static_cast<uint32_t>( fileCache.size() );
    return stats;
}

bool GSFile::loadFile( const char *pPath, std::vector<uint8_t> &outBuffer ) {
    outBuffer.clear();
    FileSource source;
    if ( !locate( pPath, source ) ) {
        OTDU_LOG_DEBUG( "File not found: '%s'\n", pPath );
        return false;
    }
    if ( fileCacheBudget != 0 ) {
        // A prefetched file is copied out; the entry stays for the next reader
        // (the collision loads the same sector bank right after the world).
        const std::string &key = source.Key;
        std::unique_lock<std::mutex> lock( fileCacheMutex );
        auto it = fileCache.find( key );
        if ( it != fileCache.end() && !it->second.bReady ) {
            // Only the file the worker is reading right now has an entry that
            // is not ready: its read is the quickest way to the bytes.
            fileCacheSignal.wait( lock, [&]() { return inFlightKey != key; } );
            it = fileCache.find( key );
        }
        if ( it != fileCache.end() && it->second.bReady ) {
            it->second.LastUse = ++fileCacheClock;
            outBuffer = it->second.Data;
            fileCacheStats.Hits++;
            return true;
        }
        fileCacheStats.Misses++;
        lock.unlock();
        if ( !readSource( source, outBuffer ) ) {
            outBuffer.clear();
            return false;
        }
        // A sector bank is kept for its next reader (the world reads it, then
        // the collision). Only those: copying every start-up file into the
        // cache cost ~30 ms on frame 1 for files nobody reads twice.
        constexpr size_t kMaxCachedFile = 32u << 20;
        const std::string &fileName = source.FileName;
        const bool bSectorBank = fileName.rfind( "sector-", 0 ) == 0 && fileName.size() > 4 &&
                                 fileName.compare( fileName.size() - 4, 4, ".bnk" ) == 0;
        if ( bSectorBank && outBuffer.size() <= kMaxCachedFile ) {
            lock.lock();
            if ( fileCache.count( key ) == 0 ) {
                CachedFile &entry = fileCache[key];
                entry.Data = outBuffer;
                entry.bReady = true;
                entry.LastUse = ++fileCacheClock;
                fileCacheBytes += entry.Data.size();
                evictFileCache();
            }
        }
        return true;
    }
    return readSource( source, outBuffer );
}

std::vector<std::filesystem::path> GSFile::listFolder( const char *pPath,
                                                       const char *pExtension ) {
    std::vector<std::filesystem::path> files;
    const std::string normalized = NormalizeGamePath( pPath );
    const std::string lowerExtension = pExtension != nullptr ? ToLower( pExtension ) : "";
    std::error_code ec;
    std::unordered_set<std::string> seen;

    // Overlay entries with the same name replace (not duplicate) the game ones,
    // so the overlay is listed first and the game folder adds the rest.
    for ( const std::filesystem::path &layer : modLayers ) {
        auto moddedFolder = resolveCaseInsensitive( layer, normalized );
        if ( !moddedFolder.has_value() ) {
            continue;
        }
        for ( const auto &entry : std::filesystem::directory_iterator( *moddedFolder, ec ) ) {
            // "._name": the Finder's own data beside a file on a foreign disk.
            const std::string name = ToLower( PathToUtf8( entry.path().filename() ) );
            if ( !entry.is_regular_file( ec ) || name[0] == '.' ) {
                continue;
            }
            if ( !lowerExtension.empty() &&
                 ToLower( PathToUtf8( entry.path().extension() ) ) != lowerExtension ) {
                continue;
            }
            // A higher layer's file of the same name wins.
            if ( !seen.insert( name ).second ) {
                continue;
            }
            files.push_back( entry.path() );
        }
    }

    // The game folder is resolved against the game root, **not** through
    // resolvePath: when the folder itself is modded, resolvePath returns the
    // overlay copy, and the game's own entries were then never listed at all -
    // one file in `<mods>/Euro/Bnk/<folder>` hid every other file of that game
    // folder (the asset index walk found 1 bank instead of 9,454).
    auto gameFolder = resolveCaseInsensitive( gameRoot, normalized );
    if ( gameFolder.has_value() ) {
        for ( const auto &entry : std::filesystem::directory_iterator( *gameFolder, ec ) ) {
            if ( !entry.is_regular_file() ) {
                continue;
            }
            if ( !lowerExtension.empty() &&
                 ToLower( entry.path().extension().string() ) != lowerExtension ) {
                continue;
            }
            if ( !seen.insert( ToLower( entry.path().filename().string() ) ).second ) {
                continue;
            }
            files.push_back( entry.path() );
        }
    }

    std::sort( files.begin(), files.end() );
    return files;
}
