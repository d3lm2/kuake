module;

#include <format>
#include <memory>
#include <print>
#include <stdexcept>
#include <string_view>
#include <span>

export module level : level;

import common;
import log;
import engcontrol;
import graph;
import models;
import fileres;
import bsp;
import gamelib;

namespace tire {

// ============================================================================
// ============== Level =======================================================
// ============================================================================

export struct Level {
public:
    Level() = delete;

    Level( std::shared_ptr<tire::PakCollection> paks )
        : _paks{ std::move( paks ) } {
        //
    }

    Level( const Level& other ) = delete;
    Level( Level&& other ) = delete;

    auto operator=( const Level& other ) -> Level& = delete;
    auto operator=( Level&& other ) -> Level& = delete;

    virtual ~Level() = default;

    // Accept map name and serach appropriate map
    // across pak files load it and build level graph, server data and other.
    virtual auto loadLevel( std::string_view levelName ) -> void = 0;

    virtual auto releaseLevel() -> void = 0;

    [[nodiscard]]
    auto isLevelActive() const -> bool {
        //
        return _level != nullptr;
    }

protected:
    // Loads the named map from the paks and parses it into the shared Bsp,
    // any missing lump or parse failure throws.
    auto loadMapBsp( std::string_view levelName ) -> void {
        auto data = _paks->getLump( levelName );

        // TODO: No such map.
        if ( !data.has_value() ) {
            throw exception::bad_quake_resource( std::format( "level: entry {} not found in loaded paks", levelName ) );
        }

        try {
            _level = std::make_unique<Bsp>( std::move( *data ) );
        } catch ( const exception::bad_quake_resource& e ) {
            log::fatal( "bad quake resource exception caught, message:\n{}", e.what() );
        } catch ( const exception::bad_value& e ) {
            log::fatal( "bad value exception caught, message:\n{}", e.what() );
        }
    }

protected:
    // This session pak files, where all resources placed.
    std::shared_ptr<tire::PakCollection> _paks{};

    // Active loaded level.
    std::unique_ptr<Bsp> _level{};

    // Active game state.
    std::unique_ptr<GameLib> _game{};

private:
    auto registerCommands() -> void {
        // call: $ map {map name}
        tire::EngineControl::addCommand( "map", [this]( const tire::CmdArgs& args ) -> void {
            //
        } );
    }
};

}  // namespace tire
