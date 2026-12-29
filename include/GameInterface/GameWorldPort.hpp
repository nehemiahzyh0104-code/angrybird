#pragma once

#include "Framework/LevelData.hpp"
#include "Framework/WorldBase.hpp"
#include "GameWorld/ActionResult.hpp"

#include <deque>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

class Bird;

class GameWorldPort : public WorldBase {
public:
    Vector2 ScreenToWorld(Vector2 point) const { return GetScreenToWorld2D(point, Camera()); }
    Vector2 WorldToScreen(Vector2 point) const { return GetWorldToScreen2D(point, Camera()); }
    Vector2 GetMouseWorldPosition() const { return ScreenToWorld(GetMousePosition()); }

    virtual const LevelData &Level() const = 0;
    virtual const std::vector<std::string> &AvailableLevels() const = 0;
    virtual ActionResult RequestOpen(std::string_view id) = 0;
    virtual ActionResult RequestRestart() = 0;

    virtual std::weak_ptr<const Bird> CurrentBird() const = 0;
    virtual const std::deque<BirdKind> &WaitingBirds() const = 0;
    virtual const ObjectType &BirdType(BirdKind kind) const = 0;
    virtual int RemainingBirds() const = 0;

    virtual ActionResult MoveReadyBird(Vector2 position) = 0;
    virtual ActionResult LaunchBird(Vector2 velocity) = 0;
    virtual ActionResult TryUseAbility() = 0;

    virtual ActionResult WeakenPigs() = 0;
    virtual ActionResult KeepOneBird() = 0;
    virtual ActionResult CycleReadyBird(bool dragging) = 0;

    virtual int GetScore() const = 0;
    virtual int GetStars() const = 0;
    virtual LevelStatus GetResult() const = 0;
};
