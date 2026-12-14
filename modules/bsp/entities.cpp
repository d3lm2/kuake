module;

#include <cstring>
#include <vector>
#include <optional>
#include <string>
#include <cstdio>
#include <cstdlib>

export module bsp : entities;

import algebra;

import : bspdef;

namespace tire {

using namespace algebra;

// Map spawn spot: origin at feet level and the yaw from the angle key.
export struct SpawnPointSct {
    vector3f _origin{};
    float _yaw{};
};

// Finds the first info_player_start entity: origin from the "origin" key
// ("x y z"), yaw from the "angle" key (engine maps angle to angles[1]
// parity). Nullopt when the map has no spawn spot or a malformed one.
export auto findSpawnPoint( const std::vector<EntityRawData>& entities ) -> std::optional<SpawnPointSct> {
    for ( const auto& entity : entities ) {
        const auto classname = entity.getValue( "classname" );

        if ( !classname.has_value() || ( classname.value() != "info_player_start" ) ) {
            continue;
        }

        const auto originText = entity.getValue( "origin" );

        if ( !originText.has_value() ) {
            return std::nullopt;
        }

        auto origin = vector3f{};

        if ( std::sscanf( originText.value().c_str(), "%f %f %f", &origin[0], &origin[1], &origin[2] ) != 3 ) {
            return std::nullopt;
        }

        auto spot = SpawnPointSct{};
        spot._origin = origin;
        spot._yaw = 0.0f;

        const auto angleText = entity.getValue( "angle" );

        if ( angleText.has_value() ) {
            spot._yaw = std::strtof( angleText.value().c_str(), nullptr );
        }

        return spot;
    }

    return std::nullopt;
}

}  // namespace tire
