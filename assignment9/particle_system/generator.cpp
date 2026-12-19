#include "generator.h"
#include "particle.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <GL/glut.h>

void Generator::SetColors(Vec3f c, Vec3f dead, float randomness) {
    color = c; dead_color = dead; color_randomness = randomness;
}
void Generator::SetLifespan(float life, float randomness, int count) {
    if (life <= 0 || randomness < 0 || count < 0)
        throw std::runtime_error("Invalid particle lifespan or count");
    lifespan = life; lifespan_randomness = randomness; desired_num_particles = count;
}
void Generator::SetMass(float m, float randomness) {
    if (m <= 0 || randomness < 0) throw std::runtime_error("Invalid particle mass");
    mass = m; mass_randomness = randomness;
}
int Generator::numNewParticles(float time, float dt) const {
    // Difference of cumulative counts also emits particles when rate * dt < 1.
    const double rate = double(desired_num_particles) / lifespan;
    return int(std::floor((double(time) + dt) * rate + 1e-4) -
               std::floor(double(time) * rate + 1e-4));
}
Particle *Generator::makeParticle(Vec3f position, Vec3f velocity) {
    Vec3f c = color + random.randomVector() * color_randomness;
    Vec3f dead = dead_color + random.randomVector() * color_randomness;
    c.Clamp(); dead.Clamp();
    const float m = std::max(0.001f, mass + (2 * random.next() - 1) * mass_randomness);
    const float life = std::max(0.001f, lifespan + (2 * random.next() - 1) * lifespan_randomness);
    return new Particle(position, velocity, c, dead, m, life);
}
HoseGenerator::HoseGenerator(Vec3f p, float pr, Vec3f v, float vr)
    : position(p), velocity(v), position_randomness(pr), velocity_randomness(vr) {}
Particle *HoseGenerator::Generate(float, int) {
    const Vec3f p = position + random.randomVector() * position_randomness;
    const Vec3f v = velocity + random.randomVector() * velocity_randomness;
    return makeParticle(p, v);
}
RingGenerator::RingGenerator(float pr, Vec3f v, float vr)
    : velocity(v), position_randomness(pr), velocity_randomness(vr) {}
int RingGenerator::numNewParticles(float time, float dt) const {
    // Integrate a rate proportional to radius, so ring density stays constant.
    const double rate = double(desired_num_particles) / lifespan;
    const double end = double(time) + dt;
    return int(std::floor(0.5 * rate * end * end + 1e-4) -
               std::floor(0.5 * rate * time * time + 1e-4));
}
Particle *RingGenerator::Generate(float time, int) {
    const float angle = 6.28318530718f * random.next();
    const Vec3f p = Vec3f(time * std::cos(angle), -4, time * std::sin(angle)) +
                    random.randomVector() * (0.3f * position_randomness);
    const Vec3f v = velocity + random.randomVector() * velocity_randomness;
    return makeParticle(p, v);
}
void RingGenerator::Paint() const {
    glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glColor3f(0.28f,0.28f,0.28f);
    glBegin(GL_QUADS);
    glNormal3f(0,1,0);
    glVertex3f(-10,-4.01f,-10); glVertex3f(-10,-4.01f,10);
    glVertex3f(10,-4.01f,10); glVertex3f(10,-4.01f,-10);
    glEnd();
    glPopAttrib();
}
