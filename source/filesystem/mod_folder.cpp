#include "shared.h"
#include "mod_folder.h"

#include "bank.h"
#include "core/path_utf8.h"

namespace {
constexpr int32_t kMaxDepth = 3;

std::string LowerName( const std::filesystem::path &path ) { return ToLower( PathToUtf8( path.filename() ) ); }

void AddNestedRoots( const std::filesystem::path &folder, int32_t depth, std::vector<std::filesystem::path> &outRoots ) {
    std::vector<std::filesystem::path> children;
    std::error_code ec;
    for ( const auto &entry : std::filesystem::directory_iterator( folder, ec ) ) {
        const std::string name = LowerName( entry.path() );
        // "__MACOSX" holds the Finder's own data in a zip made on a Mac.
        if ( entry.is_directory( ec ) && name != "euro" && name != "__macosx" && name[0] != '.' &&
             !( depth == 1 && name == "packages" ) ) {
            children.push_back( entry.path() );
        }
    }
    std::sort( children.begin(), children.end(),
               []( const auto &a, const auto &b ) { return LowerName( a ) < LowerName( b ); } );
    for ( const std::filesystem::path &child : children ) {
        bool bRoot = false;
        for ( const auto &entry : std::filesystem::directory_iterator( child, ec ) ) {
            const std::string name = LowerName( entry.path() );
            bRoot = bRoot || ( name == "euro" && entry.is_directory( ec ) ) ||
                    ( name[0] != '.' && ToLower( PathToUtf8( entry.path().extension() ) ) == ".map" );
        }
        if ( bRoot ) {
            outRoots.push_back( child );
        } else if ( depth < kMaxDepth ) {
            AddNestedRoots( child, depth + 1, outRoots );
        }
    }
}
} // namespace

std::vector<std::filesystem::path> FindModRoots( const std::filesystem::path &folder ) {
    std::vector<std::filesystem::path> roots = { folder };
    AddNestedRoots( folder, 1, roots );
    return roots;
}

std::string FindModFileProblem( const std::filesystem::path &path ) {
    if ( ToLower( PathToUtf8( path.extension() ) ) != ".bnk" ) {
        return std::string();
    }
    std::ifstream stream( path, std::ios::binary | std::ios::ate );
    if ( !stream.is_open() ) {
        return "it cannot be opened";
    }
    const uint64_t size = static_cast<uint64_t>( stream.tellg() );
    if ( size == 0 ) {
        return "it is empty";
    }
    uint8_t start[8 + sizeof( BankHeader )] = {};
    BankHeader header;
    stream.seekg( 0, std::ios::beg );
    if ( size < sizeof( start ) || !stream.read( reinterpret_cast<char *>( start ), sizeof( start ) ) ) {
        return "it is too short to be a bank";
    }
    memcpy( &header, start + 8, sizeof( header ) );
    if ( memcmp( header.Magic, "BANK", 4 ) == 0 ) {
        return "it is a bank of the console version";
    }
    if ( memcmp( header.Magic, "KNAB", 4 ) != 0 || header.Version != 0 ) {
        return "it is not a TDU2 PC bank";
    }
    // The table: where each file of the bank lies.
    uint32_t tableSize = 0;
    const uint64_t numRecords = static_cast<uint64_t>( Max<int32_t>( header.NumEntries, 0 ) ) + 1;
    const bool bTable = header.NumEntries >= 0 && header.SectionOffsetTable >= 0 &&
                        static_cast<uint64_t>( header.SectionOffsetTable ) + 8 <= size &&
                        stream.seekg( header.SectionOffsetTable, std::ios::beg ) &&
                        stream.read( reinterpret_cast<char *>( &tableSize ), sizeof( tableSize ) ) &&
                        tableSize <= size - header.SectionOffsetTable - 8;
    if ( !bTable ) {
        return "it is cut off or damaged";
    }
    const uint64_t stride = Bank::getTableStride( tableSize, static_cast<uint32_t>( numRecords - 1 ) );
    if ( stride * ( numRecords - 1 ) > tableSize ) {
        return "its list of files is damaged";
    }
    std::vector<uint8_t> table( tableSize );
    stream.seekg( header.SectionOffsetTable + 8, std::ios::beg );
    if ( !stream.read( reinterpret_cast<char *>( table.data() ), tableSize ) ) {
        return "it is cut off or damaged";
    }
    for ( uint64_t i = 0; i + 1 < numRecords; i++ ) {
        BankSection section = {};
        memcpy( &section, table.data() + i * stride, stride );
        if ( section.Offset < 0 || section.Size < 0 ) {
            return "its list of files is damaged";
        }
        if ( static_cast<uint64_t>( section.Offset ) + static_cast<uint64_t>( section.Size ) > size ) {
            return "it is cut off (the download or the copy was not finished?)";
        }
    }
    return std::string();
}

std::string FindStrayFileProblem( const std::filesystem::path &path ) {
    const std::string name = LowerName( path );
    const std::string extension = ToLower( PathToUtf8( path.extension() ) );
    if ( name[0] == '.' ) {
        return std::string();
    }
    if ( name.find( '\\' ) != std::string::npos ) {
        return "its folders ended up in the file name; unpack the zip again by double-clicking it in the Finder";
    }
    if ( extension == ".zip" || extension == ".rar" || extension == ".7z" ) {
        return "it is packed; unpack it first";
    }
    if ( extension == ".exe" || extension == ".dll" || extension == ".asi" || extension == ".ct" ) {
        return "it changes the Windows program, which this version of the game does not run";
    }
    if ( extension == ".bnk" || extension == ".2db" || extension == ".cpr" ) {
        return "it must lie in the same folders as in the game (Euro/Bnk/...)";
    }
    return std::string();
}
