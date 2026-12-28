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

bool IsInteger( const XmbType &type, uint32_t size ) {
    return !type.bComposite && type.Primitive >= eXmbPrimitive::XP_Int8 &&
           type.Primitive <= eXmbPrimitive::XP_UInt64 && type.Size == size;
}

// Offset of a 32-bit integer field in its record.
bool GetField( const XmbDocument &document, const XmbType &record, const char *pName,
               uint32_t &outOffset ) {
    const XmbType::Field *pField = record.findField( pName );
    if ( pField == nullptr || pField->bArray ||
         pField->TypeIndex >= document.getTypes().size() ||
         !IsInteger( document.getType( pField->TypeIndex ), 4 ) ||
         pField->Offset + 4 > record.Size ) {
        return false;
    }
    outOffset = pField->Offset;
    return true;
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
    hashIndex.clear();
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
        outError = "cannot open the index '" + mapPath.u8string() + "'";
        return false;
    }
    dataSize = std::filesystem::file_size( dataPath, ec );
    if ( ec ) {
        dataSize = 0;
        outError = "cannot open the archive '" + dataPath.u8string() + "'";
        return false;
    }
    if ( mapSize > 16u * 1024u * 1024u ) { // the retail ones are well under 1 MB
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
        outError = "cannot read the index '" + mapPath.u8string() + "'";
        return false;
    }
    if ( !parseMap( buffer, outError ) ) {
        entries.clear();
        hashIndex.clear();
        return false;
    }

    stream.open( dataPath, std::ios::binary );
    if ( !stream ) {
        entries.clear();
        hashIndex.clear();
        outError = "cannot open the archive '" + dataPath.u8string() + "'";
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
    // The XMB reader copies a name for every type record, so a small crafted file
    // could make it use gigabytes. The retail schema takes about 200 bytes each.
    auto readHeader = [&]( size_t offset ) -> uint32_t {
        const uint8_t *p = buffer.data() + offset;
        const bool bBigEndian = buffer[8] == 0 && buffer[9] == 0;
        return bBigEndian ? ( uint32_t( p[0] ) << 24 | p[1] << 16 | p[2] << 8 | p[3] )
                          : ( uint32_t( p[3] ) << 24 | p[2] << 16 | p[1] << 8 | p[0] );
    };
    const uint32_t stringsOffset = readHeader( 0x08 );
    const uint32_t typesOffset = readHeader( 0x0c );
    const uint32_t dataOffset = readHeader( 0x10 );
    if ( stringsOffset > typesOffset || typesOffset > dataOffset ||
         dataOffset - stringsOffset > 8192 ) {
        outError = "the .map is damaged (bad XMB header)";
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

    // The record is found by its field names; an unknown one is refused instead
    // of guessed.
    uint32_t sizeField = 0, compressedField = 0, offsetField = 0;
    if ( !IsInteger( *pHash, 8 ) || !pFile->bComposite ||
         !GetField( document, *pFile, "UncompressedSize", sizeField ) ||
         !GetField( document, *pFile, "CompressedSize", compressedField ) ||
         !GetField( document, *pFile, "BigfileOffset", offsetField ) ) {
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
    hashIndex.reserve( numFiles );
    for ( uint32_t i = 0; i < numFiles; i++ ) {
        BigEntry &entry = entries[i];
        entry.Hash = document.readU64( hashesOffset + i * 8 );
        // The schema says SINT32, but the retail offsets go past 2 GB: unsigned.
        const uint32_t record = filesOffset + i * pFile->Size;
        entry.Size = document.readU32( record + sizeField );
        entry.Offset = document.readU32( record + offsetField );
        if ( document.readU32( record + compressedField ) != 0 ) {
            outError = "the archive has compressed payloads (Xbox 360), only the PC "
                       "format is supported";
            return false;
        }
        hashIndex.emplace_back( entry.Hash, i );
    }
    std::sort( hashIndex.begin(), hashIndex.end() ); // first of a duplicate wins
    return true;
}

const BigEntry *BigArchive::findHash( uint64_t hash ) const {
    auto it = std::lower_bound( hashIndex.begin(), hashIndex.end(),
                                std::make_pair( hash, uint32_t( 0 ) ) );
    return it != hashIndex.end() && it->first == hash ? &entries[it->second] : nullptr;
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
    // The key restarts at every entry: most entries are not aligned to 4 bytes.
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
