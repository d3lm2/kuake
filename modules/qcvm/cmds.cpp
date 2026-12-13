module;

#include <cstdint>
#include <cstddef>
#include <tuple>
#include <vector>

export module qcvm : cmds;

import algebra;

import : qcvm;
import : qcvmdef;
import : progs;

namespace tire {

using namespace algebra;

auto G_VECTOR( QCVM* vm, int32_t parm ) -> std::tuple<float&, float&, float&> {
    return { vm->_globals[parm + 0]._f, vm->_globals[parm + 1]._f, vm->_globals[parm + 2]._f };
}

auto G_FLOAT( QCVM* vm, int32_t parm ) -> float& {
    return vm->_globals[parm]._f;
}

auto G_INT( QCVM* vm, int32_t parm ) -> int32_t& {
    return vm->_globals[parm]._i;
}

auto G_EDICT( QCVM* vm, int32_t parm ) -> edict_t* {
    const auto ep = reinterpret_cast<uint8_t*>( vm->_entities );
    return reinterpret_cast<edict_t*>( ep + vm->_globals[parm]._i );
}

auto G_EDICTNUM( QCVM* vm, int32_t parm ) -> int32_t {
    const auto* edict = reinterpret_cast<uint8_t*>( G_EDICT( vm, parm ) );
    const auto* entities = reinterpret_cast<uint8_t*>( vm->_entities );
    const auto entityStride = static_cast<ptrdiff_t>( vm->_header._numEntityFields * sizeof( uint32_t ) );

    return static_cast<int32_t>( ( edict - entities ) / entityStride );
}

auto G_STRING( QCVM* vm, int32_t parm ) -> const char* {
    return vm->stringFromOffset( vm->_globals[parm]._i );
}

auto G_FUNCTION( QCVM* vm, int32_t parm ) -> int32_t {
    return vm->_globals[parm]._i;
}

auto G_VECTORSET( QCVM* vm, int32_t parm, float x, float y, float z ) -> void {
    G_FLOAT( vm, parm + 0 ) = x;
    G_FLOAT( vm, parm + 1 ) = y;
    G_FLOAT( vm, parm + 2 ) = z;
}

/*
==============
PF_noop

Noop builtin.
==============
*/
auto PF_noop( QCVM* vm, void* data ) -> ResultCodesEnum {
    //
    return ResultCodesEnum::QCVM_OK;
}

/*
==============
PF_makevectors

Writes new values for v_forward, v_up, and v_right based on angles
makevectors(vector)
==============
*/
auto PF_makevectors( QCVM* vm, void* data ) -> ResultCodesEnum {
    float x{}, y{}, z{};

    std::tie( x, y, z ) = G_VECTOR( vm, d_ofsParm0 );

    auto [forward, right, up] = angleVectors( vector3f{ x, y, z } );

    for ( size_t i{}; i < vector3f::size; ++i ) {
        vm->_globalsTyped->v_forward[i] = forward[i];
        vm->_globalsTyped->v_right[i] = right[i];
        vm->_globalsTyped->v_up[i] = up[i];
    }

    return ResultCodesEnum::QCVM_OK;
}

// QCVM member func - register builtins.

auto QCVM::registerBuiltins() -> size_t {
    _builtins.push_back( QCVMBuiltinSct{ "makevectors", PF_makevectors, nullptr } );

    return _builtins.size();
}

};  // namespace tire
