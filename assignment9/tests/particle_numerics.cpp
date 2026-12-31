#include "integrator.h"
#include "forcefield.h"
#include "particle.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

static void check(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

static void near(Vec3f actual, Vec3f expected, float tolerance, const char *message) {
    check((actual - expected).Length() < tolerance, message);
}

class TimeField : public ForceField {
public:
    Vec3f getAcceleration(const Vec3f &, float, float t) const override {
        return Vec3f(t * t, 0, 0);
    }
};

static float orbitError(int steps) {
    Particle particle(Vec3f(1, 0, 0), Vec3f(0, 5, 0), Vec3f(1, 1, 1), Vec3f(), 1, 10);
    RungeKuttaIntegrator integrator;
    RadialForceField field(25);
    const float dt = 1.0f / steps;
    for (int i = 0; i < steps; ++i) integrator.Update(&particle, &field, i * dt, dt);
    return (particle.getPosition() - Vec3f(std::cos(5.0f), std::sin(5.0f), 0)).Length();
}

int main() {
    try {
        RungeKuttaIntegrator integrator;
        Particle particle(Vec3f(), Vec3f(), Vec3f(1, 1, 1), Vec3f(), 2, 0.5f);
        TimeField timeField;
        integrator.Update(&particle, &timeField, 1, 0.5f);
        near(particle.getPosition(), Vec3f(0.171875f, 0, 0), 1e-6f, "RK4 time-stage position");
        near(particle.getVelocity(), Vec3f(19.0f / 24, 0, 0), 1e-6f, "RK4 time-stage velocity");
        check(particle.isDead(), "RK4 must advance particle age");

        const float coarse = orbitError(10), fine = orbitError(20);
        check(fine < 0.0002f && coarse / fine > 14 && coarse / fine < 18,
              "RK4 must converge at fourth order for a circular orbit");
        Particle falling(Vec3f(1, 2, 3), Vec3f(4, 5, 6), Vec3f(), Vec3f(), 2, 10);
        GravityForceField gravity(Vec3f(0, -9.8f, 0));
        integrator.Update(&falling, &gravity, 3, 0.2f);
        near(falling.getPosition(), Vec3f(1.8f, 2.804f, 4.2f), 1e-5f, "Constant acceleration position");
        near(falling.getVelocity(), Vec3f(4, 3.04f, 6), 1e-5f, "Constant acceleration velocity");

        WindForceField wind(20), zeroWind(0), strongerWind(40);
        const Vec3f p(1, 2, 3), a = wind.getAcceleration(p, 2, 1);
        near(a, wind.getAcceleration(p, 2, 1), 1e-7f, "Wind must be deterministic");
        near(a, wind.getAcceleration(p, 4, 1) * 2, 1e-6f, "Wind inverse mass scaling");
        near(a * 2, strongerWind.getAcceleration(p, 2, 1), 1e-6f, "Wind magnitude scaling");
        near(zeroWind.getAcceleration(p, 2, 1), Vec3f(), 1e-7f, "Zero wind");
        check((a - wind.getAcceleration(p, 2, 2)).Length() > 0.1f, "Wind must vary with time");
        check((a - wind.getAcceleration(Vec3f(3, 1, 2), 2, 1)).Length() > 0.1f,
              "Wind must vary with position");
        std::cout << "PASS: RK4 analytic solutions, fourth-order convergence (ratio "
                  << coarse / fine << "), age, and wind properties\n";
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
