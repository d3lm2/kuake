module;

#include <cstdint>
#include <cstddef>

export module qcvm : cmds;

import algebra;

import : qcvm;
import : qcvmdef;

namespace tire {

// auto G_VECTOR( QCVM* vm, size_t o, algebra::vector3f& v ) -> void {

//     return algebra::vector3f{ &vm->_globalvars[o] };
// }

auto getArgumentVector( QCVM* vm, int32_t parm, float* x, float* y, float* z ) -> void {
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

void PF_makevectors( QCVM* qcvm, void* data ) {
    auto v = algebra::vector3f{};
    getArgumentVector( qcvm, d_ofsParm0, &v[0], &v[1], &v[2] );

    auto [forward, right, up] = algebra::angleVectors( v );

    // algebra::angleVectors( G_VECTOR( d_ofsParm0 ), pr_global_struct->v_forward, pr_global_struct->v_right,
    //                       pr_global_struct->v_up );
}

};  // namespace tire
