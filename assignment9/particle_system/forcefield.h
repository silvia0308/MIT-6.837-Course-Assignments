#ifndef FORCEFIELD_H
#define FORCEFIELD_H
#include "vectors.h"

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
#endif
