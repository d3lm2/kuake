module;

#include <cmath>
#include <cstdint>

export module gamelib : move;

import protocol;
import algebra;
import : phys;

namespace tire {

using namespace algebra;

export auto playerClientThink( PlayerStateSct& state, const sproto::UserCmdSct& cmd, float dt ) -> void {
    state._viewAngles = cmd._viewAngles;

    const auto wish = playerWishVelocity( state, cmd );

    auto wishSpeed = std::hypot( wish[0], wish[1] );
    auto wishDir = vector3f{};

    if ( wishSpeed > 0.0f ) {
        const auto invWishSpeed = 1.0f / wishSpeed;
        wishDir[0] = wish[0] * invWishSpeed;
        wishDir[1] = wish[1] * invWishSpeed;
    }

    if ( wishSpeed > sproto::d_maxSpeed ) {
        wishSpeed = sproto::d_maxSpeed;
    }

    if ( state._onground ) {
        playerApplyFriction( state, dt );
        playerAccelerate( state, wishDir, wishSpeed, dt );
    } else {
        playerAirAccelerate( state, wishDir, wishSpeed, dt );
    }
}

}  // namespace tire
