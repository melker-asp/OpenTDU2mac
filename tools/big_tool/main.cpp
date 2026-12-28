// otdu2_big_tool: lists / extracts / verifies the retail TDU2 PC bigfiles.
//   otdu2_big_tool list    <archive.big|.map> [-names <file>]
//   otdu2_big_tool extract <archive.big|.map> <output folder>
//                          (-all | -only <path|hash> ...) [-names <file>]
//   otdu2_big_tool verify  <archive.big|.map> [-names <file>]
//
// The archives only store hashes. -names gives a text file with one game path
// per line (optionally HEXHASH "path"); an entry without a known name is written
// to __unknown/<hash>.bin. The archives are only ever read. extract never
// overwrites a file and never writes outside the output folder.
// Exit code: 0 = ok, 1 = a problem was found, 2 = wrong usage.
#include "shared.h"

#include "filesystem/big_archive.h"

#include <algorithm>
#include <fstream>

namespace fs = std::filesystem;
using NameMap = std::unordered_map<uint64_t, std::string>;

static int Usage() {
    printf( "otdu2_big_tool list    <archive.big|.map> [-names <file>]\n"
            "otdu2_big_tool extract <archive.big|.map> <output folder> "
            "(-all | -only <path|hash> ...) [-names <file>]\n"
            "otdu2_big_tool verify  <archive.big|.map> [-names <file>]\n" );
    return 2;
}

static std::string HashToString( uint64_t hash ) {
    char text[17];
    snprintf( text, sizeof( text ), "%016llX", static_cast<unsigned long long>( hash ) );
    return text;
}

static bool ParseHash( const std::string &text, uint64_t &outHash ) {
    if ( text.size() != 16 ||
         text.find_first_not_of( "0123456789abcdefABCDEF" ) != std::string::npos ) {
        return false;
    }
    outHash = strtoull( text.c_str(), nullptr, 16 );
    return true;
}

static bool LoadNames( const char *pPath, NameMap &outNames ) {
    std::ifstream stream( pPath );
    if ( !stream ) {
        fprintf( stderr, "error: cannot open the name list '%s'\n", pPath );
        return false;
    }
    std::string line;
    uint32_t numMismatches = 0;
    while ( std::getline( stream, line ) ) {
        while ( !line.empty() && ( line.back() == '\r' || line.back() == ' ' ) ) {
            line.pop_back();
        }
        if ( line.empty() || line[0] == '#' ) {
            continue;
        }
        uint64_t stated = 0;
        bool bStated = false;
        const size_t quote = line.find( '"' );
        if ( quote != std::string::npos ) {
            bStated = ParseHash( line.substr( 0, line.find_first_of( " \t\"" ) ), stated );
            line = line.substr( quote + 1, line.rfind( '"' ) - quote - 1 );
        }
        const uint64_t hash = BigPathHash( line );
        if ( bStated && stated != hash ) {
            numMismatches++;
            continue;
        }
        outNames.emplace( hash, BigNormalizePath( line ) );
    }
    if ( numMismatches > 0 ) {
        fprintf( stderr, "warning: %u names ignored, their hash does not match\n",
                 numMismatches );
    }
    return true;
}

// Only plain relative paths: no "..", drive letters, control characters, empty
// components or names Windows would rewrite. Names are untrusted input.
static bool IsSafeName( const std::string &name ) {
    if ( name.empty() || name.find_first_of( ":*?\"<>|" ) != std::string::npos ) {
        return false;
    }
    for ( char c : name ) {
        if ( static_cast<unsigned char>( c ) < 0x20 ) {
            return false;
        }
    }
    size_t start = 0;
    while ( true ) {
        const size_t end = name.find_first_of( "/\\", start );
        const std::string part = name.substr( start, end - start );
        // The last test also covers "." and "..".
        if ( part.empty() || part.back() == '.' || part.back() == ' ' ) {
            return false;
        }
        if ( end == std::string::npos ) {
            return true;
        }
        start = end + 1;
    }
}

// Creates the parent folders of root/name one level at a time. Refuses a link
// on the way: it could lead outside of the output folder.
static bool PrepareTarget( const fs::path &root, const fs::path &name, fs::path &outTarget,
                           std::string &outError ) {
    std::error_code ec;
    fs::path current = root;
    for ( const fs::path &part : name.parent_path() ) {
        current /= part;
        fs::file_status status = fs::symlink_status( current, ec );
        if ( status.type() == fs::file_type::not_found ) {
            if ( !fs::create_directory( current, ec ) ) {
                outError = "cannot create the folder '" + current.string() + "'";
                return false;
            }
            status = fs::symlink_status( current, ec );
        }
        if ( status.type() != fs::file_type::directory ) {
            outError = "'" + current.string() + "' is not a plain folder";
            return false;
        }
    }
    outTarget = current / name.filename();
    if ( fs::symlink_status( outTarget, ec ).type() != fs::file_type::not_found ) {
        outError = "'" + outTarget.string() + "' already exists";
        return false;
    }
    return true;
}

static bool WriteEntry( BigArchive &archive, const BigEntry &entry, const fs::path &target ) {
    std::ofstream out( target, std::ios::binary );
    std::vector<uint8_t> chunk( 1024 * 1024 );
    uint32_t position = 0;
    bool bOk = static_cast<bool>( out );
    while ( bOk && position < entry.Size ) {
        const uint32_t size =
            std::min<uint32_t>( entry.Size - position, static_cast<uint32_t>( chunk.size() ) );
        bOk = archive.read( entry, position, chunk.data(), size ) &&
              out.write( reinterpret_cast<const char *>( chunk.data() ), size );
        position += size;
    }
    out.close();
    if ( !bOk || !out ) {
        std::error_code ec;
        fs::remove( target, ec ); // our own half written file
        return false;
    }
    return true;
}

static int List( const BigArchive &archive, const NameMap &names ) {
    uint32_t numNamed = 0;
    for ( const BigEntry &entry : archive.getEntries() ) {
        auto it = names.find( entry.Hash );
        numNamed += it != names.end() ? 1 : 0;
        printf( "%s  %10u  %12llu  %s\n", HashToString( entry.Hash ).c_str(), entry.Size,
                static_cast<unsigned long long>( entry.Offset ),
                it != names.end() ? it->second.c_str() : "?" );
    }
    printf( "%zu files, %u with a known name\n", archive.getEntries().size(), numNamed );
    return 0;
}

static int Extract( BigArchive &archive, const NameMap &names, const char *pOutput, bool bAll,
                    const std::vector<std::string> &only ) {
    uint32_t numFailed = 0;
    std::vector<const BigEntry *> selection;
    NameMap known = names;
    if ( bAll ) {
        for ( const BigEntry &entry : archive.getEntries() ) {
            selection.push_back( &entry );
        }
    }
    for ( const std::string &item : only ) {
        uint64_t hash = 0;
        if ( !ParseHash( item, hash ) ) {
            hash = BigPathHash( item );
            known.emplace( hash, BigNormalizePath( item ) );
        }
        const BigEntry *pEntry = archive.findHash( hash );
        if ( pEntry == nullptr ) {
            fprintf( stderr, "error: '%s' is not in the archive\n", item.c_str() );
            numFailed++;
        } else if ( std::find( selection.begin(), selection.end(), pEntry ) ==
                    selection.end() ) {
            selection.push_back( pEntry );
        }
    }

    std::error_code ec;
    fs::create_directories( pOutput, ec );
    const fs::path root = fs::canonical( pOutput, ec );
    if ( ec || !fs::is_directory( root, ec ) ) {
        fprintf( stderr, "error: cannot create the output folder '%s'\n", pOutput );
        return 1;
    }
    uint64_t needed = 0;
    for ( const BigEntry *pEntry : selection ) {
        needed += archive.isInside( *pEntry ) ? pEntry->Size : 0;
    }
    const fs::space_info space = fs::space( root, ec );
    if ( !ec && space.available < needed ) {
        fprintf( stderr, "error: %llu MB needed, %llu MB free\n",
                 static_cast<unsigned long long>( needed >> 20 ),
                 static_cast<unsigned long long>( space.available >> 20 ) );
        return 1;
    }

    uint32_t numWritten = 0;
    for ( const BigEntry *pEntry : selection ) {
        const std::string hash = HashToString( pEntry->Hash );
        std::string name = "__unknown/" + hash + ".bin";
        auto it = known.find( pEntry->Hash );
        if ( it != known.end() ) {
            name = it->second;
        }
        std::string error;
        fs::path target;
        if ( !archive.isInside( *pEntry ) ) {
            error = "the entry lies outside of the archive";
        } else if ( !IsSafeName( name ) ) {
            error = "unsafe name '" + name + "'";
        } else if ( PrepareTarget( root, fs::path( name ), target, error ) &&
                    !WriteEntry( archive, *pEntry, target ) ) {
            error = "cannot write '" + target.string() + "'";
        }
        if ( !error.empty() ) {
            fprintf( stderr, "error: %s: %s\n", hash.c_str(), error.c_str() );
            numFailed++;
            continue;
        }
        printf( "%s  %10u  %s\n", hash.c_str(), pEntry->Size, name.c_str() );
        numWritten++;
    }
    printf( "%u extracted, %u failed\n", numWritten, numFailed );
    return numFailed == 0 ? 0 : 1;
}

static int Verify( BigArchive &archive, const NameMap &names ) {
    const std::vector<BigEntry> &entries = archive.getEntries();
    uint32_t numErrors = 0;
    auto report = [&]( const BigEntry &entry, const char *pText ) {
        numErrors++;
        if ( numErrors <= 50 ) {
            printf( "ERROR %s  size %u  offset %llu: %s\n", HashToString( entry.Hash ).c_str(),
                    entry.Size, static_cast<unsigned long long>( entry.Offset ), pText );
        }
    };

    uint32_t numUnaligned = 0, numBanks = 0, numXmb = 0, numNamed = 0;
    uint64_t totalSize = 0;
    std::vector<const BigEntry *> sorted;
    for ( const BigEntry &entry : entries ) {
        numNamed += names.count( entry.Hash ) != 0 ? 1 : 0;
        if ( archive.findHash( entry.Hash ) != &entry ) {
            report( entry, "duplicate hash" );
        }
        if ( !archive.isInside( entry ) ) {
            report( entry, "outside of the archive" );
            continue;
        }
        totalSize += entry.Size;
        numUnaligned += ( entry.Offset & 3 ) != 0 ? 1 : 0;
        if ( entry.Size > 0 ) {
            sorted.push_back( &entry );
        }

        // The start of the payload shows whether the unmasking is right: a bank
        // carries its magic at +8 and its own size at +0x18 (BankHeader).
        uint8_t head[0x1c] = {};
        const uint32_t headSize = std::min<uint32_t>( entry.Size, sizeof( head ) );
        if ( !archive.read( entry, 0, head, headSize ) ) {
            report( entry, "cannot be read" );
            continue;
        }
        if ( memcmp( head, "XMBF", 4 ) == 0 ) {
            numXmb++;
        } else if ( memcmp( head + 8, "KNAB", 4 ) == 0 ) {
            numBanks++;
            const uint32_t bankSize = head[0x18] | ( head[0x19] << 8 ) | ( head[0x1a] << 16 ) |
                                      ( static_cast<uint32_t>( head[0x1b] ) << 24 );
            if ( headSize < sizeof( head ) || bankSize != entry.Size ) {
                report( entry, "the bank header states another size" );
            }
        }
    }

    // Shared payloads are legal as far as we know, partial overlaps are not.
    std::sort( sorted.begin(), sorted.end(), []( const BigEntry *pA, const BigEntry *pB ) {
        return pA->Offset != pB->Offset ? pA->Offset < pB->Offset : pA->Size < pB->Size;
    } );
    uint64_t covered = 0; // end of the data seen so far
    uint64_t numUnused = 0;
    for ( size_t i = 0; i < sorted.size(); i++ ) {
        const BigEntry &entry = *sorted[i];
        const bool bSame = i > 0 && sorted[i - 1]->Offset == entry.Offset &&
                           sorted[i - 1]->Size == entry.Size;
        if ( entry.Offset > covered ) {
            numUnused += entry.Offset - covered;
        } else if ( entry.Offset < covered && !bSame ) {
            report( entry, "overlaps another entry" );
        }
        covered = std::max( covered, entry.Offset + entry.Size );
    }
    numUnused += archive.getDataSize() - covered;

    printf( "%zu files, %llu bytes in a %llu byte archive, %llu bytes unused\n",
            entries.size(), static_cast<unsigned long long>( totalSize ),
            static_cast<unsigned long long>( archive.getDataSize() ),
            static_cast<unsigned long long>( numUnused ) );
    printf( "%u banks (KNAB), %u XMB, %u names known, %u entries not 4 byte aligned\n",
            numBanks, numXmb, numNamed, numUnaligned );
    if ( numBanks + numXmb == 0 && !entries.empty() ) {
        printf( "WARNING no payload has a known signature: the payload key may be wrong\n" );
    }
    printf( numErrors == 0 ? "OK\n" : "FAILED: %u errors\n", numErrors );
    return numErrors == 0 ? 0 : 1;
}

int main( int argc, char **argv ) {
    if ( argc < 3 ) {
        return Usage();
    }
    const std::string command = argv[1];
    const bool bExtract = command == "extract";
    if ( !bExtract && command != "list" && command != "verify" ) {
        return Usage();
    }
    int first = 3;
    const char *pOutput = nullptr;
    if ( bExtract ) {
        if ( argc < 4 || argv[3][0] == '-' ) {
            return Usage();
        }
        pOutput = argv[3];
        first = 4;
    }
    NameMap names;
    std::vector<std::string> only;
    bool bAll = false;
    for ( int i = first; i < argc; i++ ) {
        const std::string option = argv[i];
        if ( option == "-names" && i + 1 < argc ) {
            if ( !LoadNames( argv[++i], names ) ) {
                return 1;
            }
        } else if ( bExtract && option == "-only" && i + 1 < argc ) {
            only.push_back( argv[++i] );
        } else if ( bExtract && option == "-all" ) {
            bAll = true;
        } else {
            return Usage();
        }
    }
    // The archives hold about 18 GB: unpacking everything has to be asked for.
    if ( bExtract && bAll == !only.empty() ) {
        return Usage();
    }

    BigArchive archive;
    std::string error;
    if ( !archive.open( argv[2], error ) ) {
        fprintf( stderr, "error: %s\n", error.c_str() );
        return 1;
    }
    if ( bExtract ) {
        return Extract( archive, names, pOutput, bAll, only );
    }
    return command == "list" ? List( archive, names ) : Verify( archive, names );
}
