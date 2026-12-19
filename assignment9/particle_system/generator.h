#ifndef GENERATOR_H
#define GENERATOR_H
#include "random.h"
class Particle;

class Generator {
public:
    virtual ~Generator() = default;
    void SetColors(Vec3f color, Vec3f dead_color, float color_randomness);
    void SetLifespan(float lifespan, float lifespan_randomness, int desired_num_particles);
    void SetMass(float mass, float mass_randomness);
    virtual int numNewParticles(float current_time, float dt) const;
    virtual Particle *Generate(float current_time, int i) = 0;
    virtual void Paint() const {}
    virtual void Restart() { random = Random(0); }
protected:
    Particle *makeParticle(Vec3f position, Vec3f velocity);
    Random random;
    Vec3f color = Vec3f(1,1,1), dead_color = Vec3f(1,1,1);
    float color_randomness = 0;
    float lifespan = 10, lifespan_randomness = 0;
    float mass = 1, mass_randomness = 0;
    int desired_num_particles = 1000;
};

class HoseGenerator : public Generator {
    Vec3f position, velocity;
    float position_randomness, velocity_randomness;
public:
    HoseGenerator(Vec3f position, float position_randomness, Vec3f velocity, float velocity_randomness);
    Particle *Generate(float current_time, int i) override;
};
class RingGenerator : public Generator {
    Vec3f velocity;
    float position_randomness, velocity_randomness;
public:
    RingGenerator(float position_randomness, Vec3f velocity, float velocity_randomness);
    int numNewParticles(float current_time, float dt) const override;
    Particle *Generate(float current_time, int i) override;
    void Paint() const override;
};
#endif
