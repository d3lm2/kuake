module;

#include <algorithm>
#include <cstddef>
#include <limits>
#include <optional>
#include <string_view>

export module gamelib : tempstrings;

namespace tire {

// ============================================================================
// ============== TempStrings =================================================
// ============================================================================

export struct TempStrings final {
public:
    explicit TempStrings( size_t capacity )
        : _storage{}
        , _capacity{ capacity }
        , _cursor{} {
        //
        // Minimal one byte allocation keeps the index 0 empty string valid.
        const auto allocSize = std::max( capacity, size_t{ 1 } );

        _storage = new char[allocSize]{};

        _cursor = _storage + 1;
    }

    TempStrings( const TempStrings& rhs ) = delete;
    TempStrings( TempStrings&& rhs ) = delete;

    auto operator=( const TempStrings& rhs ) -> TempStrings& = delete;
    auto operator=( TempStrings&& rhs ) -> TempStrings& = delete;

    ~TempStrings() {
        //
        delete[] _storage;
    }

    auto store( std::string_view text ) -> std::optional<int32_t> {
        if ( _capacity <= 1 ) {
            return std::nullopt;
        }

        const auto* end = _storage + _capacity;

        if ( static_cast<size_t>( end - _cursor ) <= text.size() ) {
            _cursor = _storage + 1;
        }

        const auto offset = -1 * static_cast<int32_t>( _cursor - _storage );

        auto* writePtr = _cursor;

        while ( !text.empty() && writePtr < end - 1 ) {
            *writePtr = text.front();
            ++writePtr;
            text.remove_prefix( 1 );
        }

        *writePtr = '\0';
        _cursor = writePtr;

        return offset;
    }

    auto string( int32_t offset ) const -> const char* {
        if ( offset >= 0 ) {
            return _storage;
        }

        if ( offset == std::numeric_limits<int32_t>::min() ) {
            return _storage;
        }

        const auto magnitude = static_cast<size_t>( -offset );
        if ( magnitude >= _capacity ) {
            return _storage;
        }

        return _storage + magnitude;
    }

private:
    char* _storage{};

    size_t _capacity{};

    char* _cursor{};
};

}  // namespace tire
