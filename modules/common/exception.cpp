module;

#include <stdexcept>
#include <string>

export module common : exception;

namespace tire::exception {

export enum class ErrCode {
    //
    UNDEIFNED,
    COMMON,
    RENDER,
    NETWORK,
    RESOURCE
};

export struct fatal final : std::runtime_error {
    fatal( std::string msg )
        : std::runtime_error{ msg } {
        //
    }
};

export struct bad_value final : std::runtime_error {
    bad_value( std::string msg, ErrCode code )
        : std::runtime_error{ msg }
        , _code{ code } {
        //
    }

    [[nodiscard]]
    auto code() const noexcept -> ErrCode {
        //
        return _code;
    }

private:
    ErrCode _code{ ErrCode::UNDEIFNED };
};

export auto require( bool condition, std::string msg, exception::ErrCode code = exception::ErrCode::UNDEIFNED )
    -> void {
    //

    if ( !condition ) {
        throw exception::bad_value{ std::move( msg ), code };
    }
}

export auto assert( bool condition, std::string msg ) -> void {
    //

    if ( !condition ) {
        throw exception::fatal{ std::move( msg ) };
    }
}

}  // namespace tire::exception
