#include "sampler.h"
#include <cmath>
#include <cassert>

float RandomSampler::random()
{
    // Use 24 random bits so rounding cannot produce the endpoint 1.
    return (generator() >> 8) * (1.0f / 16777216.0f);
}

Vec2f RandomSampler::getSamplePosition(int n)
{
    assert(n >= 0 && n < num_samples);
    float x = random();
    float y = random();
    return Vec2f(x, y);
}

UniformSampler::UniformSampler(int n) : Sampler(n), side(int(std::sqrt(float(n))))
{
    assert(side * side == n);
}

Vec2f UniformSampler::getSamplePosition(int n)
{
    assert(n >= 0 && n < num_samples);
    return Vec2f((n % side + 0.5f) / side, (n / side + 0.5f) / side);
}

JitteredSampler::JitteredSampler(int n) : RandomSampler(n), side(int(std::sqrt(float(n))))
{
    assert(side * side == n);
}

Vec2f JitteredSampler::getSamplePosition(int n)
{
    assert(n >= 0 && n < num_samples);
    float x = random();
    float y = random();
    return Vec2f((n % side + x) / side, (n / side + y) / side);
}
