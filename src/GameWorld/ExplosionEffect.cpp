#include "GameWorld/ExplosionEffect.hpp"
#include "Framework/Resources.hpp"

#include <array>

constexpr int FLASH_DURATION = SecondsToTicks(0.25f);
constexpr int SMOKE_DURATION = SecondsToTicks(0.3f);
constexpr std::array SMOKE_FRAMES{"EXPLOSION_CLOUD_1", "EXPLOSION_CLOUD_2", "EXPLOSION_CLOUD_3",
                                  "EXPLOSION_CLOUD_4", "EXPLOSION_CLOUD_5", "EXPLOSION_CLOUD_6"};

void ExplosionEffect::Start(Vector2 center, float radius) {
    m_center = center;
    m_radius = radius;
    m_age = 0;
}

void ExplosionEffect::Update() {
    if (m_radius > 0 && ++m_age >= SMOKE_DURATION)
        m_radius = 0;
}

void ExplosionEffect::Draw(Camera2D camera) const {
    if (m_radius <= 0)
        return;
    BeginMode2D(camera);
    DrawSmoke();
    if (m_age < FLASH_DURATION)
        DrawFlash();
    EndMode2D();
}

void ExplosionEffect::DrawFlash() const {
    const float progress = static_cast<float>(m_age) / FLASH_DURATION;
    const float diameter = m_radius * 1.5f * (1 - progress);
    Resources::Instance().Draw("EXPLOSION", m_center, {diameter, diameter}, 90 * progress,
                               Fade(WHITE, 1 - progress * progress));
}

void ExplosionEffect::DrawSmoke() const {
    const auto frame = SMOKE_FRAMES[m_age * SMOKE_FRAMES.size() / SMOKE_DURATION];
    const float progress = static_cast<float>(m_age) / SMOKE_DURATION;
    const float diameter = m_radius * (0.5f + 1.5f * progress);
    Resources::Instance().Draw(frame, m_center, {diameter, diameter}, -20 * progress,
                               Fade(WHITE, 1 - progress * progress));
}
