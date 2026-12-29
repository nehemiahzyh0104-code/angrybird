#include "Framework/LevelView.hpp"
#include "GameInterface/GameInterface.hpp"

#include <algorithm>
#include <cmath>

void GameInterface::InitializeCamera(const GameWorldPort &world) {
    const auto &level = world.Level();
    m_camera = {{SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f},
                {level.sling.x + 150, level.ground - 150},
                0,
                1.58f};
    ClampLevelCamera(m_camera, level.bounds);
}

void GameInterface::SwitchCameraTarget(const GameWorldPort &world) {
    const auto &level = world.Level();
    const float middle = (level.sling.x + level.castle.x) / 2;
    m_camera.target.x = m_camera.target.x < middle ? level.castle.x : level.sling.x + 150;
}

void GameInterface::UpdateCamera(const GameWorldPort &world) {
    FollowFlyingBird(world);
    const int direction = world.GetKey(KeyCode::RIGHT) - world.GetKey(KeyCode::LEFT);
    m_camera.target.x += direction * 6.0f / m_camera.zoom;
    m_camera.zoom = std::clamp(
        m_camera.zoom * std::pow(1.15f, GameManager::Instance().GetMouseWheel()), 0.84f, 2.95f);
    ClampLevelCamera(m_camera, world.Level().bounds);
}

void GameInterface::FollowFlyingBird(const GameWorldPort &) {}
