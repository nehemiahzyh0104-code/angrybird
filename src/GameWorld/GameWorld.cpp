#include "GameWorld/GameWorld.hpp"
#include "GameObject/Bird.hpp"
#include "GameObject/Obstacle.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace {
constexpr std::array BIRD_CYCLE{BirdKind::RED_BIRD, BirdKind::YELLOW_BIRD, BirdKind::BLUE_BIRD,
                                BirdKind::BLACK_BIRD};
constexpr int UNUSED_BIRD_POINTS = 10000;
constexpr int NEXT_BIRD_DELAY = SecondsToTicks(2.0f);
constexpr int SETTLED_TICKS = SecondsToTicks(0.75f);
} // namespace

GameWorld::~GameWorld() { CleanUp(); }

void GameWorld::Init() {
    const auto &manager = GameManager::Instance();
    if (manager.Demo() || !manager.PlanFile().empty())
        throw std::runtime_error("replays belong to the solution");
    // Reloading the campaign invalidates placement types and sprite names.
    CleanUp();
    m_campaign.Load(manager.AssetRoot());
    const auto &id = manager.StartLevel();
    const auto &levels = m_campaign.Levels();
    if (!id.empty() && std::find(levels.begin(), levels.end(), id) == levels.end())
        throw std::runtime_error("unknown campaign level: " + id);
    Open(id.empty() ? levels.front() : id);
}

void GameWorld::Open(std::string_view id) {
    if (m_updating)
        throw std::logic_error("cannot change levels during object callbacks");
    auto next = m_campaign.Read(id); // id may refer to m_level.id.
    CleanUp();
    m_level = std::move(next);
    m_physics.Reset(m_level.gravity);
    CreateObstacles();
    SettleObstacles();

    m_effects.PlaySound("level_start_military", 0.4f);
    m_queue.assign(m_level.birds.begin(), m_level.birds.end());
    SpawnNextBird();
    m_interface.Initialize(*this);
    UpdateBackgroundMusic();
}

void GameWorld::CreateObstacles() {
    for (const auto &entry : m_level.objects)
        AddObject(std::make_shared<Obstacle>(*this, entry));
}

void GameWorld::SettleObstacles() {
    constexpr int settleTicks = SecondsToTicks(0.5f);
    for (int tick = 0; tick < settleTicks; ++tick)
        m_physics.Step();
}

ActionResult GameWorld::RequestOpen(std::string_view id) {
    const auto &levels = m_campaign.Levels();
    if (std::find(levels.begin(), levels.end(), id) == levels.end())
        return {"RequestOpen: unknown level"};
    m_requestedLevel = id;
    return {};
}

void GameWorld::SpawnNextBird() {
    if (m_queue.empty() || !m_currentBird.expired())
        return;
    const auto kind = m_queue.front();
    m_queue.pop_front();
    auto bird = std::make_shared<Bird>(*this, kind, m_campaign.BirdType(kind));
    m_effects.PlaySound(m_campaign.BirdType(kind).selectSound, 0.45f);
    m_currentBird = bird;
    AddObject(bird);
}

void GameWorld::UpdateBirdDelay() {
    if (!m_currentBird.expired() || m_queue.empty())
        return;
    if (m_birdDelayTicks == 0) {
        m_birdDelayTicks = NEXT_BIRD_DELAY;
        return;
    }
    if (--m_birdDelayTicks == 0)
        SpawnNextBird();
}

int GameWorld::RemainingBirds() const {
    const auto bird = m_currentBird.lock();
    return static_cast<int>(m_queue.size()) + (bird && bird->IsReady() ? 1 : 0);
}

ActionResult GameWorld::MoveReadyBird(Vector2 position) {
    if (m_result != LevelStatus::ONGOING)
        return {"MoveReadyBird: level has ended"};
    auto bird = m_currentBird.lock();
    if (!bird)
        return {"MoveReadyBird: no current bird"};
    if (!bird->IsReady())
        return {"MoveReadyBird: bird already launched"};
    if (!std::isfinite(position.x) || !std::isfinite(position.y))
        return {"MoveReadyBird: invalid position"};
    const auto previous = bird->Position();
    if (previous.x == m_level.sling.x && previous.y == m_level.sling.y &&
        (position.x != previous.x || position.y != previous.y))
        m_effects.PlaySound("slingshot_stretched", 0.45f);
    bird->MoveTo(position);
    return {};
}

ActionResult GameWorld::LaunchBird(Vector2 velocity) {
    if (m_result != LevelStatus::ONGOING)
        return {"LaunchBird: level has ended"};
    auto bird = m_currentBird.lock();
    if (!bird)
        return {"LaunchBird: no current bird"};
    const auto result = bird->Launch(velocity);
    if (result) {
        m_effects.PlaySound("bird_shot", 0.35f);
        m_effects.PlaySound(m_campaign.BirdType(bird->Kind()).launchSound, 0.55f);
    }
    return result;
}

ActionResult GameWorld::TryUseAbility() {
    if (m_result != LevelStatus::ONGOING)
        return {"TryUseAbility: level has ended"};
    auto bird = m_currentBird.lock();
    if (!bird)
        return {"TryUseAbility: no current bird"};
    return bird->TryUseAbility();
}

ActionResult GameWorld::WeakenPigs() {
    if (m_result != LevelStatus::ONGOING)
        return {"WeakenPigs: level has ended"};
    for (const auto &object : m_objects) {
        auto *pig = dynamic_cast<Obstacle *>(object.get());
        if (pig && pig->IsPig() && pig->Health() > 1)
            pig->Damage(pig->Health() - 1);
    }
    return {};
}

ActionResult GameWorld::KeepOneBird() {
    if (m_result != LevelStatus::ONGOING)
        return {"KeepOneBird: level has ended"};
    if (m_currentBird.expired() && m_queue.empty())
        return {"KeepOneBird: no birds remaining"};
    if (!m_currentBird.expired())
        m_queue.clear();
    else if (m_queue.size() > 1)
        m_queue.resize(1);
    return {};
}

ActionResult GameWorld::CycleReadyBird(bool dragging) {
    if (m_result != LevelStatus::ONGOING)
        return {"CycleReadyBird: level has ended"};
    if (m_updating)
        return {"CycleReadyBird: object update in progress"};
    if (dragging)
        return {"CycleReadyBird: drag in progress"};
    auto bird = m_currentBird.lock();
    if (!bird)
        return {"CycleReadyBird: no current bird"};
    if (!bird->IsReady())
        return {"CycleReadyBird: bird already launched"};
    const auto current = std::find(BIRD_CYCLE.begin(), BIRD_CYCLE.end(), bird->Kind());
    if (current == BIRD_CYCLE.end())
        return {"CycleReadyBird: unknown bird kind"};
    const auto kind = current + 1 == BIRD_CYCLE.end() ? BIRD_CYCLE.front() : *(current + 1);
    m_byBody.erase(Physics::Key(bird->Body()));
    m_objects.remove(bird);
    m_currentBird.reset();
    m_queue.push_front(kind);
    SpawnNextBird();
    return {};
}

void GameWorld::AddScore(int points) {
    if (m_result == LevelStatus::ONGOING)
        m_score += points;
}

bool GameWorld::HasLivingPigs() const {
    for (const auto &object : m_objects) {
        const auto *obstacle = dynamic_cast<const Obstacle *>(object.get());
        if (obstacle && obstacle->IsPig() && !obstacle->IsDead())
            return true;
    }
    return false;
}

bool GameWorld::IsSceneMoving() const {
    return std::any_of(m_objects.begin(), m_objects.end(),
                       [](const auto &object) { return Physics::Moving(object->Body()); });
}

void GameWorld::CompleteVictory() {
    AddScore(RemainingBirds() * UNUSED_BIRD_POINTS);
    m_stars = 1 + (m_score >= m_level.starLimits[0]) + (m_score >= m_level.starLimits[1]);
    m_result = LevelStatus::VICTORY;
}

void GameWorld::CheckForDefeat() {
    if (!m_currentBird.expired() || !m_queue.empty())
        return;
    m_stillTicks = IsSceneMoving() ? 0 : m_stillTicks + 1;
    if (m_stillTicks >= SETTLED_TICKS)
        m_result = LevelStatus::DEFEAT;
}

void GameWorld::UpdateLevelResult() {
    if (!HasLivingPigs())
        CompleteVictory();
    else
        CheckForDefeat();
}

void GameWorld::AddObject(std::shared_ptr<GameObject> object) {
    m_byBody.emplace(Physics::Key(object->Body()), object->weak_from_this());
    (m_updating ? m_pending : m_objects).push_back(std::move(object));
}

std::weak_ptr<GameObject> GameWorld::FindBody(BodyId id) const {
    const auto it = m_byBody.find(Physics::Key(id));
    return it == m_byBody.end() ? std::weak_ptr<GameObject>{} : it->second;
}

void GameWorld::ShowExplosion(Vector2 center, float radius) { m_explosion.Start(center, radius); }

void GameWorld::DrawForeground() const {
    m_effects.Draw(Camera());
    m_explosion.Draw(Camera());
    m_interface.DrawForeground(*this);
}

void GameWorld::UpdateBackgroundMusic() {
    m_effects.UpdateBackgroundMusic(m_interface.IsSelectingLevel(), m_result, m_level.theme);
}

LevelStatus GameWorld::Update() {
    if (!m_requestedLevel.empty()) {
        Open(m_requestedLevel);
        return m_result;
    }
    m_effects.Update();
    m_explosion.Update();
    m_interface.Update(*this);
    if (m_requestedLevel.empty() && m_result == LevelStatus::ONGOING) {
        SimulateTurn();
        UpdateLevelResult();
        if (m_result == LevelStatus::ONGOING)
            UpdateBirdDelay();
        else
            m_effects.FinishLevel(m_result);
    }
    UpdateBackgroundMusic();
    return m_result;
}

void GameWorld::SimulateTurn() {
    if (const auto bird = m_currentBird.lock(); bird && bird->IsDead())
        RemoveDeadObjects();
    m_updating = true;
    m_physics.Step();
    DispatchImpacts();
    UpdateObjects();
    m_updating = false;
    m_objects.splice(m_objects.end(), m_pending);
    RemoveDeadObjects();
    TrackRemainingBird();
}

void GameWorld::TrackRemainingBird() {
    if (!m_currentBird.expired())
        return;
    for (const auto &object : m_objects) {
        if (auto bird = std::dynamic_pointer_cast<Bird>(object)) {
            m_currentBird = bird;
            return;
        }
    }
}

void GameWorld::DispatchImpacts() {
    for (const auto &impact : m_physics.Impacts()) {
        const auto first = FindBody(impact.first).lock();
        const auto second = FindBody(impact.second).lock();
        const bool firstAlive = first && !first->IsDead();
        const bool secondAlive = second && !second->IsDead();
        if (firstAlive)
            first->OnImpact(impact, secondAlive ? second.get() : nullptr);
        if (secondAlive)
            second->OnImpact(impact, firstAlive ? first.get() : nullptr);
    }
}

void GameWorld::UpdateObjects() {
    for (const auto &object : m_objects)
        if (!object->IsDead())
            object->Update();
}

void GameWorld::RemoveDeadObjects() {
    m_objects.remove_if([this](const auto &object) {
        if (!object->IsDead())
            return false;
        if (object == m_currentBird.lock())
            m_currentBird.reset();
        m_byBody.erase(Physics::Key(object->Body()));
        return true;
    });
}

void GameWorld::CleanUp() {
    // GameObject destructors destroy their bodies, so release both lists before Clear().
    m_currentBird.reset();
    m_queue.clear();
    m_requestedLevel.clear();
    m_result = LevelStatus::ONGOING;
    m_stars = 0;
    m_stillTicks = 0;
    m_birdDelayTicks = 0;
    m_byBody.clear();
    m_pending.clear();
    m_objects.clear();
    m_physics.Clear();
    m_level = {};
    m_explosion = {};
    m_effects = {};
    m_score = 0;
    m_updating = false;
}
