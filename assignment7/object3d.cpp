#include "object3d.h"
#include "boundingbox.h"
#include "grid.h"
#include "matrix.h"

void Object3D::insertIntoGrid(Grid *g, Matrix *m)
{
    if (boundingBox == NULL) {
        g->addInfiniteObject(g->makeGridObject(this, m));
        return;
    }
    Vec3f bmin = boundingBox->getMin();
    Vec3f bmax = boundingBox->getMax();
    if (m != NULL) {
        // Generic conservative fallback for transformed primitives, including
        // spheres. Triangles override this using their transformed vertices.
        Vec3f worldMin = bmin;
        m->Transform(worldMin);
        Vec3f worldMax = worldMin;
        for (int a = 0; a < 8; ++a) {
            Vec3f corner((a & 1) ? bmax.x() : bmin.x(),
                         (a & 2) ? bmax.y() : bmin.y(),
                         (a & 4) ? bmax.z() : bmin.z());
            m->Transform(corner);
            worldMin = Vec3f(min2(worldMin.x(), corner.x()),
                             min2(worldMin.y(), corner.y()),
                             min2(worldMin.z(), corner.z()));
            worldMax = Vec3f(max2(worldMax.x(), corner.x()),
                             max2(worldMax.y(), corner.y()),
                             max2(worldMax.z(), corner.z()));
        }
        bmin = worldMin;
        bmax = worldMax;
    }
    g->insertIntoCellsWithinBounds(bmin, bmax, g->makeGridObject(this, m));
}
