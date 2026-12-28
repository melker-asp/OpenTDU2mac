#pragma once

#include "core/math.h"

#include <functional>
#include <future>
#include <set>
#include <string>

struct HavokCollision;
class Bank;

// Driving collision of the streamed island (docs: /tmp/claude-0/spec_freeride.md 2.6).
//
// Every sector bank (islands/<island>/level/area-a/area-a-b/sector-a-b-c-d.bnk)
// holds two Havok 5.5 packfiles [DATA]:
//   - Sector-a-b-c-d-R.shk: the road surfaces (hkpStorageExtendedMeshShape
//     behind a MOPP, friction 0.7);
//   - Sector-a-b-c-d.shk: the static world (buildings, walls: triangle
//     meshes, boxes, capsules for the poles / trunks).
// Their rigid body transforms are area-local (sector-5-0-6-7: T = (4992, 0,
// 5376) = (6 x 768 + 384, 0, 7 x 768)), so world = file frame + the area
// origin (8 x 768 x areaX, 0, 8 x 768 x areaY) [DATA, checked on the roads
// around the EPH_L3DI house].
// The terrain heightfield (257 x 257, 3 m) is queried through a callback
// (EdenWorld::getHeight) where no Havok surface is hit.
class VehicleWorldCollision {
public:
    // Ground under a point: heightfield height at (x, z). fromY = the query
    // origin (wheel ray / chassis centre): where the heightfield cell is
    // carved away (inside a tunnel / bridge volume, EdenWorld::getHeight) the
    // callback returns the tunnel / bridge structure below it instead.
    using HeightFunction = std::function<bool( float x, float z, float fromY, float &outHeight )>;

    struct Hit {
        float Distance = 0.0f;
        Vector3f Position;
        Vector3f Normal;
        float Friction = 1.0f; // hkpRigidBody material friction (0.7 roads) / terrain [INF 0.7]
        uint32_t Material = 0; // the mesh material value of the triangle hit (0: none / terrain)
        enum class eSurface : uint8_t { Road = 0, Static = 1, Terrain = 2, Dirt = 3 } Surface = eSurface::Road;
    };

    struct Contact {
        Vector3f Normal;  // pushes the sphere out
        float Depth = 0.0f;
        Vector3f Point;   // on the obstacle
    };

public:
    VehicleWorldCollision();
    ~VehicleWorldCollision();

    void setIsland( const char *pIsland );
    void setHeightFunction( HeightFunction function ) { heightFunction = std::move( function ); }
    // Library collision (commonworld.bnk Library.dhk) placed by the sector
    // .pmi instance lists (V / O static models), see loadLibrary.
    bool loadLibrary( const Bank &commonBank );
    // Loads the collision of the sectors around a position (synchronously,
    // once per sector; same brick layout as EdenWorld).
    void streamAround( const Vector3f &position, int32_t sectorRadius );
    // Load-ahead: at most one not yet loaded sector of the square, the one
    // nearest 'ahead' first (EdenWorld::preloadOne's twin). The sector is read
    // and built on a worker thread and attached by a later call. False when the
    // square is complete.
    bool preloadOne( const Vector3f &position, const Vector3f &ahead, int32_t sectorRadius );
    // Drops the sectors outside the square (streamed back in when the car returns); what was added by hand stays.
    // Without this every sector ever visited stayed in memory.
    uint32_t unloadFar( const Vector3f &position, int32_t sectorRadius );
    void clear();
    // Extra collision (spot banks: <spot>_sc_*.shk in the spot frame).
    void addCollision( const HavokCollision &collision, const Matrix4x4f &toWorld, bool bRoad );
    // Static triangles in world space (mod props marked `solid`): two sided, not road.
    // surface: the authored tyre surface of every triangle (0 tarmac, 1 dirt, 2 grass, 0xff = none, the old law).
    void addStaticTriangles( const std::vector<Vector3f> &vertices, const std::vector<uint32_t> &indices,
                             float friction = 0.7f, uint8_t surface = 0xff );
    // Test mode (-vehtest): an infinite horizontal road plane y = height with
    // the given friction replaces the world (no obstacles).
    void setFlatGround( bool bEnable, float height = 0.0f, float friction = 0.7f ) {
        bFlatGround = bEnable;
        flatHeight = height;
        flatFriction = friction;
    }

    // Closest hit along a ray (Havok triangles, then the heightfield when
    // nothing nearer is found). dir normalized.
    // Debug "ghost" (the F4 panel / -ghost): the static world and the roads are ignored, so a car can be driven
    // through a rock wall (the TDU2 Hawai test cave sits behind one). The ground pull stays off too: toggle it off
    // again once inside.
    // Hawai test cave (F4 / -cavewalls): inside a box around the cave (39150..39550, 20100..20350) every static
    // triangle is ignored. The cave is a rock MESH (walls + roof, ~y 130..200) laid over flat heightfield terrain
    // (~y 100..121, which is the cave floor: -cavescan shows S hits above T hits), so with the rock off the car drives
    // on the terrain through the hollow. Hawai only.
    static bool &CaveWalls() {
        static bool bCave = false;
        return bCave;
    }
    static bool InCaveBox( const Vector3f &p ) {
        return p.x > 39150.0f && p.x < 39550.0f && p.z > 20100.0f && p.z < 20350.0f;
    }
    static bool &Ghost() {
        static bool bGhost = false;
        return bGhost;
    }
    bool raycast( const Vector3f &origin, const Vector3f &dir, float maxDistance, Hit &outHit ) const;
    // Deepest penetration of a sphere into the static world / roads.
    // pPrevious: the centre at the previous step (a centre that went inside a
    // thin box leaves through the face it entered).
    bool sphereContact( const Vector3f &center, float radius, Contact &outContact,
                        const Vector3f *pPrevious = nullptr ) const;

    // Road triangles (-R.shk) around a point (minimap).
    void forEachRoadTriangle( const Vector3f &center, float radius,
                              const std::function<void( const Vector3f &, const Vector3f &, const Vector3f & )> &callback ) const;

    size_t getNumTriangles() const;
    // Changes whenever collision is added or dropped (the minimap's cache key).
    inline uint32_t getRevision() const { return revision; }
    // Debug (-scanroadsurface): triangle count per mesh material value, road / other meshes.
    void logMaterialHistogram() const;
    // Debug: the materials of every triangle (any height) over the point (x, z): 'R' road / 'S' static + value.
    void materialsAt( float x, float z, std::set<std::string> &out ) const;
    inline size_t getNumSectors() const { return loadedSectors.size(); }

private:
    struct Triangle {
        Vector3f A, B, C;
        Vector3f Normal;
        float Friction;
        uint32_t Material = 0;
        uint8_t Surface = 0xff; // the authored tyre-surface override (0 tarmac, 1 dirt, 2 grass, 0xff none)
        bool bRoad;
    };
    static Vector3f TriangleCentre( const Triangle &t ) { return ( t.A + t.B + t.C ) * ( 1.0f / 3.0f ); }
    static bool TriangleIsFloor( const Triangle &t ) {
        const Vector3f n = ( t.B - t.A ).cross( t.C - t.A );
        const float length = n.length();
        return length > 1e-9f && std::abs( n.y ) / length > 0.7f;
    }
    struct Box {
        Matrix4x4f Transform; // centre + orientation
        Matrix4x4f Inverse;
        Vector3f HalfExtents;
        float Friction;
    };
    struct Capsule {
        Vector3f A, B;
        float Radius;
    };

    static constexpr float kCellSize = 8.0f;

    std::string islandFolder;
    bool bFlatGround = false;
    float flatHeight = 0.0f;
    float flatFriction = 0.7f;
    HeightFunction heightFunction;
    using CellMap = std::unordered_map<uint64_t, std::vector<uint32_t>>; // cell key -> primitives
    // The primitives of one sector (or of everything added by hand) with their own cells: a worker builds a sector on
    // its own, and attaching or dropping it is one step on the main thread.
    struct Chunk {
        uint32_t Sector = kManualChunk; // row * 1024 + column
        std::vector<Triangle> Triangles;
        std::vector<Box> Boxes;
        std::vector<Capsule> Capsules;
        CellMap TriangleCells, BoxCells, CapsuleCells;
        // The cells in use: a query skips the chunks it cannot touch.
        int32_t CellX0 = INT32_MAX, CellX1 = INT32_MIN, CellZ0 = INT32_MAX, CellZ1 = INT32_MIN;

        inline bool touches( int32_t x0, int32_t x1, int32_t z0, int32_t z1 ) const {
            return x1 >= CellX0 && x0 <= CellX1 && z1 >= CellZ0 && z0 <= CellZ1;
        }
    };
    static constexpr uint32_t kManualChunk = 0xffffffffu; // addCollision / addStaticTriangles
    std::vector<std::unique_ptr<Chunk>> chunks;
    std::unordered_set<uint32_t> loadedSectors; // row * 1024 + column, also those without a bank or on the worker
    std::future<std::unique_ptr<Chunk>> pendingChunk; // the sector the worker is building (preloadOne)
    uint32_t pendingSector = kManualChunk;                // its key while pendingChunk is valid
    uint32_t revision = 0;

    static uint64_t CellKey( int32_t x, int32_t z ) {
        return ( static_cast<uint64_t>( static_cast<uint32_t>( x ) ) << 32 ) | static_cast<uint32_t>( z );
    }
    // Reads and builds a sector (nullptr: no bank). Touches only the library and the folder name, which stay the same
    // while a worker runs.
    std::unique_ptr<Chunk> buildSector( int32_t row, int32_t column ) const;
    void addLibraryInstances( Chunk &chunk, const Bank &sectorBank, const std::string &name, const Vector3f &sectorOrigin ) const;
    void attachChunk( std::unique_ptr<Chunk> pChunk );
    void finishPendingChunk(); // waits for the worker
    Chunk &getManualChunk();
    static void AddCollision( Chunk &chunk, const HavokCollision &collision, const Matrix4x4f &toWorld, bool bRoad );

    // Library.dhk: one hkpPhysicsSystem of fixed bodies (box / capsule /
    // sphere / MOPP mesh). Eden entries {u64 hash, u32 index, u32 type}:
    // type 0 (index 0..n-1) and type 1 (index n..2n-1, hash = the library
    // node hashcode of the .pmi MOB records) per model, type 3 "Phys"+k per
    // body; the extra block lists per model {u32 model; u32; cd x2; u32
    // numBodies; cd; 0 x2} + numBodies x 0x80 (body pose, motion type 7)
    // in body order [DATA, Library.dhk: 461 models, 864 bodies].
    std::unique_ptr<HavokCollision> library;
    std::unordered_map<uint64_t, std::pair<uint32_t, uint32_t>> libraryModels; // hash -> first body, count
    // Per body: model-local pose of the extra block x inverse(packfile body
    // transform). The packfile bodies are laid out side by side (export
    // layout, e.g. x -20 m), the extra block holds the model-local pose
    // [DATA: small offsets, same rotations].
    std::vector<Matrix4x4f> libraryBodyCorrections;
    static void AddCells( Chunk &chunk, CellMap &cells, const Vector3f &boundsMin, const Vector3f &boundsMax, uint32_t index );
};
