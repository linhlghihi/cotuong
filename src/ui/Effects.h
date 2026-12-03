#pragma once
#include "ui/Graphics.h"
#include <memory>
#include <vector>

namespace chess::ui {
class Effect {
public:
    virtual ~Effect() = default;
    virtual void update(float seconds) = 0;
    virtual void draw() const = 0;
    virtual bool isFinished() const = 0;
};
class ParticleEffect final : public Effect {
public:
    ParticleEffect(Vector2 target, unsigned seed, int count);
    void update(float seconds) override;
    void draw() const override;
    bool isFinished() const override { return age_ >= 0.65f; }
private:
    struct Particle { Vector2 position; Vector2 velocity; float size; };
    float age_ = 0;
    std::vector<Particle> particles_;
};
class EffectManager {
public:
    void capture(Vector2 target, bool high);
    void update(float seconds);
    void draw() const;
    void clear() { effects_.clear(); }
private:
    unsigned seed_ = 100;
    std::vector<std::unique_ptr<Effect>> effects_;
};
}
