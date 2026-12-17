#ifndef SAMPLER_H
#define SAMPLER_H

#include "vectors.h"
#include <random>

class Sampler {
public:
    explicit Sampler(int n) : num_samples(n) {}
    virtual ~Sampler() {}
    virtual Vec2f getSamplePosition(int n) = 0;
protected:
    int num_samples;
};

class RandomSampler : public Sampler {
public:
    explicit RandomSampler(int n) : Sampler(n), generator(37) {}
    Vec2f getSamplePosition(int n) override;
protected:
    float random();
    std::mt19937 generator;
};

class UniformSampler : public Sampler {
public:
    explicit UniformSampler(int n);
    Vec2f getSamplePosition(int n) override;
private:
    int side;
};

class JitteredSampler : public RandomSampler {
public:
    explicit JitteredSampler(int n);
    Vec2f getSamplePosition(int n) override;
private:
    int side;
};
#endif
