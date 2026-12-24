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

export struct bad_value final : std::runtime_error {
    bad_value(  std::string msg,ErrCode code )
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

}  // namespace tire::exception
