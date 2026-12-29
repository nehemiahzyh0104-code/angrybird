#pragma once

#include "Framework/LevelData.hpp"
#include "GameObject/GameObject.hpp"

#include <string_view>

class Obstacle final : public GameObject {
public:
    Obstacle(GameWorld &world, const Placement &entry);
    void OnImpact(const Impact &impact, const GameObject *other) override;
    void Damage(float amount);
    void Update() override;
    bool IsDead() const override { return m_health <= 0; }
    void Draw() const override;

    bool IsPig() const { return m_type.material == BlockMaterial::PIG; }
    float Health() const { return m_health; }

private:
    float CalculateImpactDamage(const Impact &impact, const GameObject *other) const;
    std::string_view SelectDamageSprite() const;

    const ObjectType &m_type;
    float m_health;
};
