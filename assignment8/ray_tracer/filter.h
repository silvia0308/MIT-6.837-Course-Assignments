#ifndef FILTER_H
#define FILTER_H

#include "vectors.h"
class Film;

class Filter {
public:
    Filter() {}
    virtual ~Filter() {}
    Vec3f getColor(int i, int j, Film* film);
    virtual float getWeight(float x, float y) = 0;
    virtual int getSupportRadius() = 0;
};

class BoxFilter : public Filter {
public:
    explicit BoxFilter(float r) : radius(r) {}
    float getWeight(float x, float y) override;
    int getSupportRadius() override;
private:
    float radius;
};

class TentFilter : public Filter {
public:
    explicit TentFilter(float r) : radius(r) {}
    float getWeight(float x, float y) override;
    int getSupportRadius() override;
private:
    float radius;
};

class GaussianFilter : public Filter {
public:
    explicit GaussianFilter(float s) : sigma(s) {}
    float getWeight(float x, float y) override;
    int getSupportRadius() override;
private:
    float sigma;
};
#endif
