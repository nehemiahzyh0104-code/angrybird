#include "Framework/LevelView.hpp"
#include "Framework/Resources.hpp"
#include "GameInterface/GameInterface.hpp"
#include "GameObject/Bird.hpp"

#include <array>
#include <cmath>
#include <raymath.h>

namespace {
constexpr Color PANEL{35, 39, 32, 255};
constexpr Color BUTTON{66, 76, 61, 255};
constexpr Color HOVER{90, 107, 77, 255};
constexpr Color ACCENT{255, 211, 116, 255};
constexpr Color MUTED{202, 205, 184, 255};
constexpr Color RUBBER{95, 42, 23, 255};
constexpr Vector2 BACK_FORK{15.0f, -13.0f};
constexpr Vector2 FRONT_FORK{-23.0f, -12.0f};

void DrawCenteredText(const char *text, Rectangle bounds, int size, Color color) {
    DrawText(text, static_cast<int>(bounds.x + (bounds.width - MeasureText(text, size)) / 2),
             static_cast<int>(bounds.y + (bounds.height - size) / 2), size, color);
}

void DrawButton(Rectangle bounds, const char *text, Vector2 mouse, bool selected = false) {
    const auto color = CheckCollisionPointRec(mouse, bounds) ? HOVER : BUTTON;
    DrawRectangleRounded(bounds, 0.24f, 8, color);
    if (selected)
        DrawRectangleRoundedLinesEx(bounds, 0.24f, 8, 2.0f, ACCENT);
    DrawCenteredText(text, bounds, 19, RAYWHITE);
}

void DrawStar(Vector2 center, Color color) {
    std::array<Vector2, 12> points{};
    points.front() = center;
    for (std::size_t index = 0; index < 10; ++index) {
        const auto angle = -PI / 2 - static_cast<float>(index) * PI / 5;
        const auto radius = index % 2 == 0 ? 23.0f : 10.0f;
        points[index + 1] = {center.x + std::cos(angle) * radius,
                             center.y + std::sin(angle) * radius};
    }
    points.back() = points[1];
    DrawTriangleFan(points.data(), static_cast<int>(points.size()), color);
}
} // namespace

Rectangle GameInterface::LevelButton(std::size_t index) {
    return {222.0f + 198.0f * static_cast<float>(index % 3),
            204.0f + 65.0f * static_cast<float>(index / 3), 184.0f, 51.0f};
}

void GameInterface::DrawBackground(const GameWorldPort &world) const {
    DrawLevelBackdrop(world.Level(), m_camera);
    DrawWaitingBirds(world);
    DrawSlingshotBack(world);
}

void GameInterface::DrawWaitingBirds(const GameWorldPort &world) const {
    const auto &birds = world.WaitingBirds();
    const auto &starts = world.Level().birdStarts;
    for (std::size_t index = 0; index < birds.size() && index + 1 < starts.size(); ++index) {
        const auto &type = world.BirdType(birds[index]);
        Resources::Instance().DrawAnchored(type.sprite, starts[index + 1]);
    }
}

void GameInterface::DrawSlingshotBack(const GameWorldPort &world) const {
    const auto anchor = world.Level().sling;
    Resources::Instance().DrawAnchored("SLING_SHOT_01_BACK", anchor);
    const auto bird = world.CurrentBird().lock();
    if (bird && bird->IsReady())
        DrawLineEx(Vector2Add(anchor, BACK_FORK), bird->Position(), 4.0f, RUBBER);
}

void GameInterface::DrawForeground(const GameWorldPort &world) const {
    BeginMode2D(m_camera);
    if (m_dragging)
        DrawTrajectory(world);
    DrawSlingshotFront(world);
    EndMode2D();

    DrawGameInformation(world);
    if (m_selectingLevel)
        DrawLevelSelection(world);
    else if (world.GetResult() != LevelStatus::ONGOING)
        DrawLevelResult(world);
}

void GameInterface::DrawSlingshotFront(const GameWorldPort &world) const {
    const auto anchor = world.Level().sling;
    const auto bird = world.CurrentBird().lock();
    if (bird && bird->IsReady())
        DrawLineEx(bird->Position(), Vector2Add(anchor, FRONT_FORK), 4.0f, RUBBER);
    Resources::Instance().DrawAnchored("SLING_SHOT_01_FRONT", anchor);
}

void GameInterface::DrawTrajectory(const GameWorldPort &world) const {
    const auto bird = world.CurrentBird().lock();
    if (!bird || !bird->IsReady())
        return;
    const auto velocity = CalculateLaunchVelocity(world);
    if (Vector2LengthSqr(velocity) == 0)
        return;
    const auto start = bird->Position();
    const auto gravity = world.Level().gravity;
    for (int index = 1; index <= 16; ++index) {
        const float time = 0.05f * index;
        const Vector2 point{start.x + velocity.x * time * PIXELS_PER_METRE,
                            start.y + (velocity.y * time + 0.5f * gravity * time * time) *
                                          PIXELS_PER_METRE};
        if (point.y >= world.Level().ground)
            break;
        DrawCircleV(point, 2.5f, Fade(RAYWHITE, 1.0f - index * 0.04f));
    }
}

void GameInterface::DrawLevelSelection(const GameWorldPort &world) const {
    const auto &levels = world.AvailableLevels();
    const auto rowCount = (levels.size() + 2) / 3;
    const auto panelHeight = 117.0f + 65.0f * static_cast<float>(rowCount);

    DrawRectangleRec(CANVAS, Fade(BLACK, 0.55f));
    DrawRectangleRounded({198, 118, 628, panelHeight}, 0.10f, 10, PANEL);
    DrawText("Choose a level", 222, 144, 26, RAYWHITE);
    const auto mouse = world.GetMousePosition();
    DrawButton(CLOSE_LEVELS_BUTTON, "Close", mouse);
    for (std::size_t index = 0; index < levels.size(); ++index)
        DrawButton(LevelButton(index), levels[index].c_str(), mouse,
                   levels[index] == world.Level().id);
}

void GameInterface::DrawLevelResult(const GameWorldPort &world) const {
    const bool victory = world.GetResult() == LevelStatus::VICTORY;
    DrawRectangleRec(CANVAS, Fade(BLACK, 0.55f));
    DrawRectangleRounded({310, 169, 404, 281}, 0.12f, 10, PANEL);

    DrawCenteredText(victory ? "Level cleared" : "Out of birds", {310, 188, 404, 42}, 30, RAYWHITE);
    for (int star = 0; star < 3; ++star)
        DrawStar({454.0f + star * 58.0f, 269}, star < world.GetStars() ? ACCENT : BUTTON);
    DrawCenteredText(TextFormat("Score  %d", world.GetScore()), {310, 308, 404, 35}, 24, MUTED);

    const auto mouse = world.GetMousePosition();
    DrawButton(RETRY_BUTTON, "Retry", mouse);
    DrawButton(RESULT_LEVELS_BUTTON, "Levels", mouse);
}

void GameInterface::DrawGameInformation(const GameWorldPort &world) const {
    DrawRectangle(0, 0, SCREEN_WIDTH, 76, Fade(PANEL, 0.95f));
    DrawText(TextFormat("Level %s", world.Level().id.c_str()), 20, 12, 24, RAYWHITE);
    DrawText("Arrows pan  /  Scroll zoom  /  F1 view", 20, 46, 17, MUTED);
    DrawText(TextFormat("Score  %d", world.GetScore()), 415, 15, 22, ACCENT);
    DrawText(TextFormat("Birds left  %d", world.RemainingBirds()), 415, 46, 17, MUTED);

    if (m_lastCheck != 0)
        DrawText(TextFormat("F%d", m_lastCheck), 595, 28, 19, ACCENT);
    const auto mouse = world.GetMousePosition();
    DrawButton(CAMERA_BUTTON, m_viewingCastle ? "View sling" : "View pigs", mouse);
    DrawButton(LEVELS_BUTTON, "Levels", mouse);
    DrawButton(RESTART_BUTTON, "Restart", mouse);
}
