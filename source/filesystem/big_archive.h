#pragma once

// Reader for the retail "bigfiles": one .big (the payloads) plus one .map (the
// index) with the same stem, e.g. bigfile_EU_1.big / bigfile_EU_1.map.
// Read-only, and independent of GSFile, so the tools and the engine can share
// it. The format and what is (not) verified about it: docs/re/bigfile_spec.md.
//
//   .map  an XMB document: Directory { Version; Hashcodes[]; Files[] }.
//         Hashcodes[i] is the path hash (BigPathHash) of Files[i].
//   .big  the payloads, no header; every byte is XORed with a 4 byte key.
struct BigEntry {
    uint64_t Hash = 0;
    uint64_t Offset = 0;
    uint32_t Size = 0;
};

// Lowercase, '/' separators, no leading "/" or "./".
std::string BigNormalizePath( const std::string &path );

// 64-bit hash of a game path ("Euro/Bnk/x.bnk"); normalizes the path first.
uint64_t BigPathHash( const std::string &path );

class BigArchive {
public:
    // 'path' is either file of the pair. Fails (with a reason in outError) on a
    // bad or truncated index or a missing file. Entries that point outside the
    // .big do not fail the load, so a tool can report them; read() refuses them.
    bool open( const std::filesystem::path &path, std::string &outError );

    inline const std::vector<BigEntry> &getEntries() const { return entries; }
    inline uint64_t getDataSize() const { return dataSize; }

    const BigEntry *findHash( uint64_t hash ) const;
    const BigEntry *findPath( const std::string &path ) const {
        return findHash( BigPathHash( path ) );
    }

    inline bool isInside( const BigEntry &entry ) const {
        return entry.Offset <= dataSize && entry.Size <= dataSize - entry.Offset;
    }

    // Reads (and unmasks) 'size' bytes at 'position' of the entry. Safe to call
    // from several threads.
    bool read( const BigEntry &entry, uint32_t position, void *pOutBuffer,
               uint32_t size );
    bool readFile( const BigEntry &entry, std::vector<uint8_t> &outBuffer );

private:
    std::vector<BigEntry> entries;                      // .map order
    std::unordered_map<uint64_t, uint32_t> hashToIndex; // first one wins
    std::ifstream stream;
    std::mutex streamMutex;
    uint64_t dataSize = 0;

private:
    bool parseMap( const std::vector<uint8_t> &buffer, std::string &outError );
};
