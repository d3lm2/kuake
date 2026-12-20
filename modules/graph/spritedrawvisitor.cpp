module;

export module graph : spritedrawvisitor;

import : visitor;

namespace tire {

// ============================================================================
// ============================ SpriteDrawVisitor =============================
// ============================================================================

export struct SpriteDrawVisitor final : public Visitor {
public:
    SpriteDrawVisitor() = default;

    SpriteDrawVisitor( const SpriteDrawVisitor& other ) = delete;
    SpriteDrawVisitor( SpriteDrawVisitor&& other ) = delete;

    auto operator=( const SpriteDrawVisitor& other ) -> SpriteDrawVisitor& = delete;
    auto operator=( SpriteDrawVisitor&& other ) -> SpriteDrawVisitor& = delete;

    ~SpriteDrawVisitor() override = default;
};

}  // namespace tire
