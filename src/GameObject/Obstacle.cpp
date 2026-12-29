#include "GameObject/Obstacle.hpp"
#include "Framework/Resources.hpp"
#include "GameObject/Bird.hpp"
#include "GameWorld/GameWorld.hpp"

#include <algorithm>
#include <string_view>

constexpr float MIN_IMPACT_SPEED = 2.0f;
constexpr int POINTS_PER_HP = 10;
constexpr float DAMAGE_PER_IMPULSE = 2.0f;

static BodySpec CreateObstacleBody(const Placement &entry) {
    auto body = entry.type->body;
    body.position = entry.position;
    body.angle = entry.angle;
    return body;
}

Obstacle::Obstacle(GameWorld &world, const Placement &entry)
    : GameObject(world,
                 entry.type->material == BlockMaterial::PIG ? LayerID::PIG : LayerID::STRUCTURE,
                 CreateObstacleBody(entry)),
      m_type(*entry.type), m_health(m_type.health) {}

float Obstacle::CalculateImpactDamage(const Impact &impact, const GameObject *other) const {
    const auto *bird = dynamic_cast<const Bird *>(other);
    const float factor = bird ? bird->DamageFactor(m_type.material) : 1.0f;
    return DAMAGE_PER_IMPULSE * impact.impulse * factor / std::max(1.0f, m_type.defence);
}

void Obstacle::OnImpact(const Impact &impact, const GameObject *other) {
    if (impact.speed < MIN_IMPACT_SPEED)
        return;
    const float before = m_health;
    const auto previousSprite = SelectDamageSprite();
    Damage(CalculateImpactDamage(impact, other));
    if (m_health < before && !IsDead()) {
        const auto &sound =
            previousSprite == SelectDamageSprite() ? m_type.hitSound : m_type.damageSound;
        m_world.Effects().PlaySound(sound, 0.3f);
    }
    m_world.AddScore(static_cast<int>((before - m_health) * POINTS_PER_HP));
}

void Obstacle::Damage(float amount) {
    if (IsDead() || amount <= 0 || m_type.material == BlockMaterial::GROUND ||
        m_type.material == BlockMaterial::DECORATION)
        return;
    m_health = std::max(0.0f, m_health - amount);
    if (IsDead()) {
        m_world.AddScore(m_type.points);
        m_world.Effects().BreakObstacle(m_type.material, Position());
        m_world.Effects().PlaySound(m_type.destroyedSound, IsPig() ? 0.6f : 0.4f);
    }
}

void Obstacle::Update() {
    const auto &bounds = m_world.Level().bounds;
    if (Position().y > bounds.y + bounds.height)
        Damage(m_health);
}

std::string_view Obstacle::SelectDamageSprite() const {
    const float fraction = m_health / m_type.health;
    for (std::size_t i = 0; i < m_type.damagedThresholds.size(); ++i) {
        if (fraction > m_type.damagedThresholds[i])
            return m_type.damagedSprites[i];
    }
    return m_type.sprite;
}

void Obstacle::Draw() const {
    const auto sprite = SelectDamageSprite();
    if (!sprite.empty())
        Resources::Instance().DrawAnchored(sprite, Position(), Angle());
}
