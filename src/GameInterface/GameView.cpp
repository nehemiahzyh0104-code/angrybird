#include "Framework/LevelView.hpp"
#include "Framework/Resources.hpp"
#include "GameInterface/GameInterface.hpp"

void GameInterface::DrawBackground(const GameWorldPort &world) const {
    DrawLevelBackdrop(world.Level(), m_camera);
    DrawWaitingBirds(world);
    DrawSlingshotBack(world);
}

void GameInterface::DrawWaitingBirds(const GameWorldPort &world) const {
    const auto &birds = world.WaitingBirds();
    for (std::size_t index = 0; index < birds.size(); ++index) {
        const auto &type = world.BirdType(birds[index]);
        Resources::Instance().DrawAnchored(type.sprite, world.Level().birdStarts[index + 1]);
    }
}

void GameInterface::DrawSlingshotBack(const GameWorldPort &world) const {
    Resources::Instance().DrawAnchored("SLING_SHOT_01_BACK", world.Level().sling);
}

void GameInterface::DrawForeground(const GameWorldPort &world) const {
    BeginMode2D(m_camera);
    DrawSlingshotFront(world);
    if (m_dragging)
        DrawTrajectory(world);
    EndMode2D();
    DrawGameInformation(world);
    if (world.GetResult() != LevelStatus::ONGOING)
        DrawLevelResult(world);
    DrawLevelSelection(world);
}

void GameInterface::DrawSlingshotFront(const GameWorldPort &world) const {
    Resources::Instance().DrawAnchored("SLING_SHOT_01_FRONT", world.Level().sling);
}

void GameInterface::DrawTrajectory(const GameWorldPort &) const {}

void GameInterface::DrawLevelSelection(const GameWorldPort &) const {}

void GameInterface::DrawLevelResult(const GameWorldPort &) const {}

void GameInterface::DrawGameInformation(const GameWorldPort &world) const {
    DrawRectangle(0, 0, SCREEN_WIDTH, 78, Fade({35, 35, 26, 255}, 0.82f));
    DrawText(TextFormat("CS100 HW7  |  ANGRY BIRDS STARTER  |  %s", world.Level().title.c_str()),
             21, 12, 25, RAYWHITE);
    DrawText("Arrow keys to pan  /  Scroll to zoom  /  F1 to view the pigs  /  Esc to exit", 22, 46,
             17, RAYWHITE);
    if (m_lastCheck != 0)
        DrawText(TextFormat("F%d", m_lastCheck), SCREEN_WIDTH - 65, 15, 26, GOLD);
}
