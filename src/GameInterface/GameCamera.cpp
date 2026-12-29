#include "Framework/LevelView.hpp"
#include "GameInterface/GameInterface.hpp"
#include "GameObject/Bird.hpp"

#include <algorithm>
#include <cmath>

namespace {
Vector2 SlingCameraTarget(const LevelData &level) {
    return {level.sling.x + 150.0f, level.ground - 150.0f};
}

Vector2 CastleCameraTarget(const LevelData &level) {
    auto left = level.bounds.x + level.bounds.width;
    auto right = level.bounds.x;
    auto top = level.ground;
    auto bottom = level.bounds.y;
    for (const auto &object : level.objects) {
        if (object.type->material != BlockMaterial::PIG)
            continue;
        left = std::min(left, object.position.x);
        right = std::max(right, object.position.x);
        top = std::min(top, object.position.y);
        bottom = std::max(bottom, object.position.y);
    }
    if (right < left)
        return level.castle;
    return {(left + right) * 0.5f, std::min((top + bottom) * 0.5f, level.ground - 150.0f)};
}
} // namespace

void GameInterface::InitializeCamera(const GameWorldPort &world) {
    const auto &level = world.Level();
    m_viewingCastle = false;
    m_camera = {{SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f}, SlingCameraTarget(level), 0, 1.58f};
    ClampLevelCamera(m_camera, level.bounds);
}

void GameInterface::SwitchCameraTarget(const GameWorldPort &world) {
    const auto &level = world.Level();
    m_viewingCastle = !m_viewingCastle;
    m_camera.target = m_viewingCastle ? CastleCameraTarget(level) : SlingCameraTarget(level);
    ClampLevelCamera(m_camera, level.bounds);
    m_followingBird = false;
    m_returnToSling = false;
}

void GameInterface::UpdateCamera(const GameWorldPort &world) {
    if (m_dragging || m_selectingLevel)
        return;

    const int direction = world.GetKey(KeyCode::RIGHT) - world.GetKey(KeyCode::LEFT);
    const auto wheel = GameManager::Instance().GetMouseWheel();
    if (direction != 0 || wheel != 0) {
        m_followingBird = false;
        m_returnToSling = false;
        m_camera.target.x += direction * 6.0f / m_camera.zoom;
        const auto mouse = world.GetMousePosition();
        const auto before = GetScreenToWorld2D(mouse, m_camera);
        m_camera.zoom = std::clamp(m_camera.zoom * std::pow(1.15f, wheel), 0.84f, 2.95f);
        if (wheel != 0 && CheckCollisionPointRec(mouse, CANVAS)) {
            const auto after = GetScreenToWorld2D(mouse, m_camera);
            m_camera.target.x += before.x - after.x;
            m_camera.target.y += before.y - after.y;
        }
    } else {
        FollowFlyingBird(world);
    }
    ClampLevelCamera(m_camera, world.Level().bounds);
}

void GameInterface::FollowFlyingBird(const GameWorldPort &world) {
    if (world.GetResult() != LevelStatus::ONGOING)
        return;
    const auto bird = world.CurrentBird().lock();
    if (!bird || bird->IsDead())
        return;
    const auto &level = world.Level();
    const auto slingTarget = SlingCameraTarget(level);
    if (m_returnToSling && bird->IsReady()) {
        m_followingBird = false;
        m_returnToSling = false;
        m_viewingCastle = false;
        m_camera.target = slingTarget;
    } else if (m_followingBird && !bird->IsReady()) {
        const auto position = bird->Position();
        const auto targetHeight = std::min(slingTarget.y, position.y + 72.0f);
        m_camera.target.x += (position.x + 75.0f - m_camera.target.x) * 0.12f;
        m_camera.target.y += (targetHeight - m_camera.target.y) * 0.12f;
    }
}
