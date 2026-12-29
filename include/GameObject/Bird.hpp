#pragma once

#include "Framework/LevelData.hpp"
#include "GameObject/GameObject.hpp"
#include "GameWorld/ActionResult.hpp"

class Bird final : public GameObject {
public:
    Bird(GameWorld &world, BirdKind kind, const ObjectType &type);
    ActionResult Launch(Vector2 velocity);
    ActionResult TryUseAbility();
    void OnImpact(const Impact &, const GameObject *) override;
    void Update() override;
    bool IsDead() const override { return m_state == State::Done; }
    bool IsReady() const { return m_state == State::Ready; }
    BirdKind Kind() const { return m_kind; }
    float DamageFactor(BlockMaterial material) const {
        return m_type.damageFactors[static_cast<std::size_t>(material)];
    }
    void Draw() const override;

private:
    std::string_view SelectSprite() const;
    void Accelerate();
    void Split();
    void SpawnSplitBird(float angle);
    void Explode();
    void ApplyBlastToObstacle(BodyId body, Vector2 center);
    void UpdateRestTimers();
    bool IsClearOfObstacles() const;
    bool IsOutOfBounds() const;

    enum class State { Ready, Flying, Hit, Done };
    BirdKind m_kind;
    const ObjectType &m_type;
    State m_state = State::Ready;
    bool m_usedAbility = false;
    int m_fuseTicks = 0;
    int m_age = 0;
    int m_slowRollingTicks = 0;
    int m_stillTicks = 0;
};
