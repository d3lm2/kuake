module;

#include <utility>
#include <string>
#include <cstdint>

export module common : endpoint;

namespace tire {

/* 
    Local endpoint definition place
*/

// NOLINTNEXTLINE(bugprone-throwing-static-initialization)
export std::pair<std::string, uint16_t> d_localEndpoint = std::make_pair( "128.0.0.1", 45454 );

}  // namespace tire
