module;

#include <cstddef>
#include <cstring>
#include <optional>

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

    [[nodiscard]]
    auto firstEmptySlot() const -> std::optional<size_t> {
        for ( size_t entityIndex{}; entityIndex < _entityCapacity; ++entityIndex ) {
            if ( entityAt( entityIndex )->free ) {
                return entityIndex;
            }
        }

        return std::nullopt;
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

    auto bytesAt( size_t entityIndex ) -> std::byte* {
        //
        return _entityStorage + entityIndex * _entityStride;
    }

    [[nodiscard]]
    auto bytesAt( size_t entityIndex ) const -> const std::byte* {
        //
        return _entityStorage + entityIndex * _entityStride;
    }

    auto entityAt( size_t entityIndex ) -> entity_type* {
        //
        return reinterpret_cast<entity_type*>( _entityStorage + entityIndex * _entityStride );
    }

    [[nodiscard]]
    auto entityAt( size_t entityIndex ) const -> const entity_type* {
        //
        return reinterpret_cast<const entity_type*>( _entityStorage + entityIndex * _entityStride );
    }

    auto zeroSlot( size_t entityIndex ) -> void {
        if ( entityIndex >= _entityCapacity ) {
            return;
        }

        std::memset( bytesAt( entityIndex ), 0, _entityStride );
    }

    auto disableSlot( size_t entityIndex ) -> void {
        if ( entityIndex >= _entityCapacity ) {
            return;
        }

        auto en = entityAt( entityIndex );

        en->free = true;
    }

    auto operator[]( size_t entityIndex ) -> entity_type* {
        //
        return entityAt( entityIndex );
    }

    [[nodiscard]]
    auto operator[]( size_t entityIndex ) const -> const entity_type* {
        //
        return entityAt( entityIndex );
    }

    auto insert( size_t at, entity_type entity ) -> void {
        if ( _activeEntityCount >= _entityCapacity || at > _activeEntityCount ) {
            return;
        }

        std::memmove( bytesAt( at + 1 ), bytesAt( at ), ( _activeEntityCount - at ) * _entityStride );

        auto* const inserted = bytesAt( at );
        std::memcpy( inserted, &entity, sizeof( entity_type ) );
        std::memset( inserted + sizeof( entity_type ), 0, _entityStride - sizeof( entity_type ) );
        entityAt( at )->free = false;

        ++_activeEntityCount;
    }

    auto push_back( entity_type entity ) -> void {
        //
        insert( _activeEntityCount, entity );
    }

private:
    // Max-aligned raw storage for all entity slots.
    std::byte* _entityStorage{};

    // Byte distance between consecutive entity
    // slots, including dynamic fields and padding.
    size_t _entityStride{};

    // Byte offset of the entity
    // fields within each storage slot.
    size_t _entityFieldOffset{};

    // Total entity slots.
    size_t _entityCapacity{};

    // Number of entity slots currently
    // considered active.
    size_t _activeEntityCount{};
};

}  // namespace tire
