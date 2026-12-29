#pragma once

#include "GameInterface/GameWorldPort.hpp"

class GameInterface {
public:
    void Initialize(const GameWorldPort &world);
    void Update(GameWorldPort &world);
    Camera2D Camera() const { return m_camera; }
    void DrawBackground(const GameWorldPort &world) const;
    void DrawForeground(const GameWorldPort &world) const;

private:
    void HandleKeyboardInput(GameWorldPort &world);
    void HandleMouseInput(GameWorldPort &world);
    bool HandleLevelSelection(GameWorldPort &world);
    bool HandleResultInput(GameWorldPort &world);
    void HandleBirdClick(GameWorldPort &world);
    void BeginBirdDrag(GameWorldPort &world);
    void UpdateBirdDrag(GameWorldPort &world);
    void ReleaseBird(GameWorldPort &world);
    Vector2 CalculateLaunchVelocity(const GameWorldPort &world) const;

    void InitializeCamera(const GameWorldPort &world);
    void SwitchCameraTarget(const GameWorldPort &world);
    void UpdateCamera(const GameWorldPort &world);
    void FollowFlyingBird(const GameWorldPort &world);

    void DrawWaitingBirds(const GameWorldPort &world) const;
    void DrawSlingshotBack(const GameWorldPort &world) const;
    void DrawSlingshotFront(const GameWorldPort &world) const;
    void DrawTrajectory(const GameWorldPort &world) const;
    void DrawLevelSelection(const GameWorldPort &world) const;
    void DrawGameInformation(const GameWorldPort &world) const;
    void DrawLevelResult(const GameWorldPort &world) const;

    Camera2D m_camera{};
    bool m_dragging = false;
    int m_lastCheck = 0;
};
