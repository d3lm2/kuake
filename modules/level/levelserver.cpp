module;

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

export module level : levelserver;

import : level;
import gamelib;
import bsp;
import algebra;

namespace tire {

// Finds the first info_player_start entity.
// Origin from the "origin" key ("x y z"), yaw from 
// the "angle" key (engine maps angle to angles[1]
// parity). Nullopt when the map has no spawn spot or a malformed one.
auto findSpawnPoint( const std::vector<EntityRawData>& entities ) -> std::optional<std::pair<algebra::vector3f, float>> {
    for ( const auto& entity : entities ) {
        const auto classname = entity.getValue( "classname" );

        if ( !classname.has_value() || ( classname.value() != "info_player_start" ) ) {
            continue;
        }

        const auto originText = entity.getValue( "origin" );

        if ( !originText.has_value() ) {
            return std::nullopt;
        }

        auto origin = algebra::vector3f{};

        if ( std::sscanf( originText.value().c_str(), "%f %f %f", &origin[0], &origin[1], &origin[2] ) != 3 ) {
            return std::nullopt;
        }

        auto spot = std::pair<algebra::vector3f, float>{ origin, 0.0f };

        const auto angleText = entity.getValue( "angle" );

        if ( angleText.has_value() ) {
            spot.second = std::strtof( angleText.value().c_str(), nullptr );
        }

        return spot;
    }

    return std::nullopt;
}

// ============================================================================
// ============== LevelServer =================================================
// ============================================================================

export struct LevelServer final : Level {
    LevelServer() = delete;

    LevelServer( std::shared_ptr<tire::PakCollection> paks )
        : Level{ std::move( paks ) } {
        //
    }

    LevelServer( const LevelServer& other ) = delete;
    LevelServer( LevelServer&& other ) = delete;
    auto operator=( const LevelServer& other ) -> LevelServer& = delete;
    auto operator=( LevelServer&& other ) -> LevelServer& = delete;

    ~LevelServer() = default;

    // Loads the map shared with the client and processes it into the
    // collision world.
    auto loadLevel( std::string_view levelName ) -> void override {
        //
        loadMapBsp( levelName );

        _planes = _level->planes();
        _clipNodes = _level->clipNodes();
        _models = _level->models();
        _spawn = findSpawnPoint( _level->entities() );
    }

    // Drops the collision world and the parsed bsp map data.
    auto releaseLevel() -> void override {
        //
        _planes = std::vector<BspPlane>{};
        _clipNodes = std::vector<BspClipNodeShort>{};
        _models = std::vector<BspModel>{};
        _spawn = std::nullopt;
        _level.reset();
    }

    // Map spawn spot, nullopt when the loaded map has no info_player_start.
    [[nodiscard]]
    auto spawnPoint() const -> std::optional<std::pair<algebra::vector3f, float>> {
        //
        return _spawn;
    }

    // Player collision hull built over the loaded world, the world outlives
    // every hull use because it is owned here.
    [[nodiscard]]
    auto worldHull() const -> HullSct {
        if ( !isLevelActive() ) {
            throw std::runtime_error( "levelserver: worldHull requested with no level loaded" );
        }

        return HullSct{
            ._firstClipNode = _models.front()._headnode[1],
            ._clipNodes = std::span<const BspClipNodeShort>{ _clipNodes.data(), _clipNodes.size() },
            ._planes = std::span<const BspPlane>{ _planes.data(), _planes.size() },
            ._clipMins = { -16.0f, -16.0f, -24.0f },
            ._clipMaxs = { 16.0f, 16.0f, 32.0f },
        };
    }

private:
    // Collision world cut of the loaded map.
    std::vector<BspPlane> _planes{};
    std::vector<BspClipNodeShort> _clipNodes{};
    std::vector<BspModel> _models{};
    std::optional<std::pair<algebra::vector3f, float>> _spawn{};
};

}  // namespace tire
