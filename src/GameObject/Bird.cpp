#include "GameObject/Bird.hpp"
#include "Framework/Resources.hpp"
#include "GameWorld/GameWorld.hpp"

#include <cmath>

constexpr float YELLOW_BOOST = 1.8f;
constexpr int FLIGHT_TIMEOUT = SecondsToTicks(12);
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
    if (m_state != State::Flying)
        return {"TryUseAbility: bird is not in flight"};
    if (m_kind != BirdKind::YELLOW_BIRD)
        return {"TryUseAbility: bird has no active ability"};
    if (m_usedAbility)
        return {"TryUseAbility: ability already used"};
    const auto velocity = Velocity();
    SetVelocity({velocity.x * YELLOW_BOOST, velocity.y * YELLOW_BOOST});
    m_usedAbility = true;
    return {};
}

void Bird::OnImpact(const Impact &, const GameObject *) {
    if (m_state == State::Flying)
        m_state = State::Hit;
}

void Bird::Update() {
    if (IsReady() || IsDead())
        return;
    ++m_age;
    m_stillTicks = m_state == State::Hit && !Physics::Moving(Body()) ? m_stillTicks + 1 : 0;
    if (IsOutOfBounds() || m_age >= FLIGHT_TIMEOUT || m_stillTicks >= REST_TIME)
        m_state = State::Done;
}

bool Bird::IsOutOfBounds() const {
    const auto &bounds = m_world.Level().bounds;
    const auto position = Position();
    return position.x < bounds.x || position.x > bounds.x + bounds.width ||
           position.y > bounds.y + bounds.height;
}

void Bird::Draw() const {
    const auto &sprite = m_state == State::Flying && !m_type.flyingSprite.empty()
                             ? m_type.flyingSprite
                             : m_type.sprite;
    if (!sprite.empty())
        Resources::Instance().DrawAnchored(sprite, Position(), Angle());
}
