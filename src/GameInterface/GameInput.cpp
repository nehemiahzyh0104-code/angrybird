#include "GameInterface/GameInterface.hpp"
#include "GameObject/Bird.hpp"

void GameInterface::Initialize(const GameWorldPort &world) {
    m_dragging = false;
    m_lastCheck = 0;
    InitializeCamera(world);
}

void GameInterface::Update(GameWorldPort &world) {
    HandleKeyboardInput(world);
    UpdateCamera(world);
    HandleMouseInput(world);
}

void GameInterface::HandleKeyboardInput(GameWorldPort &world) {
    if (world.GetKeyDown(KeyCode::ESCAPE))
        GameManager::Instance().RequestExit();
    if (world.GetKeyDown(KeyCode::F1)) {
        m_lastCheck = 1;
        SwitchCameraTarget(world);
    }
    if (world.GetKeyDown(KeyCode::F2) && world.WeakenPigs())
        m_lastCheck = 2;
    if (world.GetKeyDown(KeyCode::F3) && world.KeepOneBird())
        m_lastCheck = 3;
    if (world.GetKeyDown(KeyCode::F4) && world.CycleReadyBird(m_dragging))
        m_lastCheck = 4;
    if (world.GetKeyDown(KeyCode::RESTART))
        world.RequestRestart();
}

void GameInterface::HandleMouseInput(GameWorldPort &world) {
    if (HandleLevelSelection(world) || HandleResultInput(world))
        return;
    if (world.GetResult() != LevelStatus::ONGOING)
        return;
    if (world.GetKeyDown(KeyCode::MOUSE_LEFT))
        HandleBirdClick(world);
    if (m_dragging && world.GetKey(KeyCode::MOUSE_LEFT))
        UpdateBirdDrag(world);
    if (m_dragging && world.GetKeyUp(KeyCode::MOUSE_LEFT))
        ReleaseBird(world);
}

bool GameInterface::HandleLevelSelection(GameWorldPort &) { return false; }

bool GameInterface::HandleResultInput(GameWorldPort &) { return false; }

void GameInterface::HandleBirdClick(GameWorldPort &world) {
    const auto bird = world.CurrentBird().lock();
    if (!bird)
        return;
    if (bird->IsReady())
        BeginBirdDrag(world);
    else
        world.TryUseAbility();
}

void GameInterface::BeginBirdDrag(GameWorldPort &) {}

void GameInterface::UpdateBirdDrag(GameWorldPort &) {}

void GameInterface::ReleaseBird(GameWorldPort &) {}

Vector2 GameInterface::CalculateLaunchVelocity(const GameWorldPort &) const { return {}; }
