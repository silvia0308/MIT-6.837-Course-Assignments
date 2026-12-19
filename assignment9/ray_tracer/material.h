#ifndef _MATERIAL_H_
#define _MATERIAL_H_

#include "vectors.h"
#include "matrix.h"

class Ray;
class Hit;

class Material 
{
public:

  // CONSTRUCTORS & DESTRUCTOR
  Material(const Vec3f &d_color) { diffuseColor = d_color; }
  virtual ~Material() {}

  // ACCESSORS
  virtual Vec3f getDiffuseColor(const Vec3f& point = Vec3f()) const { return diffuseColor; }
  virtual Vec3f getReflectiveColor(const Vec3f& point = Vec3f()) const = 0;
  virtual Vec3f getTransparentColor(const Vec3f& point = Vec3f()) const = 0;
  virtual float getIndexOfRefraction(const Vec3f& point = Vec3f()) const = 0;
  virtual void glSetMaterial(void) const = 0;
  virtual Vec3f Shade(const Ray& ray, const Hit& hit, const Vec3f& dirToLight, const Vec3f& lightColor) const = 0;

protected:

  // REPRESENTATION
  Vec3f diffuseColor;
  
};

class PhongMaterial: public Material 
{
public:
	PhongMaterial(const Vec3f& diffuseColor, const Vec3f& specularColor, float exponent, const Vec3f& reflectiveColor, const Vec3f& transparentColor, float indexOfRefraction);

	Vec3f getSpecularColor() const { return specularColor; }
	Vec3f getReflectiveColor(const Vec3f& point = Vec3f()) const { return reflectiveColor; }
	Vec3f getTransparentColor(const Vec3f& point = Vec3f()) const { return transparentColor; }
	float getIndexOfRefraction(const Vec3f& point = Vec3f()) const { return indexOfRefraction; }
	void glSetMaterial(void) const;
	Vec3f Shade(const Ray& ray, const Hit& hit, const Vec3f& dirToLight, const Vec3f& lightColor) const;

private:
    Vec3f specularColor;
	Vec3f reflectiveColor;
	Vec3f transparentColor;
	float exponent;
	float indexOfRefraction;
};

// Materials refer to other scene materials without owning them. The parser
// transfers ownership of the optional texture matrix to this object.
class ProceduralMaterial : public Material {
public:
    ProceduralMaterial(Matrix* m, Material* first, Material* second);
    ~ProceduralMaterial() override;
    Vec3f getDiffuseColor(const Vec3f& point = Vec3f()) const override;
    Vec3f getReflectiveColor(const Vec3f& point = Vec3f()) const override;
    Vec3f getTransparentColor(const Vec3f& point = Vec3f()) const override;
    float getIndexOfRefraction(const Vec3f& point = Vec3f()) const override;
    void glSetMaterial() const override;
    Vec3f Shade(const Ray& ray, const Hit& hit, const Vec3f& dirToLight,
                const Vec3f& lightColor) const override;
protected:
    Vec3f texturePoint(const Vec3f& worldPoint) const;
    virtual float blendWeight(const Vec3f& worldPoint) const = 0;
    Matrix* textureMatrix;
    Material* mat1;
    Material* mat2;
};

class Checkerboard : public ProceduralMaterial {
public:
    Checkerboard(Matrix* m, Material* first, Material* second)
        : ProceduralMaterial(m, first, second) {}
protected:
    float blendWeight(const Vec3f& point) const override;
};
// Accept either spelling used by the assignment and its supplied parser.
typedef Checkerboard CheckerBoard;

class Noise : public ProceduralMaterial {
public:
    Noise(Matrix* m, Material* first, Material* second, int octaves);
protected:
    float noiseSum(const Vec3f& texturePosition) const;
    float blendWeight(const Vec3f& point) const override;
    int octaves;
};

class Marble : public Noise {
public:
    Marble(Matrix* m, Material* first, Material* second, int octaves,
           float frequency, float amplitude);
protected:
    float blendWeight(const Vec3f& point) const override;
    float frequency;
    float amplitude;
};

// Required by the supplied assignment7 logo scene.
class Wood : public Marble {
public:
    Wood(Matrix* m, Material* first, Material* second, int octaves,
         float frequency, float amplitude)
        : Marble(m, first, second, octaves, frequency, amplitude) {}
protected:
    float blendWeight(const Vec3f& point) const override;
};

#endif
