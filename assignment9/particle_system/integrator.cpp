#include "integrator.h"
#include "particle.h"
#include "forcefield.h"

void RungeKuttaIntegrator::Update(Particle *particle, ForceField *forcefield, float t, float dt) {
    // Classical RK4 applied to the coupled system p' = v, v' = a(p, t).
    const Vec3f position = particle->getPosition();
    const Vec3f velocity = particle->getVelocity();
    const float mass = particle->getMass();
    const float half_dt = dt * 0.5f;
    const Vec3f k1p = velocity;
    const Vec3f k1v = forcefield->getAcceleration(position, mass, t);
    const Vec3f k2p = velocity + k1v * half_dt;
    const Vec3f k2v = forcefield->getAcceleration(position + k1p * half_dt, mass, t + half_dt);
    const Vec3f k3p = velocity + k2v * half_dt;
    const Vec3f k3v = forcefield->getAcceleration(position + k2p * half_dt, mass, t + half_dt);
    const Vec3f k4p = velocity + k3v * dt;
    const Vec3f k4v = forcefield->getAcceleration(position + k3p * dt, mass, t + dt);
    // Commit once so motion blur retains the previous full-step position.
    particle->setPosition(position + (k1p + 2 * k2p + 2 * k3p + k4p) * (dt / 6));
    particle->setVelocity(velocity + (k1v + 2 * k2v + 2 * k3v + k4v) * (dt / 6));
    particle->increaseAge(dt);
}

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
