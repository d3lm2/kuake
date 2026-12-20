module;

export module graph : spritedrawable;

import : leaf;
import : visitor;

namespace tire {

// ============================================================================
// ============================== SpriteDrawable ==============================
// ============================================================================

// NOLINTNEXTLINE(cppcoreguidelines-virtual-class-destructor)
export struct SpriteDrawable final : public Leaf {
public:
    SpriteDrawable() = default;

    SpriteDrawable( const SpriteDrawable& other ) = delete;
    SpriteDrawable( SpriteDrawable&& other ) = delete;

    auto operator=( const SpriteDrawable& other ) -> SpriteDrawable& = delete;
    auto operator=( SpriteDrawable&& other ) -> SpriteDrawable& = delete;

    ~SpriteDrawable() override = default;

    auto accept( Visitor& visitor ) -> void override {
        //
        visitor.apply( static_cast<Leaf&>( *this ) );
    }
};

}  // namespace tire
