#pragma once

#include "Framework/LevelData.hpp"
#include "GameInterface/GameInterface.hpp"
#include "GameInterface/GameWorldPort.hpp"
#include "GameWorld/ExplosionEffect.hpp"
#include "GameWorld/GameplayEffects.hpp"

#include <deque>
#include <list>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

class GameObject;
class Bird;

class GameWorld final : public GameWorldPort {
public:
    ~GameWorld() override;
    void Init() override;
    LevelStatus Update() override;
    void CleanUp() override;
    void DrawBackground() const override { m_interface.DrawBackground(*this); }
    void DrawForeground() const override;
    GameplayEffects &Effects() { return m_effects; }
    void ShowExplosion(Vector2 center, float radius);
    Camera2D Camera() const override { return m_interface.Camera(); }
    bool ShowObjects() const override { return true; }

    const LevelData &Level() const override { return m_level; }
    const std::vector<std::string> &AvailableLevels() const override { return m_campaign.Levels(); }
    const std::deque<BirdKind> &WaitingBirds() const override { return m_queue; }
    const ObjectType &BirdType(BirdKind kind) const override { return m_campaign.BirdType(kind); }

    int GetScore() const override { return m_score; }
    int GetStars() const override { return m_stars; }
    LevelStatus GetResult() const override { return m_result; }
    int RemainingBirds() const override;
    std::weak_ptr<const Bird> CurrentBird() const override { return m_currentBird; }
    ActionResult MoveReadyBird(Vector2 position) override;
    ActionResult LaunchBird(Vector2 velocity) override;
    ActionResult TryUseAbility() override;
    ActionResult WeakenPigs() override;
    ActionResult KeepOneBird() override;
    ActionResult CycleReadyBird(bool dragging) override;
    ActionResult RequestOpen(std::string_view id) override;
    ActionResult RequestRestart() override { return RequestOpen(m_level.id); }
    void AddScore(int points);

    Physics &PhysicsWorld() { return m_physics; }
    void AddObject(std::shared_ptr<GameObject> object);
    std::weak_ptr<GameObject> FindBody(BodyId id) const;

private:
    // Call between ticks or at the start of Update, never from an object callback.
    void Open(std::string_view id);
    void CreateObstacles();
    void SettleObstacles();
    void SpawnNextBird();
    void UpdateBirdDelay();
    void UpdateBackgroundMusic();
    void TrackRemainingBird();
    void SimulateTurn();
    void DispatchImpacts();
    void UpdateObjects();
    void RemoveDeadObjects();

    bool HasLivingPigs() const;
    bool IsSceneMoving() const;
    void CompleteVictory();
    void CheckForDefeat();
    void UpdateLevelResult();

    Campaign m_campaign;
    LevelData m_level;
    Physics m_physics;
    std::list<std::shared_ptr<GameObject>> m_objects, m_pending;
    std::unordered_map<std::uint64_t, std::weak_ptr<GameObject>> m_byBody;
    GameInterface m_interface;
    ExplosionEffect m_explosion;
    GameplayEffects m_effects;
    std::weak_ptr<Bird> m_currentBird;
    std::deque<BirdKind> m_queue;
    std::string m_requestedLevel;
    LevelStatus m_result = LevelStatus::ONGOING;
    int m_score = 0;
    int m_stars = 0;
    int m_stillTicks = 0;
    int m_birdDelayTicks = 0;
    bool m_updating = false;
};
