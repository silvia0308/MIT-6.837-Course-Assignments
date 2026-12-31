#ifndef INTEGRATOR_H
#define INTEGRATOR_H
#include "vectors.h"
class Particle;
class ForceField;

class Integrator {
public:
    virtual ~Integrator() = default;
    virtual void Update(Particle *particle, ForceField *forcefield, float t, float dt) = 0;
    virtual Vec3f getColor() const = 0;
};
class EulerIntegrator : public Integrator {
public:
    void Update(Particle *, ForceField *, float t, float dt) override;
    Vec3f getColor() const override { return Vec3f(1, 0, 0); }
};
class MidpointIntegrator : public Integrator {
public:
    void Update(Particle *, ForceField *, float t, float dt) override;
    Vec3f getColor() const override { return Vec3f(0, 1, 0); }
};
class RungeKuttaIntegrator : public Integrator {
public:
    void Update(Particle *, ForceField *, float t, float dt) override;
    Vec3f getColor() const override { return Vec3f(0, 0, 1); }
};
#endif
