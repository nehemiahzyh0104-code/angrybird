#include "GameWorld/GameplayEffects.hpp"
#include "Framework/Resources.hpp"

#include <algorithm>
#include <array>
#include <cmath>

constexpr int SOUND_INTERVAL = SecondsToTicks(0.12f);
constexpr int TRAIL_DURATION = SecondsToTicks(0.3f);
constexpr int FEATHER_DURATION = SecondsToTicks(1);
constexpr int FRAGMENT_DURATION = SecondsToTicks(0.8f);
constexpr int PARTICLE_LIMIT = 192;

static const std::vector<std::string_view> FEATHERS[] = {
    {"RED_FEATHER_1", "RED_FEATHER_2", "RED_FEATHER_3"},
    {"BLUE_FEATHER_1", "BLUE_FEATHER_2", "BLUE_FEATHER_3"},
    {"YELLOW_FEATHER_1", "YELLOW_FEATHER_2", "YELLOW_FEATHER_3"},
    {"BLACK_FEATHER_1", "BLACK_FEATHER_2", "BLACK_FEATHER_3"}};
static const std::vector<std::string_view> WOOD = {"WOOD_PARTICLE_1", "WOOD_PARTICLE_2",
                                                   "WOOD_PARTICLE_3"};
static const std::vector<std::string_view> STONE = {"ROCK_PARTICLE_1", "ROCK_PARTICLE_2",
                                                    "ROCK_PARTICLE_3"};
static const std::vector<std::string_view> GLASS = {"LIGHT_PARTICLE_1", "LIGHT_PARTICLE_2",
                                                    "LIGHT_PARTICLE_3", "LIGHT_PARTICLE_4",
                                                    "LIGHT_PARTICLE_5"};
static const std::vector<std::string_view> SMOKE = {"SMOKE_BUFF_1", "SMOKE_BUFF_2", "SMOKE_BUFF_3"};

void GameplayEffects::UpdateBackgroundMusic(bool selectingLevel, LevelStatus result, int theme) {
    auto &resources = Resources::Instance();
    if (selectingLevel)
        resources.MusicTrack("title_theme.mp3");
    else if (result == LevelStatus::ONGOING && theme == 1)
        resources.MusicTrack("ambient_white_dryforest.mp3");
    else
        resources.MusicTrack({});
}

void GameplayEffects::FinishLevel(LevelStatus result) {
    PlaySound(result == LevelStatus::VICTORY ? "level_complete" : "level_failed_piglets", 0.6f);
}

void GameplayEffects::PlaySound(std::string_view event, float volume) {
    if (event.empty() || !IsAudioDeviceReady())
        return;
    auto &remaining = m_cooldowns[std::string(event)];
    if (remaining > 0)
        return;
    Resources::Instance().SoundEffect(event, volume);
    remaining = SOUND_INTERVAL;
}

void GameplayEffects::AddBirdTrail(BirdKind kind, Vector2 position) {
    if (m_particles.size() >= PARTICLE_LIMIT)
        return;
    const auto &feathers = FEATHERS[static_cast<std::size_t>(kind)];
    const auto sprite = kind == BirdKind::BLACK_BIRD ? "EXPLOSION_CLOUD_1"
                                                     : feathers[m_trailIndex % feathers.size()];
    m_particles.push_back(
        {sprite, position, {}, 0, float(m_trailIndex % 7) * 50, 0.65f, TRAIL_DURATION});
    ++m_trailIndex;
}

void GameplayEffects::ScatterFeathers(BirdKind kind, Vector2 position) {
    Scatter(FEATHERS[static_cast<std::size_t>(kind)], position, 1.0f, FEATHER_DURATION);
}

void GameplayEffects::BreakObstacle(BlockMaterial material, Vector2 position) {
    switch (material) {
    case BlockMaterial::WOOD:
        Scatter(WOOD, position, 0.85f, FRAGMENT_DURATION);
        break;
    case BlockMaterial::STONE:
        Scatter(STONE, position, 0.8f, FRAGMENT_DURATION);
        break;
    case BlockMaterial::GLASS:
        Scatter(GLASS, position, 0.65f, FRAGMENT_DURATION);
        break;
    case BlockMaterial::PIG:
        Scatter(SMOKE, position, 2.0f, SecondsToTicks(0.35f));
        break;
    default:
        break;
    }
}

void GameplayEffects::Scatter(const std::vector<std::string_view> &sprites, Vector2 position,
                              float scale, int lifetime) {
    constexpr int count = 7;
    for (int index = 0; index < count && m_particles.size() < PARTICLE_LIMIT; ++index) {
        const float angle = 2 * PI * index / count + position.x * 0.01f;
        const float speed = 75.0f + 22.0f * (index % 4);
        const Vector2 velocity{speed * std::cos(angle), speed * std::sin(angle) - 85.0f};
        m_particles.push_back({sprites[index % sprites.size()], position, velocity, 320.0f,
                               angle * RAD2DEG, scale, lifetime});
    }
}

void GameplayEffects::Update() {
    for (auto &[event, ticks] : m_cooldowns)
        if (ticks > 0)
            --ticks;
    for (auto &particle : m_particles) {
        ++particle.age;
        particle.velocity.y += particle.gravity * FIXED_STEP;
        particle.position.x += particle.velocity.x * FIXED_STEP;
        particle.position.y += particle.velocity.y * FIXED_STEP;
        particle.rotation += 220.0f * FIXED_STEP;
    }
    m_particles.erase(
        std::remove_if(m_particles.begin(), m_particles.end(),
                       [](const Particle &particle) { return particle.age >= particle.lifetime; }),
        m_particles.end());
}

void GameplayEffects::DrawParticle(const Particle &particle) const {
    auto &resources = Resources::Instance();
    const auto size = resources.Size(particle.sprite);
    const float remaining = 1.0f - static_cast<float>(particle.age) / particle.lifetime;
    const float scale = particle.scale * (0.3f + remaining * 0.7f);
    resources.Draw(particle.sprite, particle.position, {size.x * scale, size.y * scale},
                   particle.rotation, Fade(WHITE, remaining));
}

void GameplayEffects::Draw(Camera2D camera) const {
    if (m_particles.empty())
        return;
    BeginMode2D(camera);
    for (const auto &particle : m_particles)
        DrawParticle(particle);
    EndMode2D();
}
