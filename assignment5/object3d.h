#ifndef _OBJECT3D_H_
#define _OBJECT3D_H_

class Material;
class Ray;
class Hit;
class BoundingBox;
class Grid;
class Matrix;

class Object3D
{
public:
    Object3D() { boundingBox = nullptr; }
    virtual ~Object3D() {}
    virtual bool intersect(const Ray &r, Hit &h, float tmin) = 0;
    virtual void paint(void) = 0;
    BoundingBox* getBoundingBox() { return boundingBox; }
    virtual void insertIntoGrid(Grid *g, Matrix *m);

protected:
    Material* material;
    BoundingBox* boundingBox;
};

#endif