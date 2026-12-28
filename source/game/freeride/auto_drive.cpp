#include "shared.h"
#include "auto_drive.h"

#include "game/map_screen.h"
#include "system/cmd_line.h"

namespace {
constexpr float kStuckSeconds = 4.0f;
constexpr float kLane = 2.2f; // m: the route is the middle of the road, on a motorway the crash barrier
constexpr float kLateralGrip = 4.5f; // m/s2 the bends are taken with
constexpr float kBraking = 4.0f;     // m/s2 planned ahead of a bend
constexpr float kRacePush = 1.8f;    // -autorace: both of them harder

// The point 'along' metres into the route.
Vector3f PointAt( const std::vector<Vector3f> &points, float along ) {
    for ( size_t i = 0; i + 1 < points.size(); i++ ) {
        const Vector3f segment( points[i + 1].x - points[i].x, 0.0f, points[i + 1].z - points[i].z );
        const float length = segment.length();
        if ( along <= length && length > 1e-4f ) {
            return Vector3f( points[i].x, 0.0f, points[i].z ) + segment * ( along / length );
        }
        along -= length;
    }
    return Vector3f( points.back().x, 0.0f, points.back().z );
}

// The same point, 'offset' metres to the right of the driving direction.
Vector3f Lane( const std::vector<Vector3f> &points, float along, float offset ) {
    const Vector3f point = PointAt( points, along );
    const Vector3f direction = PointAt( points, along + 4.0f ) - PointAt( points, Max( 0.0f, along - 4.0f ) );
    const float length = direction.length();
    return length < 0.5f ? point : point + Vector3f( -direction.z, 0.0f, direction.x ) * ( offset / length );
}

float WrapAngle( float angle ) {
    while ( angle > kPI ) {
        angle -= 2.0f * kPI;
    }
    while ( angle < -kPI ) {
        angle += 2.0f * kPI;
    }
    return angle;
}
} // namespace

void AutoDrive::initialize() {
    targets.clear();
    const char *pTargets = CmdLine::GetArgValue( "-autodrive" );
    while ( pTargets != nullptr && *pTargets != '\0' ) {
        float x = 0.0f, z = 0.0f;
        if ( sscanf( pTargets, "%f,%f", &x, &z ) != 2 ) {
            OTDU_LOG_WARN( "AutoDrive: '%s' is not x,z\n", pTargets );
            break;
        }
        targets.push_back( Vector3f( x, 0.0f, z ) );
        pTargets = strchr( pTargets, ';' );
        pTargets = pTargets != nullptr ? pTargets + 1 : nullptr;
    }
    maxSpeed = static_cast<float>( Max( 10, CmdLine::GetArgInt( "-autodrivespeed", 90 ) ) ) / 3.6f;
    bRace = CmdLine::HasArg( "-autorace" );
    if ( bRace ) {
        maxSpeed = static_cast<float>( Max( 10, CmdLine::GetArgInt( "-autorace", 110 ) ) ) / 3.6f;
    }
}

void AutoDrive::log( const Vector3f &position, float speedKmh, float deltaTime ) {
    distance += fabsf( speedKmh ) / 3.6f * deltaTime;
    driveTime += deltaTime;
    logTime += deltaTime;
    if ( logTime >= 15.0f ) {
        logTime = 0.0f;
        OTDU_LOG_INFO( "AutoDrive: %.0f s, %.1f km, %.0f km/h at %.0f,%.0f, %u arrivals, %u resets\n", driveTime,
                       distance / 1000.0f, speedKmh, position.x, position.z, numArrivals, numResets );
    }
}

bool AutoDrive::tickCourse( const std::vector<Vector3f> &course, const Matrix4x4f &carWorld, float speedKmh, float deltaTime,
                            VehicleDynamics::Input &input, Vector3f &outPosition, float &outHeading ) {
    input = VehicleDynamics::Input();
    const Vector3f position = carWorld.getTranslation();
    log( position, speedKmh, deltaTime );
    // The nearest place on the course around the last one: a circuit passes the same road every lap.
    float walked = 0.0f, best = 1e9f, along = courseAlong;
    for ( size_t i = 0; i + 1 < course.size() && walked < courseAlong + 120.0f; i++ ) {
        const Vector3f segment( course[i + 1].x - course[i].x, 0.0f, course[i + 1].z - course[i].z );
        const float length = segment.length();
        if ( walked + length >= courseAlong - 30.0f && length > 1e-4f ) {
            const Vector3f toCar( position.x - course[i].x, 0.0f, position.z - course[i].z );
            const float t = Clamp( toCar.dot( segment ) / ( length * length ), 0.0f, 1.0f );
            const float gap = ( toCar - segment * t ).length();
            if ( gap < best ) {
                best = gap;
                along = walked + length * t;
            }
        }
        walked += length;
    }
    courseAlong = along;
    return course.size() >= 2 && follow( course, along, best, carWorld, fabsf( speedKmh ) / 3.6f, deltaTime, input,
                                         outPosition, outHeading );
}

bool AutoDrive::tick( MapScreen &map, const Matrix4x4f &carWorld, float speedKmh, float deltaTime,
                      VehicleDynamics::Input &input, Vector3f &outPosition, float &outHeading ) {
    input = VehicleDynamics::Input();
    const Vector3f position = carWorld.getTranslation();
    log( position, speedKmh, deltaTime );

    if ( bRouted && map.getRoutePoints().size() < 2 ) {
        bRouted = false; // the map closes the route on arrival
        numArrivals++;
        current = ( current + 1 ) % targets.size();
    }
    retryTime = Max( retryTime - deltaTime, 0.0f );
    if ( !bRouted && retryTime <= 0.0f ) {
        retryTime = 5.0f; // some places (the casino island) have no roads to it
        map.setTarget( targets[current] );
        bRouted = true;
        OTDU_LOG_INFO( "AutoDrive: to %.0f,%.0f, %.1f km\n", targets[current].x, targets[current].z,
                       map.getRouteLength() / 1000.0f );
    }
    const std::vector<Vector3f> &points = map.getRoutePoints();
    if ( points.size() < 2 ) {
        input.Brake = 1.0f;
        return false;
    }

    float offset = 0.0f;
    Vector3f tangent;
    const float along = Max( 0.0f, map.projectOnRoute( position, offset, tangent ) );
    return follow( points, along, offset, carWorld, fabsf( speedKmh ) / 3.6f, deltaTime, input, outPosition, outHeading );
}

bool AutoDrive::follow( const std::vector<Vector3f> &points, float along, float offset, const Matrix4x4f &carWorld,
                        float speed, float deltaTime, VehicleDynamics::Input &input, Vector3f &outPosition,
                        float &outHeading ) {
    const Vector3f position = carWorld.getTranslation();
    // Pure pursuit: steer at a point of the route ahead of the car.
    const float lookAhead = along + 7.0f + speed * 0.55f;
    // A race goes down the middle: the opponents keep to both sides of the line.
    laneOffset = Max( bRace ? 0.0f : kLane, laneOffset - 0.1f * deltaTime );
    const Vector3f aim = Lane( points, lookAhead, laneOffset );
    const Vector3f toAim( aim.x - position.x, 0.0f, aim.z - position.z );
    const Vector3f forward = carWorld.transformVector( Vector3f( 0.0f, 0.0f, 1.0f ) );
    const float error = WrapAngle( atan2f( toAim.x, toAim.z ) - atan2f( forward.x, forward.z ) );
    input.Steering = Clamp( error * -1.6f, -1.0f, 1.0f ); // a growing heading is a left turn

    // The speed each bend ahead allows, plus what can be braked off on the way.
    const float grip = bRace ? kLateralGrip * kRacePush : kLateralGrip;
    const float braking = bRace ? kBraking * kRacePush : kBraking;
    float wanted = maxSpeed;
    constexpr float kStep = 12.0f;
    for ( float ahead = 0.0f; ahead < 110.0f; ahead += kStep ) {
        const Vector3f a = PointAt( points, along + ahead );
        const Vector3f b = PointAt( points, along + ahead + kStep );
        const Vector3f c = PointAt( points, along + ahead + 2.0f * kStep );
        const float turn = fabsf( WrapAngle( atan2f( c.x - b.x, c.z - b.z ) - atan2f( b.x - a.x, b.z - a.z ) ) );
        const bool bEnd = ( c - b ).length() < 1.0f;
        const float bend = bEnd || turn < 0.03f ? maxSpeed : Max( 5.0f, sqrtf( grip * kStep / turn ) );
        wanted = Min( wanted, sqrtf( bend * bend + 2.0f * braking * ahead ) );
    }
    if ( fabsf( error ) > 0.6f ) {
        wanted = Min( wanted, 6.0f );
    }
    if ( speed < wanted ) {
        input.Throttle = Clamp( ( wanted - speed ) * 0.35f, 0.15f, 1.0f );
    } else {
        input.Brake = Clamp( ( speed - wanted - 1.0f ) * 0.25f, 0.0f, 1.0f );
    }

    const bool bOver = carWorld.transformVector( Vector3f( 0.0f, 1.0f, 0.0f ) ).y < 0.4f;
    stuckTime = speed < 1.0f || bOver || offset > 40.0f ? stuckTime + deltaTime : 0.0f;
    if ( stuckTime < kStuckSeconds ) {
        return false;
    }
    stuckTime = 0.0f;
    numResets++;
    // A little further along each time, or a bad spot would hold the car for ever.
    laneOffset = Min( laneOffset + 1.5f, bRace ? 3.0f : 8.0f ); // a wide centre strip: keep further to the right
    // Stuck again at the same place (the middle of a roundabout has a wall all round): skip further ahead every time.
    const float dx = position.x - lastStuck.x, dz = position.z - lastStuck.z;
    numStuckHere = dx * dx + dz * dz < 25.0f * 25.0f ? numStuckHere + 1 : 0;
    lastStuck = position;
    const float restart = along + 12.0f + 15.0f * static_cast<float>( numStuckHere );
    outPosition = Lane( points, restart, laneOffset );
    outPosition.y = position.y;
    const Vector3f next = Lane( points, restart + 8.0f, laneOffset );
    outHeading = atan2f( next.x - outPosition.x, next.z - outPosition.z );
    OTDU_LOG_INFO( "AutoDrive: stuck at %.0f,%.0f (%.0f m off the route%s), back on the route\n", position.x, position.z,
                   offset, bOver ? ", rolled over" : "" );
    return true;
}
