#pragma once

#include "physics/vehicle_dynamics.h"

class MapScreen;

// Test aid (not in the original): '-autodrive <x,z>[;<x,z>...]' drives the
// player's own car along the GPS route to each point in turn, again and again,
// through the normal vehicle input. '-autodrivespeed <km/h>' caps the speed
// (default 90). For soak runs and measurements that repeat: the physics, the
// traffic and the streaming work as when somebody plays.
//
// '-autorace [km/h]' drives a race the same way, along the line of its gates
// (the opponents' course), so that a race is run from start to finish under
// the car's own power. The number caps the speed (default 110).
class AutoDrive {
public:
    void initialize(); // reads the command line
    inline bool isActive() const { return !targets.empty(); }
    inline bool isRacing() const { return bRace; }
    // Like tick, along a race course; it starts over when the course is a new one.
    bool tickCourse( const std::vector<Vector3f> &course, const Matrix4x4f &carWorld, float speedKmh, float deltaTime,
                     VehicleDynamics::Input &input, Vector3f &outPosition, float &outHeading );
    inline void restartCourse() { courseAlong = 0.0f; }

    // Writes the pedals and the steering. Returns true when the car has been
    // stuck for a while: it wants to be put at outPosition, facing outHeading.
    bool tick( MapScreen &map, const Matrix4x4f &carWorld, float speedKmh, float deltaTime,
               VehicleDynamics::Input &input, Vector3f &outPosition, float &outHeading );

private:
    // Drives towards the points, 'along' metres into them and 'offset' metres beside them.
    bool follow( const std::vector<Vector3f> &points, float along, float offset, const Matrix4x4f &carWorld, float speed,
                 float deltaTime, VehicleDynamics::Input &input, Vector3f &outPosition, float &outHeading );
    void log( const Vector3f &position, float speedKmh, float deltaTime );

    bool bRace = false;
    float courseAlong = 0.0f; // metres into the race course
    std::vector<Vector3f> targets;
    size_t current = 0;
    bool bRouted = false;
    float maxSpeed = 90.0f / 3.6f;
    float stuckTime = 0.0f;
    float retryTime = 0.0f;  // s until a target without a route is tried again
    float laneOffset = 0.0f; // metres to the right of the route line
    float logTime = 0.0f;
    float distance = 0.0f;
    float driveTime = 0.0f;
    uint32_t numArrivals = 0;
    uint32_t numResets = 0;
    Vector3f lastStuck;
    uint32_t numStuckHere = 0; // resets in a row at that place
};
