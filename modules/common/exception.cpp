module;

#include <stdexcept>
#include <string>

export module common : exception;

namespace tire::exception {

export struct bad_quake_resource final : std::runtime_error {
    bad_quake_resource( std::string msg )
        : std::runtime_error{ msg } {
        //
    }
};

export struct bad_network final : std::runtime_error {
    bad_network( std::string msg )
        : std::runtime_error{ msg } {
        //
    }
};

export struct bad_render final : std::runtime_error {
    bad_render( std::string msg )
        : std::runtime_error{ msg } {
        //
    }
};

export struct bad_value final : std::runtime_error {
    bad_value( std::string msg )
        : std::runtime_error{ msg } {
        //
    }
};

}  // namespace tire::exception
