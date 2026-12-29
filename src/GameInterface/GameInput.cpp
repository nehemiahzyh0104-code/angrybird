#include "GameInterface/GameInterface.hpp"
#include "GameObject/Bird.hpp"

#include <algorithm>
#include <raymath.h>

namespace {
constexpr float MAX_PULL = 108.0f;
constexpr float MIN_PULL = 8.0f;
constexpr float LAUNCH_RATE = 8.4f;
constexpr float MIN_LAUNCH_SPEED = MIN_PULL * LAUNCH_RATE / PIXELS_PER_METRE;
} // namespace

void GameInterface::Initialize(const GameWorldPort &world) {
    m_dragging = false;
    m_selectingLevel = false;
    m_followingBird = false;
    m_returnToSling = false;
    m_lastCheck = 0;
    InitializeCamera(world);
}

void GameInterface::Update(GameWorldPort &world) {
    if (HandleKeyboardInput(world))
        return;
    UpdateCamera(world);
    HandleMouseInput(world);
}

bool GameInterface::HandleKeyboardInput(GameWorldPort &world) {
    if (world.GetKeyDown(KeyCode::ESCAPE)) {
        if (m_selectingLevel)
            m_selectingLevel = false;
        else if (m_dragging)
            CancelBirdDrag(world);
        else
            GameManager::Instance().RequestExit();
        return true;
    }
    if (world.GetKeyDown(KeyCode::RESTART)) {
        CancelBirdDrag(world);
        world.RequestRestart();
        return true;
    }
    if (m_selectingLevel)
        return false;
    if (!m_dragging && world.GetKeyDown(KeyCode::F1)) {
        m_lastCheck = 1;
        SwitchCameraTarget(world);
    }
    if (world.GetKeyDown(KeyCode::F2) && world.WeakenPigs())
        m_lastCheck = 2;
    if (world.GetKeyDown(KeyCode::F3) && world.KeepOneBird())
        m_lastCheck = 3;
    if (world.GetKeyDown(KeyCode::F4) && world.CycleReadyBird(m_dragging))
        m_lastCheck = 4;
    return false;
}

void GameInterface::HandleMouseInput(GameWorldPort &world) {
    if (world.GetResult() != LevelStatus::ONGOING)
        m_dragging = false;
    if (HandleLevelSelection(world) || HandleResultInput(world))
        return;

    if (m_dragging) {
        if (world.GetKeyUp(KeyCode::MOUSE_LEFT) || !world.GetKey(KeyCode::MOUSE_LEFT))
            ReleaseBird(world);
        else
            UpdateBirdDrag(world);
        return;
    }

    if (!world.GetKeyDown(KeyCode::MOUSE_LEFT))
        return;
    const auto mouse = world.GetMousePosition();
    if (CheckCollisionPointRec(mouse, CAMERA_BUTTON)) {
        SwitchCameraTarget(world);
        return;
    }
    if (CheckCollisionPointRec(mouse, CANVAS) && mouse.y >= 76)
        HandleBirdClick(world);
}

bool GameInterface::HandleLevelSelection(GameWorldPort &world) {
    const auto mouse = world.GetMousePosition();
    const bool clicked = world.GetKeyDown(KeyCode::MOUSE_LEFT);
    if (!m_selectingLevel) {
        if (!m_dragging && clicked && CheckCollisionPointRec(mouse, LEVELS_BUTTON)) {
            m_selectingLevel = true;
            return true;
        }
        return false;
    }

    if (clicked) {
        if (CheckCollisionPointRec(mouse, CLOSE_LEVELS_BUTTON))
            m_selectingLevel = false;
        else {
            const auto &levels = world.AvailableLevels();
            for (std::size_t index = 0; index < levels.size(); ++index) {
                if (CheckCollisionPointRec(mouse, LevelButton(index))) {
                    if (world.RequestOpen(levels[index]))
                        m_selectingLevel = false;
                    break;
                }
            }
        }
    }
    return true;
}

bool GameInterface::HandleResultInput(GameWorldPort &world) {
    const auto mouse = world.GetMousePosition();
    const bool clicked = world.GetKeyDown(KeyCode::MOUSE_LEFT);
    if (!m_dragging && clicked && CheckCollisionPointRec(mouse, RESTART_BUTTON)) {
        world.RequestRestart();
        return true;
    }
    if (world.GetResult() == LevelStatus::ONGOING)
        return false;
    if (clicked && CheckCollisionPointRec(mouse, RETRY_BUTTON))
        world.RequestRestart();
    if (clicked && CheckCollisionPointRec(mouse, RESULT_LEVELS_BUTTON))
        m_selectingLevel = true;
    return true;
}

void GameInterface::HandleBirdClick(GameWorldPort &world) {
    const auto bird = world.CurrentBird().lock();
    if (!bird || bird->IsDead())
        return;
    if (bird->IsReady())
        BeginBirdDrag(world);
    else
        world.TryUseAbility();
}

void GameInterface::BeginBirdDrag(GameWorldPort &world) {
    const auto bird = world.CurrentBird().lock();
    if (!bird || !bird->IsReady())
        return;
    const auto mouse = world.GetMouseWorldPosition();
    const auto radius = std::max(17.0f, world.BirdType(bird->Kind()).body.size.x * 0.65f);
    if (CheckCollisionPointCircle(mouse, bird->Position(), radius)) {
        m_dragOffset = Vector2Subtract(bird->Position(), mouse);
        m_dragging = true;
    }
}

void GameInterface::UpdateBirdDrag(GameWorldPort &world) {
    const auto anchor = world.Level().sling;
    auto pull = Vector2Subtract(Vector2Add(world.GetMouseWorldPosition(), m_dragOffset), anchor);
    const auto distance = Vector2Length(pull);
    if (distance > MAX_PULL)
        pull = Vector2Scale(pull, MAX_PULL / distance);
    if (!world.MoveReadyBird(Vector2Add(anchor, pull)))
        m_dragging = false;
}

void GameInterface::CancelBirdDrag(GameWorldPort &world) {
    if (m_dragging) {
        world.MoveReadyBird(world.Level().sling);
        m_dragging = false;
    }
}

void GameInterface::ReleaseBird(GameWorldPort &world) {
    if (CheckCollisionPointRec(world.GetMousePosition(), CANVAS))
        UpdateBirdDrag(world);
    if (!m_dragging)
        return;

    const auto velocity = CalculateLaunchVelocity(world);
    if (Vector2LengthSqr(velocity) < MIN_LAUNCH_SPEED * MIN_LAUNCH_SPEED) {
        CancelBirdDrag(world);
        return;
    }

    if (world.LaunchBird(velocity)) {
        m_dragging = false;
        m_followingBird = true;
        m_returnToSling = true;
    } else {
        CancelBirdDrag(world);
    }
}

Vector2 GameInterface::CalculateLaunchVelocity(const GameWorldPort &world) const {
    const auto bird = world.CurrentBird().lock();
    if (!bird || !bird->IsReady())
        return {};
    const auto pull = Vector2Subtract(world.Level().sling, bird->Position());
    return Vector2Scale(pull, LAUNCH_RATE / PIXELS_PER_METRE);
}
