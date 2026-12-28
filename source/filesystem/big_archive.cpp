#include "shared.h"
#include "big_archive.h"

#include "core/xmb.h"

namespace {
constexpr uint64_t kHashPolynomial = 0x0060034000F0D50Bull;
constexpr uint64_t kHashSeed = 0xFAC432B10CD5E44Aull;
constexpr uint8_t kPayloadKey[4] = { 0xD7, 0xA8, 0xE2, 0xD4 };

std::array<uint64_t, 256> BuildHashTable() {
    std::array<uint64_t, 256> table{};
    for ( uint32_t i = 0; i < 256; i++ ) {
        uint64_t value = static_cast<uint64_t>( i ) << 56;
        for ( int bit = 0; bit < 8; bit++ ) {
            value = ( value & 0x8000000000000000ull )
                        ? ( value << 1 ) ^ kHashPolynomial
                        : value << 1;
        }
        table[i] = value;
    }
    return table;
}

bool IsInteger64( const XmbType &type ) {
    return !type.bComposite && ( type.Primitive == eXmbPrimitive::XP_Int64 ||
                                 type.Primitive == eXmbPrimitive::XP_UInt64 );
}

bool IsInteger32( const XmbType &type ) {
    return !type.bComposite && ( type.Primitive == eXmbPrimitive::XP_Int32 ||
                                 type.Primitive == eXmbPrimitive::XP_UInt32 );
}

// Finds an array field of the root object and checks that it fits in the file.
const XmbType *GetArray( const XmbDocument &document, const char *pName,
                         uint32_t &outCount, uint32_t &outOffset ) {
    const XmbType *pRoot = document.getRoot().getType();
    const XmbType::Field *pField =
        pRoot != nullptr && pRoot->bComposite ? pRoot->findField( pName ) : nullptr;
    if ( pField == nullptr || !pField->bArray ||
         pField->TypeIndex >= document.getTypes().size() ||
         uint64_t( pField->Offset ) + 8 > document.getDataSize() ) {
        return nullptr;
    }
    const XmbType &element = document.getType( pField->TypeIndex );
    outCount = document.readU32( pField->Offset );
    outOffset = document.readU32( pField->Offset + 4 );
    const uint64_t end = uint64_t( outOffset ) + uint64_t( outCount ) * element.Size;
    return element.Size != 0 && end <= document.getDataSize() ? &element : nullptr;
}
} // namespace

std::string BigNormalizePath( const std::string &path ) {
    std::string result;
    result.reserve( path.size() );
    for ( char c : path ) {
        if ( c == '\\' ) {
            c = '/';
        } else if ( c >= 'A' && c <= 'Z' ) {
            c = static_cast<char>( c - 'A' + 'a' );
        }
        result.push_back( c );
    }
    size_t start = 0;
    while ( start < result.size() ) {
        if ( result[start] == '/' ) {
            start += 1;
        } else if ( result.compare( start, 2, "./" ) == 0 ) {
            start += 2;
        } else {
            break;
        }
    }
    return result.substr( start );
}

uint64_t BigPathHash( const std::string &path ) {
    static const std::array<uint64_t, 256> table = BuildHashTable();
    uint64_t value = kHashSeed;
    for ( char c : BigNormalizePath( path ) ) {
        value = ( ( value << 8 ) | static_cast<uint8_t>( c ) ) ^ table[value >> 56];
    }
    return ( value << 32 ) | ( value >> 32 );
}

bool BigArchive::open( const std::filesystem::path &path, std::string &outError ) {
    entries.clear();
    hashToIndex.clear();
    dataSize = 0;
    if ( stream.is_open() ) {
        stream.close();
    }
    stream.clear();

    std::string extension = path.extension().string();
    const bool bUpper = extension.size() > 1 && extension[1] >= 'A' && extension[1] <= 'Z';
    for ( char &c : extension ) {
        c = c >= 'A' && c <= 'Z' ? static_cast<char>( c - 'A' + 'a' ) : c;
    }
    if ( extension != ".big" && extension != ".map" ) {
        outError = "expected a .big or .map file";
        return false;
    }
    std::filesystem::path mapPath = path;
    std::filesystem::path dataPath = path;
    if ( extension == ".big" ) {
        mapPath.replace_extension( bUpper ? ".MAP" : ".map" );
    } else {
        dataPath.replace_extension( bUpper ? ".BIG" : ".big" );
    }

    std::error_code ec;
    const uint64_t mapSize = std::filesystem::file_size( mapPath, ec );
    if ( ec ) {
        outError = "cannot open the index '" + mapPath.string() + "'";
        return false;
    }
    dataSize = std::filesystem::file_size( dataPath, ec );
    if ( ec ) {
        dataSize = 0;
        outError = "cannot open the archive '" + dataPath.string() + "'";
        return false;
    }
    if ( mapSize > 256u * 1024u * 1024u ) { // the retail ones are well under 1 MB
        outError = "the .map is far too large to be an index";
        return false;
    }

    std::vector<uint8_t> buffer( static_cast<size_t>( mapSize ) );
    std::ifstream mapStream( mapPath, std::ios::binary );
    if ( !buffer.empty() ) {
        mapStream.read( reinterpret_cast<char *>( buffer.data() ),
                        static_cast<std::streamsize>( buffer.size() ) );
    }
    if ( !mapStream ) {
        outError = "cannot read the index '" + mapPath.string() + "'";
        return false;
    }
    if ( !parseMap( buffer, outError ) ) {
        entries.clear();
        hashToIndex.clear();
        return false;
    }

    stream.open( dataPath, std::ios::binary );
    if ( !stream ) {
        entries.clear();
        hashToIndex.clear();
        outError = "cannot open the archive '" + dataPath.string() + "'";
        return false;
    }
    return true;
}

bool BigArchive::parseMap( const std::vector<uint8_t> &buffer, std::string &outError ) {
    if ( buffer.size() < 0x1c ) {
        outError = "the .map is truncated (no complete header)";
        return false;
    }
    if ( memcmp( buffer.data(), "XMBF", 4 ) != 0 ) {
        outError = "the .map has a wrong magic (expected XMBF)";
        return false;
    }
    if ( buffer[4] != 1 || buffer[5] != 1 ) {
        outError = "the .map has an unsupported version";
        return false;
    }
    // The XMB reader takes the byte order from the header and the field layout
    // from the type table of the file itself.
    XmbDocument document;
    if ( !document.load( buffer ) ) {
        outError = "the .map is damaged or truncated (bad XMB tables)";
        return false;
    }

    uint32_t numHashes = 0, hashesOffset = 0, numFiles = 0, filesOffset = 0;
    const XmbType *pHash = GetArray( document, "Hashcodes", numHashes, hashesOffset );
    const XmbType *pFile = GetArray( document, "Files", numFiles, filesOffset );
    if ( pHash == nullptr || pFile == nullptr ) {
        outError = "the .map is damaged or truncated (the entry tables do not fit)";
        return false;
    }
    if ( numHashes != numFiles ) {
        outError = "the .map is damaged (" + std::to_string( numHashes ) + " hashes, " +
                   std::to_string( numFiles ) + " files)";
        return false;
    }
    if ( pFile->findField( "CompressedSize" ) != nullptr ) {
        outError = "this is an Xbox 360 archive (compressed payloads), only the PC "
                   "format is supported";
        return false;
    }

    // PC record: one 32-bit size and one 64-bit offset. The order comes from the
    // type table; anything else is refused instead of guessed.
    const XmbType::Field *pSize = nullptr;
    const XmbType::Field *pOffset = nullptr;
    for ( const XmbType::Field &field : pFile->Fields ) {
        if ( field.bArray || field.TypeIndex >= document.getTypes().size() ) {
            continue;
        }
        const XmbType &type = document.getType( field.TypeIndex );
        if ( IsInteger32( type ) ) {
            pSize = &field;
        } else if ( IsInteger64( type ) ) {
            pOffset = &field;
        }
    }
    if ( !IsInteger64( *pHash ) || pSize == nullptr || pOffset == nullptr ||
         pFile->Fields.size() != 2 || pFile->Size != 12 ) {
        outError = "the .map has an unknown record layout (" +
                   std::to_string( pFile->Size ) + " bytes:";
        for ( const XmbType::Field &field : pFile->Fields ) {
            outError += ' ';
            for ( char c : field.Name.substr( 0, 32 ) ) { // may be damaged data
                outError += c > 0x20 && c < 0x7f ? c : '?';
            }
        }
        outError += ")";
        return false;
    }

    entries.resize( numFiles );
    hashToIndex.reserve( numFiles );
    for ( uint32_t i = 0; i < numFiles; i++ ) {
        BigEntry &entry = entries[i];
        entry.Hash = document.readU64( hashesOffset + i * 8 );
        entry.Size = document.readU32( filesOffset + i * 12 + pSize->Offset );
        entry.Offset = document.readU64( filesOffset + i * 12 + pOffset->Offset );
        hashToIndex.emplace( entry.Hash, i );
    }
    return true;
}

const BigEntry *BigArchive::findHash( uint64_t hash ) const {
    auto it = hashToIndex.find( hash );
    return it != hashToIndex.end() ? &entries[it->second] : nullptr;
}

bool BigArchive::read( const BigEntry &entry, uint32_t position, void *pOutBuffer,
                       uint32_t size ) {
    if ( !isInside( entry ) || position > entry.Size || size > entry.Size - position ) {
        return false;
    }
    if ( size == 0 ) {
        return true;
    }
    uint8_t *pBytes = static_cast<uint8_t *>( pOutBuffer );
    {
        std::lock_guard<std::mutex> lock( streamMutex );
        stream.clear();
        stream.seekg( static_cast<std::streamoff>( entry.Offset + position ) );
        stream.read( reinterpret_cast<char *>( pBytes ), size );
        if ( !stream ) {
            return false;
        }
    }
    // [INF] the key restarts at every entry (the known extractor unmasks one
    // payload at a time). It only matters for entries not aligned to 4 bytes.
    for ( uint32_t i = 0; i < size; i++ ) {
        pBytes[i] ^= kPayloadKey[( position + i ) & 3];
    }
    return true;
}

bool BigArchive::readFile( const BigEntry &entry, std::vector<uint8_t> &outBuffer ) {
    outBuffer.clear();
    if ( !isInside( entry ) ) { // before the allocation
        return false;
    }
    outBuffer.resize( entry.Size );
    return read( entry, 0, outBuffer.data(), entry.Size );
}
