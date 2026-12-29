#pragma once

#include "Framework/LevelData.hpp"

#include <map>
#include <string>
#include <string_view>
#include <vector>

class GameplayEffects {
public:
    void UpdateBackgroundMusic(bool selectingLevel, LevelStatus result, int theme);
    void FinishLevel(LevelStatus result);
    void PlaySound(std::string_view event, float volume);
    void AddBirdTrail(BirdKind kind, Vector2 position);
    void ScatterFeathers(BirdKind kind, Vector2 position);
    void BreakObstacle(BlockMaterial material, Vector2 position);
    void Update();
    void Draw(Camera2D camera) const;

private:
    struct Particle {
        std::string_view sprite;
        Vector2 position;
        Vector2 velocity;
        float gravity;
        float rotation;
        float scale;
        int lifetime;
        int age = 0;
    };

    void Scatter(const std::vector<std::string_view> &sprites, Vector2 position, float scale,
                 int lifetime);
    void DrawParticle(const Particle &particle) const;

    std::vector<Particle> m_particles;
    std::map<std::string, int, std::less<>> m_cooldowns;
    int m_trailIndex = 0;
};
