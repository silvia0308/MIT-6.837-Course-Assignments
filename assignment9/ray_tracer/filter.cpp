#include "filter.h"
#include "film.h"
#include <algorithm>
#include <cmath>

Vec3f Filter::getColor(int i, int j, Film* film)
{
    Vec3f color(0, 0, 0);
    float total = 0;
    int support = getSupportRadius();
    for (int y = std::max(0, j - support); y <= std::min(film->getHeight() - 1, j + support); ++y) {
        for (int x = std::max(0, i - support); x <= std::min(film->getWidth() - 1, i + support); ++x) {
            for (int n = 0; n < film->getNumSamples(); ++n) {
                Sample sample = film->getSample(x, y, n);
                Vec2f p = sample.getPosition();
                float weight = getWeight(x + p.x() - i - 0.5f, y + p.y() - j - 0.5f);
                color += sample.getColor() * weight;
                total += weight;
            }
        }
    }
    // A small support can contain no samples. Keep those pixels black.
    return total > 0 ? color * (1.0f / total) : Vec3f(0, 0, 0);
}

static int supportRadius(float radius)
{
    return std::max(0, int(std::ceil(radius - 0.5f)));
}

float BoxFilter::getWeight(float x, float y)
{
    return std::fabs(x) <= radius && std::fabs(y) <= radius ? 1.0f : 0.0f;
}
int BoxFilter::getSupportRadius() { return supportRadius(radius); }

float TentFilter::getWeight(float x, float y)
{
    return std::max(0.0f, 1.0f - std::sqrt(x*x + y*y) / radius);
}
int TentFilter::getSupportRadius() { return supportRadius(radius); }

float GaussianFilter::getWeight(float x, float y)
{
    float d2 = x*x + y*y;
    return d2 <= 4*sigma*sigma ? std::exp(-d2 / (2*sigma*sigma)) : 0.0f;
}
int GaussianFilter::getSupportRadius() { return supportRadius(2*sigma); }
