#ifndef FORCEFIELD_H
#define FORCEFIELD_H
#include "vectors.h"
#include <cmath>

class ForceField {
public:
    virtual ~ForceField() = default;
    virtual Vec3f getAcceleration(const Vec3f &position, float mass, float t) const = 0;
};

class GravityForceField : public ForceField {
    Vec3f gravity;
public:
    explicit GravityForceField(Vec3f gravity) : gravity(gravity) {}
    Vec3f getAcceleration(const Vec3f &, float, float) const override { return gravity; }
};

class ConstantForceField : public ForceField {
    Vec3f force;
public:
    explicit ConstantForceField(Vec3f force) : force(force) {}
    Vec3f getAcceleration(const Vec3f &, float mass, float) const override { return force * (1.0f / mass); }
};

class RadialForceField : public ForceField {
    float magnitude;
public:
    explicit RadialForceField(float magnitude) : magnitude(magnitude) {}
    Vec3f getAcceleration(const Vec3f &position, float mass, float) const override {
        return position * (-magnitude / mass);
    }
};

class VerticalForceField : public ForceField {
    float magnitude;
public:
    explicit VerticalForceField(float magnitude) : magnitude(magnitude) {}
    Vec3f getAcceleration(const Vec3f &position, float mass, float) const override {
        return Vec3f(0, -magnitude * position.y() / mass, 0);
    }
};

class WindForceField : public ForceField {
    float magnitude;
public:
    explicit WindForceField(float magnitude) : magnitude(magnitude) {}
    Vec3f getAcceleration(const Vec3f &position, float mass, float t) const override {
        // Smooth gusts vary with both time and location. No mutable random
        // state: restarting and evaluating RK4 stages remain reproducible.
        const Vec3f wind(
            0.35f * std::sin(1.5f * t + 0.35f * position.y()) +
                0.15f * std::sin(3.1f * t + 0.2f * position.z()),
            0.1f * std::sin(1.1f * t + 0.3f * position.x()),
            0.2f * std::cos(1.9f * t + 0.3f * position.x()));
        return wind * (magnitude / mass);
    }
};
#endif
