#include "integrator.h"
#include "particle.h"
#include "forcefield.h"

void EulerIntegrator::Update(Particle *particle, ForceField *forcefield, float t, float dt) {
    const Vec3f position = particle->getPosition();
    const Vec3f velocity = particle->getVelocity();
    const Vec3f acceleration = forcefield->getAcceleration(position, particle->getMass(), t);
    particle->setPosition(position + velocity * dt);
    particle->setVelocity(velocity + acceleration * dt);
    particle->increaseAge(dt);
}

void MidpointIntegrator::Update(Particle *particle, ForceField *forcefield, float t, float dt) {
    const Vec3f position = particle->getPosition();
    const Vec3f velocity = particle->getVelocity();
    const Vec3f middle_position = position + velocity * (dt * 0.5f);
    const Vec3f middle_velocity = velocity +
        forcefield->getAcceleration(position, particle->getMass(), t) * (dt * 0.5f);
    particle->setPosition(position + middle_velocity * dt);
    particle->setVelocity(velocity +
        forcefield->getAcceleration(middle_position, particle->getMass(), t + dt * 0.5f) * dt);
    particle->increaseAge(dt);
}
