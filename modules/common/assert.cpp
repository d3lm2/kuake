module;

#include <string>

export module common : assert;

import : exception;

namespace tire {

export auto assertAndThrow( bool condition, std::string msg, exception::ErrCode code = exception::ErrCode::UNDEIFNED )
    -> void {
    //

    if ( !condition ) {
        throw exception::bad_value{ std::move( msg ), code };
    }
}

}  // namespace tire
