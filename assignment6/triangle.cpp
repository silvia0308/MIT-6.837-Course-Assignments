#include "raytracing_stats.h"
#include "triangle.h"
#include "material.h"
#include "ray.h"
#include "hit.h"
#include "boundingbox.h"
#include "grid.h"
#include "matrix.h"
#include <math.h>
#include <GL/glut.h>

namespace {
const float kIntersectionEpsilon = 1e-6f;
}

Triangle::Triangle(const Vec3f& a, const Vec3f& b, const Vec3f& c, Material* m) : vertex0(a), edge1(b - a), edge2(c - a)
{
    material = m;

    Vec3f::Cross3(normal, edge1, edge2);
    normal.Normalize();

    Vec3f va = vertex0;
    Vec3f vb = vertex0 + edge1;
    Vec3f vc = vertex0 + edge2;
    Vec3f mn(min2(min2(va.x(), vb.x()), vc.x()),
        min2(min2(va.y(), vb.y()), vc.y()),
        min2(min2(va.z(), vb.z()), vc.z()));
    Vec3f mx(max2(max2(va.x(), vb.x()), vc.x()),
        max2(max2(va.y(), vb.y()), vc.y()),
        max2(max2(va.z(), vb.z()), vc.z()));
    boundingBox = new BoundingBox(mn, mx);
}

bool Triangle::intersect(const Ray& ray, Hit& hit, float tmin)
{
    RayTracingStats::IncrementNumIntersections();
    Vec3f pvec;
    Vec3f::Cross3(pvec, ray.getDirection(), edge2);
    float determinant = edge1.Dot3(pvec);
    if (std::fabs(determinant) <= kIntersectionEpsilon) {
        return false;
    }

    float inverse_determinant = 1.0f / determinant;
    Vec3f tvec = ray.getOrigin() - vertex0;
    float u = tvec.Dot3(pvec) * inverse_determinant;
    if (u < 0.0f || u > 1.0f) {
        return false;
    }

    Vec3f qvec;
    Vec3f::Cross3(qvec, tvec, edge1);
    float v = ray.getDirection().Dot3(qvec) * inverse_determinant;
    if (v < 0.0f || u + v > 1.0f) {
        return false;
    }

    float t = edge2.Dot3(qvec) * inverse_determinant;
    if (t < tmin || t >= hit.getT()) {
        return false;
    }

    hit.set(t, material, normal, ray);
    return true;
}

void Triangle::paint()
{
    material->glSetMaterial();  // 必须在 glBegin 之前

    Vec3f v1 = vertex0 + edge1;
    Vec3f v2 = vertex0 + edge2;

    glBegin(GL_TRIANGLES);
    glNormal3f(normal.x(), normal.y(), normal.z());
    glVertex3f(vertex0.x(), vertex0.y(), vertex0.z());
    glVertex3f(v1.x(), v1.y(), v1.z());
    glVertex3f(v2.x(), v2.y(), v2.z());
    glEnd();
}

void Triangle::insertIntoGrid(Grid* g, Matrix* m)
{
    Vec3f v[3] = { vertex0, vertex0 + edge1, vertex0 + edge2 };
    if (m != NULL) {
        m->Transform(v[0]);
        m->Transform(v[1]);
        m->Transform(v[2]);
    }
    Vec3f bmin(min2(min2(v[0].x(), v[1].x()), v[2].x()),
               min2(min2(v[0].y(), v[1].y()), v[2].y()),
               min2(min2(v[0].z(), v[1].z()), v[2].z()));
    Vec3f bmax(max2(max2(v[0].x(), v[1].x()), v[2].x()),
               max2(max2(v[0].y(), v[1].y()), v[2].y()),
               max2(max2(v[0].z(), v[1].z()), v[2].z()));
    // Conservative voxelization: insert into every cell overlapped by the
    // triangle's world-space AABB, matching the sample grid visualization.
    // An exact triangle-box test gives a tighter grid but different cell counts
    // (and therefore different colors) and a different voxel silhouette.
    g->insertIntoCellsWithinBounds(bmin, bmax, g->makeGridObject(this, m));
}
