#pragma once

#include "GameInterface/GameWorldPort.hpp"

class GameInterface {
public:
    void Initialize(const GameWorldPort &world);
    void Update(GameWorldPort &world);
    bool IsSelectingLevel() const { return m_selectingLevel; }
    Camera2D Camera() const { return m_camera; }
    void DrawBackground(const GameWorldPort &world) const;
    void DrawForeground(const GameWorldPort &world) const;

private:
    bool HandleKeyboardInput(GameWorldPort &world);
    void HandleMouseInput(GameWorldPort &world);
    bool HandleLevelSelection(GameWorldPort &world);
    bool HandleResultInput(GameWorldPort &world);
    void HandleBirdClick(GameWorldPort &world);
    void BeginBirdDrag(GameWorldPort &world);
    void UpdateBirdDrag(GameWorldPort &world);
    void CancelBirdDrag(GameWorldPort &world);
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

    static Rectangle LevelButton(std::size_t index);
    static constexpr Rectangle CAMERA_BUTTON{638, 18, 112, 40};
    static constexpr Rectangle LEVELS_BUTTON{762, 18, 118, 40};
    static constexpr Rectangle RESTART_BUTTON{894, 18, 110, 40};
    static constexpr Rectangle RETRY_BUTTON{342, 376, 164, 46};
    static constexpr Rectangle RESULT_LEVELS_BUTTON{518, 376, 164, 46};
    static constexpr Rectangle CLOSE_LEVELS_BUTTON{716, 137, 96, 34};
    static constexpr Rectangle CANVAS{0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};

    Camera2D m_camera{};
    Vector2 m_dragOffset{};
    bool m_selectingLevel = false;
    bool m_followingBird = false;
    bool m_viewingCastle = false;
    bool m_returnToSling = false;
    bool m_dragging = false;
    int m_lastCheck = 0;
};
