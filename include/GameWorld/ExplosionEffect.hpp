#pragma once

#include "utils.hpp"

class ExplosionEffect {
public:
    void Start(Vector2 center, float radius);
    void Update();
    void Draw(Camera2D camera) const;

private:
    void DrawFlash() const;
    void DrawSmoke() const;

    Vector2 m_center{};
    float m_radius = 0;
    int m_age = 0;
};
