#include "material.h"
#include "glCanvas.h"
#include "ray.h"
#include "hit.h"
#include <math.h>
#include <windows.h>
#include <GL/gl.h>

#ifdef SPECULAR_FIX
// OPTIONAL:  global variable allows (hacky) communication 
// with glCanvas::display
extern int SPECULAR_FIX_WHICH_PASS;
#endif

PhongMaterial::PhongMaterial(const Vec3f& diffuse, const Vec3f& specular, float exp, const Vec3f& reflective, const Vec3f& transparent, float ior) : Material(diffuse), specularColor(specular), exponent(exp), reflectiveColor(reflective), transparentColor(transparent), indexOfRefraction(ior) {}

void PhongMaterial::glSetMaterial(void) const {

    GLfloat one[4] = { 1.0, 1.0, 1.0, 1.0 };
    GLfloat zero[4] = { 0.0, 0.0, 0.0, 0.0 };
    GLfloat specular[4] = {
      getSpecularColor().r(),
      getSpecularColor().g(),
      getSpecularColor().b(),
      1.0 };
    GLfloat diffuse[4] = {
      getDiffuseColor().r(),
      getDiffuseColor().g(),
      getDiffuseColor().b(),
      1.0 };

    // NOTE: GL uses the Blinn Torrance version of Phong...      
    float glexponent = exponent;
    if (glexponent < 0) glexponent = 0;
    if (glexponent > 128) glexponent = 128;

#if !SPECULAR_FIX 

    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, &glexponent);

#else

    // OPTIONAL: 3 pass rendering to fix the specular highlight 
    // artifact for small specular exponents (wide specular lobe)

    if (SPECULAR_FIX_WHICH_PASS == 0) {
        // First pass, draw only the specular highlights
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, zero);
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, zero);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, &glexponent);

    }
    else if (SPECULAR_FIX_WHICH_PASS == 1) {
        // Second pass, compute normal dot light 
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, one);
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, zero);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, zero);
    }
    else {
        // Third pass, add ambient & diffuse terms
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, diffuse);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, zero);
    }

#endif
}

Vec3f PhongMaterial::Shade(const Ray& ray, const Hit& hit, const Vec3f& dirToLight, const Vec3f& lightColor) const
{
    Vec3f n = hit.getNormal();
    n.Normalize();

    Vec3f l = dirToLight;
    l.Normalize();

    float ndotl = n.Dot3(l);
    if (ndotl <= 0.0f)
        return Vec3f(0.0f, 0.0f, 0.0f);

    Vec3f v = ray.getDirection() * -1.0f; // 从交点朝向观察者
    v.Normalize();

    Vec3f h = l + v;                      // Blinn 半程向量
    float specular = 0.0f;
    if (h.Length() > 0.0f) {
        h.Normalize();
        float ndoth = n.Dot3(h);
        if (ndoth > 0.0f)
            specular = std::pow(ndoth, exponent);
    }

    #if SPECULAR_FIX
        specular *= ndotl;
    #endif
    return lightColor *
        (diffuseColor * ndotl + specularColor * specular);
}


#include "perlin_noise.h"

namespace {
float clampUnit(float value) {
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}
}

ProceduralMaterial::ProceduralMaterial(Matrix* m, Material* first, Material* second)
    : Material(Vec3f(0, 0, 0)), textureMatrix(m), mat1(first), mat2(second) {}

ProceduralMaterial::~ProceduralMaterial() { delete textureMatrix; }

Vec3f ProceduralMaterial::texturePoint(const Vec3f& worldPoint) const {
    Vec3f point = worldPoint;
    if (textureMatrix != nullptr) textureMatrix->Transform(point);
    return point;
}

Vec3f ProceduralMaterial::getDiffuseColor(const Vec3f& point) const {
    float t = blendWeight(point);
    if (t == 0) return mat1->getDiffuseColor(point);
    if (t == 1) return mat2->getDiffuseColor(point);
    return mat1->getDiffuseColor(point) * (1-t) + mat2->getDiffuseColor(point) * t;
}

Vec3f ProceduralMaterial::getReflectiveColor(const Vec3f& point) const {
    float t = blendWeight(point);
    if (t == 0) return mat1->getReflectiveColor(point);
    if (t == 1) return mat2->getReflectiveColor(point);
    return mat1->getReflectiveColor(point) * (1-t) + mat2->getReflectiveColor(point) * t;
}

Vec3f ProceduralMaterial::getTransparentColor(const Vec3f& point) const {
    float t = blendWeight(point);
    if (t == 0) return mat1->getTransparentColor(point);
    if (t == 1) return mat2->getTransparentColor(point);
    return mat1->getTransparentColor(point) * (1-t) + mat2->getTransparentColor(point) * t;
}

float ProceduralMaterial::getIndexOfRefraction(const Vec3f& point) const {
    float t = blendWeight(point);
    if (t == 0) return mat1->getIndexOfRefraction(point);
    if (t == 1) return mat2->getIndexOfRefraction(point);
    return mat1->getIndexOfRefraction(point) * (1-t) + mat2->getIndexOfRefraction(point) * t;
}

void ProceduralMaterial::glSetMaterial() const { mat1->glSetMaterial(); }

Vec3f ProceduralMaterial::Shade(const Ray& ray, const Hit& hit,
    const Vec3f& dirToLight, const Vec3f& lightColor) const {
    float t = blendWeight(hit.getIntersectionPoint());
    if (t == 0) return mat1->Shade(ray, hit, dirToLight, lightColor);
    if (t == 1) return mat2->Shade(ray, hit, dirToLight, lightColor);
    return mat1->Shade(ray, hit, dirToLight, lightColor) * (1-t)
         + mat2->Shade(ray, hit, dirToLight, lightColor) * t;
}

float Checkerboard::blendWeight(const Vec3f& point) const {
    Vec3f p = texturePoint(point);
    // floor, rather than truncation, preserves alternation at negative positions.
    double parity = fmod(floor(p.x()) + floor(p.y()) + floor(p.z()), 2.0);
    return parity == 0.0 ? 0.0f : 1.0f;
}

Noise::Noise(Matrix* m, Material* first, Material* second, int count)
    : ProceduralMaterial(m, first, second), octaves(count > 0 ? count : 0) {}

float Noise::noiseSum(const Vec3f& p) const {
    double result = 0, frequency = 1, amplitude = 1;
    for (int i = 0; i < octaves; ++i) {
        result += amplitude * PerlinNoise::noise(p.x()*frequency,
                                               p.y()*frequency,
                                               p.z()*frequency);
        frequency *= 2;
        amplitude *= 0.5;
    }
    return static_cast<float>(result);
}

float Noise::blendWeight(const Vec3f& point) const {
    // N + 0.5 is the first material's weight; clamp after summing octaves.
    return 1.0f - clampUnit(0.5f + noiseSum(texturePoint(point)));
}

Marble::Marble(Matrix* m, Material* first, Material* second, int count,
               float f, float a)
    : Noise(m, first, second, count), frequency(f), amplitude(a) {}

float Marble::blendWeight(const Vec3f& point) const {
    Vec3f p = texturePoint(point);
    return 1.0f - clampUnit(0.5f * (1.0f + sinf(frequency*p.x() + amplitude*noiseSum(p))));
}

Wood::Wood(Matrix* m, Material* first, Material* second, int count,
           float f, float a)
    : Noise(m, first, second, count), frequency(f), amplitude(a) {}

float Wood::blendWeight(const Vec3f& point) const {
    Vec3f p = texturePoint(point);
    // Concentric growth rings around the texture-space Y axis. With zero
    // octaves the rings are regular; noise perturbs them for natural grain.
    float radius = sqrtf(p.x()*p.x() + p.z()*p.z());
    float phase = frequency*radius + amplitude*noiseSum(p);
    return 1.0f - clampUnit(0.5f * (1.0f + sinf(phase)));
}
