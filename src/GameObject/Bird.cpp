#include "GameObject/Bird.hpp"
#include "Framework/Resources.hpp"
#include "GameObject/Obstacle.hpp"
#include "GameWorld/GameWorld.hpp"

#include <cmath>

constexpr float YELLOW_BOOST = 1.8f;
constexpr float SPLIT_ANGLE = 12.0f * DEG2RAD;
constexpr float BLAST_RADIUS = 150.0f;
constexpr float BLAST_DAMAGE = 140.0f;
constexpr float BLAST_SPEED = 18.0f;
constexpr int FUSE_TIME = SecondsToTicks(0.5f);
constexpr int FLIGHT_TIMEOUT = SecondsToTicks(12);
constexpr int SLOW_ROLL_TIMEOUT = SecondsToTicks(3);
constexpr float SLOW_ROLL_SPEED = 5.0f;
constexpr float OBSTACLE_CLEARANCE = 240.0f;
constexpr int REST_TIME = SecondsToTicks(0.5f);

static BodySpec CreateReadyBirdBody(const ObjectType &type, Vector2 sling) {
    auto body = type.body;
    body.position = sling;
    body.enabled = false;
    body.bullet = true;
    body.bird = true;
    return body;
}

Bird::Bird(GameWorld &world, BirdKind kind, const ObjectType &type)
    : GameObject(world, LayerID::BIRD, CreateReadyBirdBody(type, world.Level().sling)),
      m_kind(kind), m_type(type) {}

ActionResult Bird::Launch(Vector2 velocity) {
    if (!IsReady())
        return {"LaunchBird: bird already launched"};
    if (!std::isfinite(velocity.x) || !std::isfinite(velocity.y))
        return {"LaunchBird: invalid velocity"};
    EnablePhysics();
    SetVelocity(velocity);
    m_state = State::Flying;
    return {};
}

ActionResult Bird::TryUseAbility() {
    if (m_usedAbility)
        return {"TryUseAbility: ability already used"};
    const bool fuseBurning = m_kind == BirdKind::BLACK_BIRD && m_state == State::Hit;
    if (m_state != State::Flying && !fuseBurning)
        return {"TryUseAbility: bird is not in flight"};

    switch (m_kind) {
    case BirdKind::YELLOW_BIRD:
        Accelerate();
        break;
    case BirdKind::BLUE_BIRD:
        Split();
        break;
    case BirdKind::BLACK_BIRD:
        Explode();
        break;
    default:
        return {"TryUseAbility: bird has no active ability"};
    }
    m_usedAbility = true;
    return {};
}

void Bird::Accelerate() {
    const auto velocity = Velocity();
    SetVelocity({velocity.x * YELLOW_BOOST, velocity.y * YELLOW_BOOST});
}

void Bird::Split() {
    SpawnSplitBird(-SPLIT_ANGLE);
    SpawnSplitBird(SPLIT_ANGLE);
}

void Bird::SpawnSplitBird(float angle) {
    const auto velocity = Velocity();
    const float cosine = std::cos(angle);
    const float sine = std::sin(angle);
    auto bird = std::make_shared<Bird>(m_world, m_kind, m_type);
    bird->MoveTo(Position());
    bird->Launch(
        {velocity.x * cosine - velocity.y * sine, velocity.x * sine + velocity.y * cosine});
    bird->m_usedAbility = true;
    bird->m_age = m_age;
    m_world.AddObject(bird);
}

void Bird::Explode() {
    m_state = State::Done;
    const auto center = Position();
    const auto &nearby = m_world.PhysicsWorld().QueryCircle(center, BLAST_RADIUS);
    for (const auto body : nearby)
        ApplyBlastToObstacle(body, center);
}

void Bird::ApplyBlastToObstacle(BodyId body, Vector2 center) {
    const auto object = m_world.FindBody(body).lock();
    auto *obstacle = dynamic_cast<Obstacle *>(object.get());
    if (!obstacle || obstacle->IsDead())
        return;
    const auto position = obstacle->Position();
    const float horizontal = position.x - center.x;
    const float vertical = position.y - center.y;
    const float distance = std::hypot(horizontal, vertical);
    const float strength = 1.0f - distance / BLAST_RADIUS;
    obstacle->Damage(BLAST_DAMAGE * strength);
    if (obstacle->IsDead() || distance <= 0)
        return;
    const float scale = obstacle->Mass() * BLAST_SPEED * strength / distance;
    obstacle->ApplyImpulse({horizontal * scale, vertical * scale});
}

void Bird::OnImpact(const Impact &, const GameObject *) {
    if (m_state != State::Flying)
        return;
    m_state = State::Hit;
    if (m_kind == BirdKind::BLACK_BIRD)
        m_fuseTicks = FUSE_TIME;
}

void Bird::Update() {
    if (IsReady() || IsDead())
        return;
    if (m_fuseTicks > 0 && --m_fuseTicks == 0) {
        TryUseAbility();
        return;
    }
    ++m_age;
    if (m_state == State::Hit)
        UpdateRestTimers();
    if (IsOutOfBounds() || m_age >= FLIGHT_TIMEOUT || m_stillTicks >= REST_TIME ||
        (m_slowRollingTicks >= SLOW_ROLL_TIMEOUT && IsClearOfObstacles()))
        m_state = State::Done;
}

void Bird::UpdateRestTimers() {
    m_stillTicks = Physics::Moving(Body()) ? 0 : m_stillTicks + 1;
    const auto velocity = Velocity();
    const bool rollingSlowly = std::hypot(velocity.x, velocity.y) <= SLOW_ROLL_SPEED;
    m_slowRollingTicks = rollingSlowly ? m_slowRollingTicks + 1 : 0;
}

bool Bird::IsClearOfObstacles() const {
    const auto &nearby = m_world.PhysicsWorld().QueryCircle(Position(), OBSTACLE_CLEARANCE);
    for (const auto body : nearby) {
        const auto object = m_world.FindBody(body).lock();
        if (object && !object->IsDead() && object->Layer() != LayerID::BIRD)
            return false;
    }
    return true;
}

bool Bird::IsOutOfBounds() const {
    const auto &bounds = m_world.Level().bounds;
    const auto position = Position();
    return position.x < bounds.x || position.x > bounds.x + bounds.width ||
           position.y > bounds.y + bounds.height;
}

void Bird::Draw() const {
    if (IsDead())
        return;
    const auto &sprite = m_state == State::Flying && !m_type.flyingSprite.empty()
                             ? m_type.flyingSprite
                             : m_type.sprite;
    if (!sprite.empty())
        Resources::Instance().DrawAnchored(sprite, Position(), Angle());
}
