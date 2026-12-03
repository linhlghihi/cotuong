#include "ui/Effects.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace chess::ui {
ParticleEffect::ParticleEffect(Vector2 target, unsigned seed, int count) {
    std::mt19937 random(seed);
    std::uniform_real_distribution<float> angle(0, 6.283185f), speed(50, 240), size(1.5f, 4.5f);
    for (int index = 0; index < count; ++index) {
        float direction = angle(random), velocity = speed(random);
        particles_.push_back({target, {std::cos(direction) * velocity, std::sin(direction) * velocity}, size(random)});
    }
}
void ParticleEffect::update(float seconds) {
    age_ += seconds;
    for (auto& particle : particles_) {
        particle.position.x += particle.velocity.x * seconds;
        particle.position.y += particle.velocity.y * seconds;
        particle.velocity.y += 100 * seconds;
    }
}
void ParticleEffect::draw() const {
    BeginBlendMode(BLEND_ADDITIVE);
    for (const auto& particle : particles_)
        DrawCircleV(particle.position, particle.size, Fade({255, 203, 112, 255}, std::max(0.0f, 1 - age_ / 0.65f)));
    EndBlendMode();
}
void EffectManager::capture(Vector2 target, bool high) {
    effects_.push_back(std::make_unique<ParticleEffect>(target, ++seed_, high ? 56 : 12));
}
void EffectManager::update(float seconds) {
    for (auto& effect : effects_) effect->update(seconds);
    effects_.erase(std::remove_if(effects_.begin(), effects_.end(), [](const auto& effect) { return effect->isFinished(); }), effects_.end());
}
void EffectManager::draw() const { for (const auto& effect : effects_) effect->draw(); }
}
