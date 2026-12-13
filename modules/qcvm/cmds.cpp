module;

#include <cstdint>
#include <cstddef>
#include <tuple>

export module qcvm : cmds;

import algebra;

import : qcvm;
import : qcvmdef;

namespace tire {

auto G_VECTOR( QCVM* vm, int32_t parm, float* x, float* y, float* z ) -> void {
    if ( x ) {
        *x = vm->_globals[parm + 0]._f;
    }

    if ( y ) {
        *y = vm->_globals[parm + 1]._f;
    }

    if ( z ) {
        *z = vm->_globals[parm + 2]._f;
    }
}

auto PF_makevectors( QCVM* vm, void* data ) -> void {
    auto v = algebra::vector3f{};

    G_VECTOR( vm, d_ofsParm0, &v[0], &v[1], &v[2] );

    auto [forward, right, up] = algebra::angleVectors( v );

    for ( size_t i{}; i < algebra::vector3f::size; ++i ) {
        vm->_globalsTyped->v_forward[i] = forward[i];
        vm->_globalsTyped->v_right[i] = right[i];
        vm->_globalsTyped->v_up[i] = up[i];
    }
}

};  // namespace tire
