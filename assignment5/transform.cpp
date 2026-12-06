#include "transform.h"
#include "ray.h"
#include "hit.h"
#include "boundingbox.h"
#include "grid.h"
#include <GL/glut.h>

Transform::Transform(Matrix& m, Object3D* obj): transform(m), object(obj)
{
    int invertible = m.Inverse(inverse_transform);
    inverse_transform.Transpose(normal_transform);

    BoundingBox* bb = object->getBoundingBox();
    if (bb == nullptr) return;
    Vec3f omin = bb->getMin();
    Vec3f omax = bb->getMax();
    Vec3f vmin = omin;
    transform.Transform(vmin);
    Vec3f vmax = vmin;
    for (int a = 0; a < 8; a++) {
        Vec3f corner((a & 1) ? omax.x() : omin.x(),
            (a & 2) ? omax.y() : omin.y(),
            (a & 4) ? omax.z() : omin.z());
        transform.Transform(corner);
        vmin = Vec3f(min2(vmin.x(), corner.x()), min2(vmin.y(), corner.y()), min2(vmin.z(), corner.z()));
        vmax = Vec3f(max2(vmax.x(), corner.x()), max2(vmax.y(), corner.y()), max2(vmax.z(), corner.z()));
    }
    boundingBox = new BoundingBox(vmin, vmax);
}

bool Transform::intersect(const Ray& ray, Hit& hit, float tmin)
{
    Vec3f object_origin = ray.getOrigin();
    Vec3f object_direction = ray.getDirection();
    inverse_transform.Transform(object_origin);
    inverse_transform.TransformDirection(object_direction);
    Ray object_ray(object_origin, object_direction);

    Hit object_hit(hit);
    if (!object->intersect(object_ray, object_hit, tmin)) {
        return false;
    }

    Vec3f world_normal = object_hit.getNormal();
    normal_transform.TransformDirection(world_normal);
    world_normal.Normalize();

    hit.set(object_hit.getT(), object_hit.getMaterial(), world_normal, ray);
    return true;
}

void Transform::paint()
{
    glPushMatrix();

    float* glMatrix = transform.glGet();
    glMultMatrixf(glMatrix);
    delete[] glMatrix;

    object->paint();

    glPopMatrix();
}

void Transform::insertIntoGrid(Grid* g, Matrix* m)
{
    // Let each primitive compute its bounds after transforming its geometry.
    // Transforming a triangle's local AABB instead produces an oversized box.
    Matrix world = m != nullptr ? (*m) * transform : transform;
    object->insertIntoGrid(g, &world);
}
