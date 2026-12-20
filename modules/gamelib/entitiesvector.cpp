module;

#include <cstddef>
#include <cstring>

export module gamelib : entitiesvector;

import : progs;

namespace tire {

// ============================================================================
// ============== EntitiesVector ============================================
// ============================================================================

export template <typename T, size_t N>
struct EntitiesVector final {
public:
    using entity_type = T;

    EntitiesVector( size_t numEntityFields )
        : _entityFieldOffset{ offsetof( entity_type, v ) }
        , _entityCapacity{ N } {
        //
        // NOTE: Calculate edict_t struct layout form progs.dat. Simplify it!
        //
        // Byte size of all entity fields declared in progs.dat.
        const auto fieldSize = numEntityFields * 4;

        // Stride before alignment: edict header plus entity fields.
        const auto unalignedStride = _entityFieldOffset + fieldSize;
        const auto alignment = alignof( entity_type );

        _entityStride = ( ( unalignedStride + alignment - 1 ) / alignment ) * alignment;

        const auto maxAlignSize = sizeof( std::max_align_t );
        const auto storageSize = _entityCapacity * _entityStride;

        // Max-aligned allocation units covering the whole storage.
        const auto storageUnits = ( storageSize + maxAlignSize - 1 ) / maxAlignSize;

        _entityStorage = new std::byte[storageUnits * maxAlignSize];

        std::memset( _entityStorage, 0, storageUnits * maxAlignSize );
    }

    EntitiesVector( const EntitiesVector& rhs ) = delete;
    EntitiesVector( EntitiesVector&& rhs ) = delete;

    auto operator=( const EntitiesVector& rhs ) -> EntitiesVector& = delete;
    auto operator=( EntitiesVector&& rhs ) -> EntitiesVector& = delete;

    ~EntitiesVector() {
        //
        delete[] _entityStorage;
    }

    [[nodiscard]]
    auto entityCapacity() const -> size_t {
        //
        return _entityCapacity;
    }

    [[nodiscard]]
    auto storageSize() const -> size_t {
        //
        return _entityCapacity * _entityStride;
    }

    [[nodiscard]]
    auto entityStride() const -> size_t {
        //
        return _entityStride;
    }

    [[nodiscard]]
    auto entityFieldOffset() const -> size_t {
        //
        return _entityFieldOffset;
    }

    [[nodiscard]]
    auto activeEntityCount() const -> size_t {
        //
        return _activeEntityCount;
    }

    auto setActiveEntityCount( size_t activeEntityCount ) -> void {
        //
        _activeEntityCount = activeEntityCount;
    }

    auto entityStorage() -> std::byte* {
        //
        return _entityStorage;
    }

    [[nodiscard]]
    auto entityStorage() const -> const std::byte* {
        //
        return _entityStorage;
    }

    auto entityBytes( size_t entityIndex ) -> std::byte* {
        //
        return _entityStorage + entityIndex * _entityStride;
    }

    [[nodiscard]]
    auto entityBytes( size_t entityIndex ) const -> const std::byte* {
        //
        return _entityStorage + entityIndex * _entityStride;
    }

    auto entity( size_t entityIndex ) -> entity_type* {
        //
        return reinterpret_cast<entity_type*>( _entityStorage + entityIndex * _entityStride );
    }

    [[nodiscard]]
    auto entity( size_t entityIndex ) const -> const entity_type* {
        //
        return reinterpret_cast<const entity_type*>( _entityStorage + entityIndex * _entityStride );
    }

private:
    std::byte* _entityStorage{};

    size_t _entityStride{};
    size_t _entityFieldOffset{};
    size_t _entityCapacity{};
    size_t _activeEntityCount{};
};

}  // namespace tire
