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

void PF_makevectors( QCVM* vm, void* data ) {
    auto v = algebra::vector3f{};
    G_VECTOR( vm, d_ofsParm0, &v[0], &v[1], &v[2] );

    auto [forward, right, up] = algebra::angleVectors( v );

    vm->_globalsTyped->v_forward = { forward[0], forward[1], forward[2] };
    vm->_globalsTyped->v_right = { right[0], right[1], right[2] };
    vm->_globalsTyped->v_up = { up[0], up[1], up[2] };
}

};  // namespace tire
