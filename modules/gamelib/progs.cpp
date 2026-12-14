module;

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <expected>
#include <limits>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "progdefs.h"

export module gamelib : progs;

import protocol;
import algebra;
import engcontrol;
import log;

import : qcvm;
import : qcvmdef;
import : world;
import : phys;
import : move;

namespace tire {

enum showbboxflags_t {
    SHOWBBOX_LINK_NONE = 0,
    SHOWBBOX_LINK_OUTGOING = 1,
    SHOWBBOX_LINK_INCOMING = 2,
    SHOWBBOX_LINK_BOTH = SHOWBBOX_LINK_OUTGOING | SHOWBBOX_LINK_INCOMING,
};

union eval_s {
    string_t string;  // int
    float _float;
    float vector[3];
    func_t function;  // int
    int _int;
    int edict;
};

constexpr auto d_maxEntLeafs = size_t{ 32 };

export struct edict_s {
    bool free; /* don't modify directly, use ED_AddToFreeList/ED_RemoveFromFreeList */
    link_t freechain;
    link_t area; /* linked to a division node or leaf */

    int num_leafs;
    int leafnums[d_maxEntLeafs];

    EntityStateSct baseline;
    unsigned char alpha; /* johnfitz -- hack to support alpha since it's not part of entvars_t */
    unsigned char scale; /* Quakespasm: added for model scale support. */
    bool forcewater;     /* mod overrides waterlevel */
    bool sendforcewater; /* waterlevel override has changed and needs to be sent over to the client */
    bool sendinterval;   /* johnfitz -- send time until nextthink to client for better lerp timing */
    float oldframe;
    float oldthinktime;

    int showbboxframe;             /* last render frame this entity was highlighted by r_showbboxes & co */
    showbboxflags_t showbboxflags; /* highlighted entity link types */

    float freetime; /* sv.time when the object was freed */
    entvars_t v;    /* C exported fields from progs */

    /* other fields from progs come immediately after */
};

export using edict_t = edict_s;

constexpr auto d_progsVersion = uint32_t{ 6 };
constexpr auto d_progsCrc = uint32_t{ 5927 };
constexpr auto d_maxEdicts = size_t{ 1024 };
constexpr auto d_tempStringSize = size_t{ 16384 };
constexpr auto d_spawnParmCount = size_t{ 16 };
constexpr auto d_lightStyleCount = size_t{ 64 };
constexpr auto d_precacheCapacity = size_t{ 256 };
constexpr auto d_worldEntity = int32_t{ 0 };
constexpr auto d_clientEntity = int32_t{ 1 };
constexpr auto d_spawnMarkerEntity = int32_t{ 2 };
constexpr auto d_solidSlidebox = float{ 3.0f };
constexpr auto d_solidBsp = float{ 4.0f };
constexpr auto d_movetypeWalk = float{ 3.0f };
constexpr auto d_movetypePush = float{ 7.0f };
constexpr auto d_flOnground = int32_t{ 512 };
constexpr auto d_flJumpReleased = int32_t{ 4096 };

auto readProgsUint32( const std::byte* data ) -> uint32_t {
    const auto b0 = static_cast<uint32_t>( std::to_integer<uint8_t>( data[0] ) );
    const auto b1 = static_cast<uint32_t>( std::to_integer<uint8_t>( data[1] ) );
    const auto b2 = static_cast<uint32_t>( std::to_integer<uint8_t>( data[2] ) );
    const auto b3 = static_cast<uint32_t>( std::to_integer<uint8_t>( data[3] ) );
    return b0 | ( b1 << 8U ) | ( b2 << 16U ) | ( b3 << 24U );
}

auto qcGameStateCallback( QCVM* vm, float frame, int32_t think, void* user ) -> ResultCodesEnum;

// ============================================================================
// ============== QCGame ======================================================
// ============================================================================

export struct QCGame final {
public:
    QCGame() = default;

    QCGame( const QCGame& rhs ) = delete;
    QCGame( QCGame&& rhs ) = delete;

    auto operator=( const QCGame& rhs ) -> QCGame& = delete;
    auto operator=( QCGame&& rhs ) -> QCGame& = delete;

    ~QCGame() = default;

    auto initialize( std::vector<std::byte> progsBytes, std::string_view mapName, const HullSct& worldHull,
                     const std::pair<algebra::vector3f, float>& spawnPoint ) -> ResultCodesEnum {
        if ( _initialized ) {
            return ResultCodesEnum::QCVM_UNKNOWN_ERROR;
        }

        _progsBytes = std::move( progsBytes );
        if ( _progsBytes.size() < sizeof( QCVMHeaderSct ) ) {
            log::error( "qc: progs.dat is shorter than its header" );
            return ResultCodesEnum::QCVM_INVALID_PROGS;
        }

        const auto* bytes = _progsBytes.data();
        const auto version = readProgsUint32( bytes + offsetof( QCVMHeaderSct, _version ) );
        const auto crc = readProgsUint32( bytes + offsetof( QCVMHeaderSct, _crc ) );
        const auto numGlobals = readProgsUint32( bytes + offsetof( QCVMHeaderSct, _numGlobals ) );
        const auto numEntityFields = readProgsUint32( bytes + offsetof( QCVMHeaderSct, _numEntityFields ) );

        if ( version != d_progsVersion ) {
            log::error( "qc: unsupported progs.dat version {}, expected {}", version, d_progsVersion );
            return ResultCodesEnum::QCVM_UNSUPPORTED_VERSION;
        }

        if ( crc != d_progsCrc ) {
            log::error( "qc: unsupported progs.dat CRC {}, expected {}", crc, d_progsCrc );
            return ResultCodesEnum::QCVM_INVALID_PROGS;
        }

        if ( static_cast<size_t>( numGlobals ) * sizeof( uint32_t ) < sizeof( globalvars_t ) ||
             static_cast<size_t>( numEntityFields ) * sizeof( uint32_t ) < sizeof( entvars_t ) ) {
            log::error( "qc: progs.dat global or entity prefix is too small" );
            return ResultCodesEnum::QCVM_INVALID_PROGS;
        }

        _worldHull = worldHull;
        _vm._progs = _progsBytes.data();
        _vm._lenProgs = _progsBytes.size();

        auto fieldSize = size_t{};
        auto result = _vm.queryEntityInfo( nullptr, &fieldSize );
        if ( result != ResultCodesEnum::QCVM_OK ) {
            return result;
        }

        _entityFieldOffset = offsetof( edict_t, v );
        const auto unalignedStride = _entityFieldOffset + fieldSize;
        const auto alignment = alignof( edict_t );
        _entityStride = ( ( unalignedStride + alignment - 1 ) / alignment ) * alignment;

        const auto storageSize = _entityStride * d_maxEdicts;
        const auto storageUnits = ( storageSize + sizeof( std::max_align_t ) - 1 ) / sizeof( std::max_align_t );
        _entityStorage = std::make_unique<std::max_align_t[]>( storageUnits );
        std::memset( _entityStorage.get(), 0, storageUnits * sizeof( std::max_align_t ) );

        _tempStrings.fill( '\0' );
        _vm._entities = _entityStorage.get();
        _vm._lenEntities = storageSize;
        _vm._entityStride = _entityStride;
        _vm._entityFieldOffset = _entityFieldOffset;
        _vm._tempstrings = _tempStrings.data();
        _vm._lenTempstrings = _tempStrings.size();

        result = _vm.init();
        if ( result != ResultCodesEnum::QCVM_OK ) {
            return result;
        }

        if ( _vm._numBuiltins != 78 || _vm._lenStrings == 0 ) {
            return ResultCodesEnum::QCVM_INVALID_PROGS;
        }

        for ( auto& builtin : _vm._builtins ) {
            builtin._user = this;
        }
        _vm._stateCallback = qcGameStateCallback;
        _vm._stateCallbackUser = this;

        registerCvars();

        const auto worldspawnString = findStringOffset( "worldspawn" );
        const auto spawnMarkerString = findStringOffset( "info_player_start" );
        const auto playerString = findStringOffset( "player" );
        if ( !worldspawnString.has_value() || !spawnMarkerString.has_value() || !playerString.has_value() ) {
            log::error( "qc: required worldspawn, info_player_start, or player string is absent" );
            return ResultCodesEnum::QCVM_INVALID_PROGS;
        }

        _worldspawnString = *worldspawnString;
        _spawnMarkerString = *spawnMarkerString;
        _playerString = *playerString;

        _activeEntityCount = 3;
        _time = 1.0f;
        _frameTime = 0.0f;
        _currentCmd = sproto::UserCmdSct{};
        _spawnParms.fill( 0.0f );
        _playerSpawned = false;

        _modelPrecaches.clear();
        _modelPrecaches.emplace_back();
        _modelPrecaches.emplace_back( mapName );
        _soundPrecaches.clear();
        _soundPrecaches.emplace_back();
        std::fill( _lightStyles.begin(), _lightStyles.end(), std::string{ "m" } );

        auto* world = edict( d_worldEntity );
        world->free = false;
        world->v.classname = _worldspawnString;
        world->v.modelindex = 1.0f;
        world->v.solid = d_solidBsp;
        world->v.movetype = d_movetypePush;

        const auto mapNameString = findStringOffset( mapName );
        if ( mapNameString.has_value() ) {
            world->v.model = *mapNameString;
            _vm._globalsTyped->mapname = *mapNameString;
        }

        auto* client = edict( d_clientEntity );
        client->free = true;

        auto* marker = edict( d_spawnMarkerEntity );
        marker->free = false;
        marker->v.classname = _spawnMarkerString;
        for ( size_t i{}; i < algebra::vector3f::size; ++i ) {
            marker->v.origin[i] = spawnPoint.first[i];
        }
        marker->v.angles[1] = spawnPoint.second;
        linkEdict( d_spawnMarkerEntity );

        auto* globals = _vm._globalsTyped;
        globals->self = d_worldEntity;
        globals->other = d_worldEntity;
        globals->world = d_worldEntity;
        globals->time = _time;
        globals->frametime = 0.0f;
        globals->deathmatch = 0.0f;
        globals->coop = 0.0f;
        globals->teamplay = 0.0f;
        globals->serverflags = 0.0f;

        result = _vm.run( "worldspawn" );
        if ( result != ResultCodesEnum::QCVM_OK ) {
            return result;
        }

        _initialized = true;
        return ResultCodesEnum::QCVM_OK;
    }

    auto spawnPlayer() -> ResultCodesEnum {
        if ( !_initialized ) {
            return ResultCodesEnum::QCVM_INVALID_PROGS;
        }

        if ( _playerSpawned ) {
            return ResultCodesEnum::QCVM_OK;
        }

        auto* player = edict( d_clientEntity );
        clearEntityVars( player );

        player->free = false;
        player->v.colormap = 1.0f;
        player->v.team = 1.0f;
        player->v.netname = _playerString;

        auto* globals = _vm._globalsTyped;
        globals->self = d_clientEntity;
        globals->other = d_worldEntity;
        globals->time = _time;

        auto result = runGlobal( globals->SetNewParms );
        if ( result != ResultCodesEnum::QCVM_OK ) {
            return result;
        }

        for ( size_t i{}; i < d_spawnParmCount; ++i ) {
            _spawnParms[i] = ( &globals->parm1 )[i];
        }
        copySpawnParmsToGlobals();

        globals->self = d_clientEntity;
        globals->time = _time;

        result = runGlobal( globals->ClientConnect );
        if ( result != ResultCodesEnum::QCVM_OK ) {
            return result;
        }

        globals->self = d_clientEntity;
        globals->time = _time;

        result = runGlobal( globals->PutClientInServer );
        if ( result != ResultCodesEnum::QCVM_OK ) {
            return result;
        }

        if ( player->free || player->v.movetype != d_movetypeWalk || player->v.solid != d_solidSlidebox ) {
            log::error( "qc: PutClientInServer did not produce an active walk/slidebox player" );
            return ResultCodesEnum::QCVM_UNKNOWN_ERROR;
        }

        for ( size_t i{}; i < algebra::vector3f::size; ++i ) {
            player->v.v_angle[i] = player->v.angles[i];
            _currentCmd._viewAngles[i] = player->v.angles[i];
        }

        _playerSpawned = true;
        return ResultCodesEnum::QCVM_OK;
    }

    auto submitUserCmd( const sproto::UserCmdSct& cmd ) -> void { _currentCmd = cmd; }

    auto runFrame( float dt ) -> ResultCodesEnum {
        if ( !_initialized || !_playerSpawned ) {
            return ResultCodesEnum::QCVM_UNKNOWN_ERROR;
        }

        auto* player = edict( d_clientEntity );
        if ( player->free ) {
            return ResultCodesEnum::QCVM_UNKNOWN_ERROR;
        }

        _frameTime = dt;
        _vm._globalsTyped->frametime = _frameTime;
        _vm._globalsTyped->time = _time;

        for ( size_t i{}; i < algebra::vector3f::size; ++i ) {
            player->v.v_angle[i] = _currentCmd._viewAngles[i];
        }

        player->v.button0 = 0.0f;
        if ( ( _currentCmd._buttons & sproto::d_buttonAttack ) != 0 ) {
            player->v.button0 = 1.0f;
        }

        player->v.button2 = 0.0f;
        if ( ( _currentCmd._buttons & sproto::d_buttonJump ) != 0 ) {
            player->v.button2 = 1.0f;
        }

        if ( player->v.movetype != 0.0f && player->v.health > 0.0f ) {
            auto state = stateFromEdict( player );
            playerClientThink( state, _currentCmd, dt );
            writeClientThinkState( player, state );
        }

        if ( player->v.fixangle == 0.0f ) {
            player->v.angles[0] = -player->v.v_angle[0] / 3.0f;
            player->v.angles[1] = player->v.v_angle[1];
            player->v.angles[2] = 0.0f;
        }

        _vm._globalsTyped->self = d_worldEntity;
        _vm._globalsTyped->other = d_worldEntity;
        _vm._globalsTyped->time = _time;

        auto result = runGlobal( _vm._globalsTyped->StartFrame );
        if ( result != ResultCodesEnum::QCVM_OK ) {
            return result;
        }

        for ( size_t i{ 1 }; i < _activeEntityCount; ++i ) {
            const auto entityNumber = static_cast<int32_t>( i );
            auto* entity = edict( entityNumber );
            if ( entity->free ) {
                continue;
            }

            if ( entityNumber == d_clientEntity ) {
                _vm._globalsTyped->self = d_clientEntity;
                _vm._globalsTyped->time = _time;

                result = runGlobal( _vm._globalsTyped->PlayerPreThink );
                if ( result != ResultCodesEnum::QCVM_OK ) {
                    return result;
                }

                auto thinkResult = runThink( d_clientEntity, dt );
                if ( !thinkResult.has_value() ) {
                    return thinkResult.error();
                }
                if ( !thinkResult.value() ) {
                    continue;
                }

                player->v.waterlevel = 0.0f;
                player->v.watertype = 0.0f;

                auto state = stateFromEdict( player );

                playerPhysicsClient( state, dt, _worldHull );
                writePhysicsState( player, state );
                linkEdict( d_clientEntity );

                _vm._globalsTyped->self = d_clientEntity;
                _vm._globalsTyped->time = _time;
                result = runGlobal( _vm._globalsTyped->PlayerPostThink );
                if ( result != ResultCodesEnum::QCVM_OK ) {
                    return result;
                }
            } else {
                auto thinkResult = runThink( entityNumber, dt );
                if ( !thinkResult.has_value() ) {
                    return thinkResult.error();
                }
            }
        }

        _time += dt;
        _vm._globalsTyped->time = _time;

        return ResultCodesEnum::QCVM_OK;
    }

    [[nodiscard]]
    auto playerState() const -> PlayerStateSct {
        if ( !_initialized || !_playerSpawned ) {
            return PlayerStateSct{};
        }

        const auto* entities = reinterpret_cast<const uint8_t*>( _entityStorage.get() );
        const auto* player = reinterpret_cast<const edict_t*>( entities + _entityStride * d_clientEntity );
        auto state = PlayerStateSct{};
        state._origin = algebra::vector3f{ player->v.origin };
        state._velocity = algebra::vector3f{ player->v.velocity };
        state._viewAngles = algebra::vector3f{ player->v.v_angle };
        const auto flags = static_cast<int32_t>( player->v.flags );
        state._onground = ( flags & d_flOnground ) != 0;
        state._jumpReleased = ( flags & d_flJumpReleased ) != 0;
        return state;
    }

    auto completeInitialSnapshot() -> void {
        if ( _initialized && _playerSpawned ) {
            edict( d_clientEntity )->v.fixangle = 0.0f;
        }
    }

    auto spawnEdict() -> std::expected<int32_t, ResultCodesEnum> {
        for ( size_t i{ 2 }; i < _activeEntityCount; ++i ) {
            const auto number = static_cast<int32_t>( i );
            auto* entity = edict( number );
            if ( entity->free && ( entity->freetime < 2.0f || _time - entity->freetime > 0.5f ) ) {
                std::memset( entity, 0, _entityStride );
                entity->free = false;
                return number;
            }
        }

        if ( _activeEntityCount >= d_maxEdicts ) {
            log::error( "qc: edict capacity of {} exhausted", d_maxEdicts );
            return std::unexpected( ResultCodesEnum::QCVM_UNKNOWN_ERROR );
        }

        const auto number = static_cast<int32_t>( _activeEntityCount );
        ++_activeEntityCount;
        auto* entity = edict( number );
        std::memset( entity, 0, _entityStride );
        entity->free = false;
        return number;
    }

    auto removeEdict( int32_t entityNumber ) -> ResultCodesEnum {
        if ( entityNumber < d_spawnMarkerEntity || !validEntityNumber( entityNumber ) ) {
            return ResultCodesEnum::QCVM_ARGUMENT_OUT_OF_RANGE;
        }

        auto* entity = edict( entityNumber );
        if ( entity->free ) {
            return ResultCodesEnum::QCVM_OK;
        }

        entity->free = true;
        entity->freetime = _time;
        entity->v.model = 0;
        entity->v.modelindex = 0.0f;
        entity->v.colormap = 0.0f;
        entity->v.skin = 0.0f;
        entity->v.frame = 0.0f;
        entity->v.takedamage = 0.0f;
        entity->v.nextthink = -1.0f;
        entity->v.solid = 0.0f;
        for ( size_t i{}; i < algebra::vector3f::size; ++i ) {
            entity->v.origin[i] = 0.0f;
            entity->v.angles[i] = 0.0f;
        }
        return ResultCodesEnum::QCVM_OK;
    }

    auto nextEntity( int32_t start ) const -> int32_t {
        auto next = start + 1;
        if ( next < 0 ) {
            next = 0;
        }

        const auto* entities = reinterpret_cast<const uint8_t*>( _entityStorage.get() );
        for ( size_t i = static_cast<size_t>( next ); i < _activeEntityCount; ++i ) {
            const auto* entity = reinterpret_cast<const edict_t*>( entities + i * _entityStride );
            if ( !entity->free ) {
                return static_cast<int32_t>( i );
            }
        }
        return d_worldEntity;
    }

    auto findEntity( int32_t start, int32_t fieldOffset, std::string_view match )
        -> std::expected<int32_t, ResultCodesEnum> {
        if ( start < 0 || !validEntityNumber( start ) || fieldOffset < 0 ||
             static_cast<size_t>( fieldOffset ) >= _vm._header._numEntityFields ) {
            return std::unexpected( ResultCodesEnum::QCVM_ARGUMENT_OUT_OF_RANGE );
        }

        for ( size_t i = static_cast<size_t>( start + 1 ); i < _activeEntityCount; ++i ) {
            auto* entity = edict( static_cast<int32_t>( i ) );
            if ( entity->free ) {
                continue;
            }

            auto stringOffset = int32_t{};
            const auto* field = reinterpret_cast<const uint8_t*>( &entity->v ) + fieldOffset * sizeof( uint32_t );
            std::memcpy( &stringOffset, field, sizeof( stringOffset ) );
            const auto* candidate = _vm.stringFromOffset( stringOffset );
            if ( match == candidate ) {
                return static_cast<int32_t>( i );
            }
        }
        return d_worldEntity;
    }

    auto setOrigin( int32_t entityNumber, const algebra::vector3f& origin ) -> ResultCodesEnum {
        if ( !validActiveEntity( entityNumber ) ) {
            return ResultCodesEnum::QCVM_ARGUMENT_OUT_OF_RANGE;
        }

        auto* entity = edict( entityNumber );
        for ( size_t i{}; i < algebra::vector3f::size; ++i ) {
            entity->v.origin[i] = origin[i];
        }
        return linkEdict( entityNumber );
    }

    auto setSize( int32_t entityNumber, const algebra::vector3f& mins, const algebra::vector3f& maxs )
        -> ResultCodesEnum {
        if ( !validActiveEntity( entityNumber ) ) {
            return ResultCodesEnum::QCVM_ARGUMENT_OUT_OF_RANGE;
        }

        auto* entity = edict( entityNumber );
        for ( size_t i{}; i < algebra::vector3f::size; ++i ) {
            if ( mins[i] > maxs[i] ) {
                return ResultCodesEnum::QCVM_ARGUMENT_OUT_OF_RANGE;
            }
            entity->v.mins[i] = mins[i];
            entity->v.maxs[i] = maxs[i];
            entity->v.size[i] = maxs[i] - mins[i];
        }
        return linkEdict( entityNumber );
    }

    auto setModel( int32_t entityNumber, int32_t stringOffset ) -> ResultCodesEnum {
        if ( !validActiveEntity( entityNumber ) ) {
            return ResultCodesEnum::QCVM_ARGUMENT_OUT_OF_RANGE;
        }

        const auto* name = _vm.stringFromOffset( stringOffset );
        const auto found = std::find_if( _modelPrecaches.begin(), _modelPrecaches.end(),
                                         [name]( const std::string& candidate ) -> bool { return candidate == name; } );
        if ( found == _modelPrecaches.end() ) {
            log::error( "qc: setmodel without precache: {}", name );
            return ResultCodesEnum::QCVM_UNKNOWN_ERROR;
        }

        auto* entity = edict( entityNumber );
        entity->v.model = stringOffset;
        entity->v.modelindex = static_cast<float>( std::distance( _modelPrecaches.begin(), found ) );
        for ( size_t i{}; i < algebra::vector3f::size; ++i ) {
            entity->v.mins[i] = 0.0f;
            entity->v.maxs[i] = 0.0f;
            entity->v.size[i] = 0.0f;
        }
        return linkEdict( entityNumber );
    }

    auto precacheModel( std::string_view name ) -> ResultCodesEnum { return precacheName( _modelPrecaches, name ); }

    auto precacheSound( std::string_view name ) -> ResultCodesEnum { return precacheName( _soundPrecaches, name ); }

    auto setSpawnParms( int32_t entityNumber ) -> ResultCodesEnum {
        if ( entityNumber != d_clientEntity || !validActiveEntity( entityNumber ) ) {
            return ResultCodesEnum::QCVM_ARGUMENT_OUT_OF_RANGE;
        }

        copySpawnParmsToGlobals();
        return ResultCodesEnum::QCVM_OK;
    }

    auto randomValue() -> float { return std::generate_canonical<float, std::numeric_limits<float>::digits>( _rng ); }

    auto cvarValue( std::string_view name ) const -> float {
        const auto* cvar = EngControl::cvar()->findVar( name );
        if ( cvar == nullptr ) {
            return 0.0f;
        }
        return cvar->_value;
    }

    auto setCvar( std::string_view name, std::string_view value ) -> ResultCodesEnum {
        EngControl::cvar()->set( name, value );
        return ResultCodesEnum::QCVM_OK;
    }

    auto setLightStyle( int32_t style, std::string_view value ) -> ResultCodesEnum {
        if ( style < 0 || static_cast<size_t>( style ) >= _lightStyles.size() ) {
            return ResultCodesEnum::QCVM_ARGUMENT_OUT_OF_RANGE;
        }

        _lightStyles[static_cast<size_t>( style )] = value;
        return ResultCodesEnum::QCVM_OK;
    }

    auto setState( int32_t entityNumber, float frame, int32_t think ) -> ResultCodesEnum {
        if ( !validActiveEntity( entityNumber ) ) {
            return ResultCodesEnum::QCVM_ARGUMENT_OUT_OF_RANGE;
        }

        auto* entity = edict( entityNumber );
        entity->v.frame = frame;
        entity->v.think = think;
        entity->v.nextthink = _vm._globalsTyped->time + 0.1f;
        return ResultCodesEnum::QCVM_OK;
    }

private:
    auto edict( int32_t entityNumber ) -> edict_t* {
        auto* entities = reinterpret_cast<uint8_t*>( _entityStorage.get() );
        return reinterpret_cast<edict_t*>( entities + static_cast<size_t>( entityNumber ) * _entityStride );
    }

    auto validEntityNumber( int32_t entityNumber ) const -> bool {
        return entityNumber >= 0 && static_cast<size_t>( entityNumber ) < _activeEntityCount;
    }

    auto validActiveEntity( int32_t entityNumber ) const -> bool {
        if ( !validEntityNumber( entityNumber ) ) {
            return false;
        }

        const auto* entities = reinterpret_cast<const uint8_t*>( _entityStorage.get() );
        const auto* entity =
            reinterpret_cast<const edict_t*>( entities + static_cast<size_t>( entityNumber ) * _entityStride );
        return !entity->free;
    }

    auto clearEntityVars( edict_t* entity ) -> void {
        std::memset( &entity->v, 0, _vm._header._numEntityFields * sizeof( uint32_t ) );
    }

    auto linkEdict( int32_t entityNumber ) -> ResultCodesEnum {
        if ( !validEntityNumber( entityNumber ) ) {
            return ResultCodesEnum::QCVM_ARGUMENT_OUT_OF_RANGE;
        }

        auto* entity = edict( entityNumber );
        for ( size_t i{}; i < algebra::vector3f::size; ++i ) {
            entity->v.absmin[i] = entity->v.origin[i] + entity->v.mins[i];
            entity->v.absmax[i] = entity->v.origin[i] + entity->v.maxs[i];
        }
        return ResultCodesEnum::QCVM_OK;
    }

    auto stateFromEdict( const edict_t* entity ) const -> PlayerStateSct {
        auto state = PlayerStateSct{};
        state._origin = algebra::vector3f{ entity->v.origin };
        state._velocity = algebra::vector3f{ entity->v.velocity };
        state._viewAngles = algebra::vector3f{ entity->v.v_angle };
        const auto flags = static_cast<int32_t>( entity->v.flags );
        state._onground = ( flags & d_flOnground ) != 0;
        state._jumpReleased = ( flags & d_flJumpReleased ) != 0;
        return state;
    }

    auto writeClientThinkState( edict_t* entity, const PlayerStateSct& state ) -> void {
        for ( size_t i{}; i < algebra::vector3f::size; ++i ) {
            entity->v.velocity[i] = state._velocity[i];
            entity->v.v_angle[i] = state._viewAngles[i];
        }
    }

    auto writePhysicsState( edict_t* entity, const PlayerStateSct& state ) -> void {
        for ( size_t i{}; i < algebra::vector3f::size; ++i ) {
            entity->v.origin[i] = state._origin[i];
            entity->v.velocity[i] = state._velocity[i];
        }

        auto flags = static_cast<int32_t>( entity->v.flags );
        flags &= ~( d_flOnground | d_flJumpReleased );
        if ( state._onground ) {
            flags |= d_flOnground;
        }
        if ( state._jumpReleased ) {
            flags |= d_flJumpReleased;
        }
        entity->v.flags = static_cast<float>( flags );
    }

    auto runGlobal( func_t function ) -> ResultCodesEnum {
        if ( function <= 0 ) {
            return ResultCodesEnum::QCVM_INVALID_FUNCTION;
        }
        return _vm.run( static_cast<uint32_t>( function ) );
    }

    auto runThink( int32_t entityNumber, float dt ) -> std::expected<bool, ResultCodesEnum> {
        auto* entity = edict( entityNumber );
        auto thinkTime = entity->v.nextthink;
        if ( thinkTime <= 0.0f || thinkTime > _time + dt ) {
            return true;
        }
        if ( thinkTime < _time ) {
            thinkTime = _time;
        }
        if ( entity->v.think == 0 ) {
            return std::unexpected( ResultCodesEnum::QCVM_INVALID_FUNCTION );
        }

        entity->oldthinktime = thinkTime;
        entity->oldframe = entity->v.frame;
        entity->v.nextthink = 0.0f;
        _vm._globalsTyped->time = thinkTime;
        _vm._globalsTyped->self = entityNumber;
        _vm._globalsTyped->other = d_worldEntity;

        const auto result = _vm.run( static_cast<uint32_t>( entity->v.think ) );
        if ( result != ResultCodesEnum::QCVM_OK ) {
            return std::unexpected( result );
        }
        return !entity->free;
    }

    auto findStringOffset( std::string_view name ) const -> std::optional<int32_t> {
        for ( size_t offset{}; offset < _vm._lenStrings; ++offset ) {
            if ( offset > 0 && _vm._strings[offset - 1] != '\0' ) {
                continue;
            }

            const auto* candidate = _vm._strings + offset;
            const auto* tableEnd = _vm._strings + _vm._lenStrings;
            const auto* terminator = std::find( candidate, tableEnd, '\0' );
            if ( terminator == tableEnd ) {
                return std::nullopt;
            }
            const auto length = static_cast<size_t>( terminator - candidate );
            if ( name == std::string_view{ candidate, length } ) {
                return static_cast<int32_t>( offset );
            }
        }
        return std::nullopt;
    }

    auto registerCvars() -> void {
        EngControl::create( "skill", "1" );
        EngControl::create( "deathmatch", "0" );
        EngControl::create( "coop", "0" );
        EngControl::create( "teamplay", "0" );
        EngControl::create( "timelimit", "0" );
        EngControl::create( "fraglimit", "0" );
        EngControl::create( "pausable", "1" );
        EngControl::create( "samelevel", "0" );
        EngControl::create( "noexit", "0" );
        EngControl::cvar()->set( "deathmatch", "0" );
        EngControl::cvar()->set( "coop", "0" );
    }

    auto copySpawnParmsToGlobals() -> void {
        for ( size_t i{}; i < d_spawnParmCount; ++i ) {
            ( &_vm._globalsTyped->parm1 )[i] = _spawnParms[i];
        }
    }

    auto precacheName( std::vector<std::string>& table, std::string_view name ) -> ResultCodesEnum {
        if ( name.empty() || name.front() <= ' ' ) {
            log::error( "qc: empty precache name" );
            return ResultCodesEnum::QCVM_ARGUMENT_OUT_OF_RANGE;
        }

        const auto found = std::find_if( table.begin(), table.end(),
                                         [name]( const std::string& candidate ) -> bool { return candidate == name; } );
        if ( found != table.end() ) {
            return ResultCodesEnum::QCVM_OK;
        }
        if ( table.size() >= d_precacheCapacity ) {
            log::error( "qc: precache table capacity exhausted for {}", name );
            return ResultCodesEnum::QCVM_UNKNOWN_ERROR;
        }

        table.emplace_back( name );
        return ResultCodesEnum::QCVM_OK;
    }

    std::vector<std::byte> _progsBytes{};
    std::array<char, d_tempStringSize> _tempStrings{};
    std::unique_ptr<std::max_align_t[]> _entityStorage{};

    size_t _entityStride{};
    size_t _entityFieldOffset{};
    size_t _activeEntityCount{};

    QCVM _vm{};

    HullSct _worldHull{};

    float _time{ 1.0f };
    float _frameTime{};

    sproto::UserCmdSct _currentCmd{};

    std::array<float, d_spawnParmCount> _spawnParms{};
    std::vector<std::string> _modelPrecaches{};
    std::vector<std::string> _soundPrecaches{};
    std::array<std::string, d_lightStyleCount> _lightStyles{};

    std::mt19937 _rng{ std::random_device{}() };

    bool _playerSpawned{};
    bool _initialized{};

    int32_t _worldspawnString{};
    int32_t _spawnMarkerString{};
    int32_t _playerString{};
};

auto qcGameStateCallback( QCVM* vm, float frame, int32_t think, void* user ) -> ResultCodesEnum {
    auto* game = static_cast<QCGame*>( user );
    if ( game == nullptr || vm == nullptr ) {
        return ResultCodesEnum::QCVM_NULL_POINTER;
    }
    return game->setState( vm->_globalsTyped->self, frame, think );
}

}  // namespace tire
