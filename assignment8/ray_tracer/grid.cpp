#include "grid.h"

#include "rayTree.h"
#include "object3dvector.h"
#include "material.h"
#include "hit.h"
#include "transform.h"
#include "raytracing_stats.h"

#include <windows.h>
#include <GL/gl.h>

#include <assert.h>
#include <math.h>
#include <float.h>

Grid::Grid(BoundingBox *bb, int _nx, int _ny, int _nz)
{
    assert(_nx > 0 && _ny > 0 && _nz > 0);
    nx = _nx;
    ny = _ny;
    nz = _nz;
    Vec3f gmin = bb != nullptr ? bb->getMin() : Vec3f(-1, -1, -1);
    Vec3f gmax = bb != nullptr ? bb->getMax() : Vec3f(1, 1, 1);
    // Planar scenes still need nonzero cell widths for DDA traversal.
    float padding = max2(1.0f, (gmax - gmin).Length()) * 1e-5f;
    Vec3f pad(gmin.x() == gmax.x() ? padding : 0.0f,
              gmin.y() == gmax.y() ? padding : 0.0f,
              gmin.z() == gmax.z() ? padding : 0.0f);
    gmin -= pad;
    gmax += pad;
    boundingBox = new BoundingBox(gmin, gmax);
    nl = (gmax.x() - gmin.x()) / nx;
    nh = (gmax.y() - gmin.y()) / ny;
    nw = (gmax.z() - gmin.z()) / nz;
    cells = new Object3DVector*[nx * ny * nz];
    for (int t = 0; t < nx * ny * nz; t++)
        cells[t] = NULL;
    for (int t = 0; t < CELL_MAT_NUM; t++) {
        float r = 1, g = 1, b = 1;
        if (t > 0) {
            float h = (320.0f - 20.0f * t) / 60.0f;
            if (h < 0) h = 0;
            int hi = (int)h;
            float f = h - hi;
            // The sample palette uses 0.3/0.7 intermediate components.
            f = floor(f * 10.0f + 0.5f) / 10.0f;
            r = 0; g = 0; b = 0;
            if (hi == 0) { r = 1; g = f; }
            else if (hi == 1) { r = 1 - f; g = 1; }
            else if (hi == 2) { g = 1; b = f; }
            else if (hi == 3) { g = 1 - f; b = 1; }
            else if (hi == 4) { r = f; b = 1; }
            else { r = 1; b = 1 - f; }
        }
        cell_materials[t] = new PhongMaterial(Vec3f(r, g, b), Vec3f(0, 0, 0), 1,
                                               Vec3f(0, 0, 0), Vec3f(0, 0, 0), 1);
    }
    march_materials[0] = new PhongMaterial(Vec3f(1, 1, 1), Vec3f(0, 0, 0), 1,
                                           Vec3f(0, 0, 0), Vec3f(0, 0, 0), 1);
    for (int t = 1; t < CELL_MAT_NUM; t++) {
        float h = 5.0f * (float)(CELL_MAT_NUM - 1 - t) / (float)(CELL_MAT_NUM - 2);
        int hi = (int)h;
        float f = h - hi;
        float r = 0, g = 0, b = 0;
        if (hi == 0) { r = 1; g = f; }
        else if (hi == 1) { r = 1 - f; g = 1; }
        else if (hi == 2) { g = 1; b = f; }
        else if (hi == 3) { g = 1 - f; b = 1; }
        else if (hi == 4) { r = f; b = 1; }
        else { r = 1; b = 1 - f; }
        march_materials[t] = new PhongMaterial(Vec3f(r, g, b), Vec3f(0, 0, 0), 1,
                                               Vec3f(0, 0, 0), Vec3f(0, 0, 0), 1);
    }
}

Grid::~Grid()
{
    for (int t = 0; t < nx * ny * nz; t++)
        if (cells[t] != NULL) delete cells[t];
    delete [] cells;
    for (Object3D* object : transformed_objects) {
        delete object->getBoundingBox();
        delete object;
    }
    delete boundingBox;
    for (int t = 0; t < CELL_MAT_NUM; t++)
        delete cell_materials[t];
    for (int t = 0; t < CELL_MAT_NUM; t++)
        delete march_materials[t];
}

Object3DVector *Grid::getCellObjects(int i, int j, int k) const
{
    if (i < 0 || i >= nx || j < 0 || j >= ny || k < 0 || k >= nz)
        return NULL;
    return cells[i + j * nx + k * nx * ny];
}

Material *Grid::getCellMaterial(int count)
{
    int idx = count - 1;
    if (idx < 0) idx = 0;
    if (idx >= CELL_MAT_NUM) idx = CELL_MAT_NUM - 1;
    return cell_materials[idx];
}

void Grid::setCell(int i, int j, int k, Object3D *obj)
{
    assert(i >= 0 && i < nx && j >= 0 && j < ny && k >= 0 && k < nz);
    int idx = i + j * nx + k * nx * ny;
    if (cells[idx] == NULL)
        cells[idx] = new Object3DVector();
    cells[idx]->addObject(obj);
}

void Grid::insertIntoCellsWithinBounds(const Vec3f &bmin, const Vec3f &bmax, Object3D *obj)
{
    Vec3f gmin = boundingBox->getMin();
    Vec3f gmax = boundingBox->getMax();
    if (bmax.x() < gmin.x() || bmin.x() > gmax.x() ||
        bmax.y() < gmin.y() || bmin.y() > gmax.y() ||
        bmax.z() < gmin.z() || bmin.z() > gmax.z())
        return;
    int i0 = (int)floor((bmin.x() - gmin.x()) / nl);
    int i1 = (int)floor((bmax.x() - gmin.x()) / nl);
    int j0 = (int)floor((bmin.y() - gmin.y()) / nh);
    int j1 = (int)floor((bmax.y() - gmin.y()) / nh);
    int k0 = (int)floor((bmin.z() - gmin.z()) / nw);
    int k1 = (int)floor((bmax.z() - gmin.z()) / nw);
    if (i0 < 0) i0 = 0;
    if (i0 > nx - 1) i0 = nx - 1;
    if (i1 > nx - 1) i1 = nx - 1;
    if (j0 < 0) j0 = 0;
    if (j0 > ny - 1) j0 = ny - 1;
    if (j1 > ny - 1) j1 = ny - 1;
    if (k0 < 0) k0 = 0;
    // A zero-thickness primitive on gmax belongs to the final cell.
    if (k0 > nz - 1) k0 = nz - 1;
    if (k1 > nz - 1) k1 = nz - 1;
    for (int i = i0; i <= i1; i++)
        for (int j = j0; j <= j1; j++)
            for (int k = k0; k <= k1; k++)
                setCell(i, j, k, obj);
}

MarchingInfo::MarchingInfo()
{
    tmin = 0;
    i = -1;
    j = -1;
    k = -1;
    t_next_x = FLT_MAX;
    t_next_y = FLT_MAX;
    t_next_z = FLT_MAX;
    d_tx = FLT_MAX;
    d_ty = FLT_MAX;
    d_tz = FLT_MAX;
    sign_x = 1;
    sign_y = 1;
    sign_z = 1;
    normal = Vec3f(0, 0, 0);
}

void MarchingInfo::nextCell(bool countStatistics)
{
    if (countStatistics) RayTracingStats::IncrementNumGridCellsTraversed();
    float t = getNextT();
    tmin = t;
    // Cross all tied boundaries together; cells touched only along an edge
    // or corner have no ray interval and must not produce a spurious hit.
    bool x = t_next_x == t, y = t_next_y == t, z = t_next_z == t;
    if (x) { i += sign_x; t_next_x += d_tx; }
    if (y) { j += sign_y; t_next_y += d_ty; }
    if (z) { k += sign_z; t_next_z += d_tz; }
    if (x) normal = Vec3f((float)-sign_x, 0, 0);
    else if (y) normal = Vec3f(0, (float)-sign_y, 0);
    else normal = Vec3f(0, 0, (float)-sign_z);
}

Object3D* Grid::makeGridObject(Object3D* primitive, Matrix* matrix)
{
    if (matrix == nullptr) return primitive;
    Transform* wrapper = new Transform(*matrix, primitive);
    transformed_objects.push_back(wrapper);
    return wrapper;
}

void Grid::addInfiniteObject(Object3D* object)
{
    infinite_objects.addObject(object);
}

bool Grid::intersectObjects(const Ray& r, Hit& h, float tmin)
{
    bool found = false;
    // Infinite objects may be hit before the grid, after it, or by rays that
    // miss the grid entirely, so always test them using the same Hit bound.
    for (int n = 0; n < infinite_objects.getNumObjects(); ++n)
        if (infinite_objects.getObject(n)->intersect(r, h, tmin)) found = true;

    MarchingInfo mi;
    initializeRayMarch(mi, r, tmin);
    while (mi.getI() >= 0 && mi.getI() < nx &&
           mi.getJ() >= 0 && mi.getJ() < ny &&
           mi.getK() >= 0 && mi.getK() < nz) {
        if (mi.getTMin() >= h.getT()) return found;
        Object3DVector* objects = getCellObjects(mi.getI(), mi.getJ(), mi.getK());
        if (objects != nullptr) {
            for (int n = 0; n < objects->getNumObjects(); ++n)
                if (objects->getObject(n)->intersect(r, h, tmin)) found = true;
        }
        // Keep future intersections, but do not stop before marching through
        // every cell that could contain an even closer intersection.
        if (found && h.getT() < mi.getNextT()) return true;
        mi.nextCell();
    }
    return found;
}

void Grid::initializeRayMarch(MarchingInfo &mi, const Ray &r, float tmin) const
{
    Vec3f gmin = boundingBox->getMin();
    Vec3f gmax = boundingBox->getMax();
    Vec3f o = r.getOrigin();
    Vec3f d = r.getDirection();

    float t_lo[3];
    float t_hi[3];

    if (d.x() == 0.0f) {
        if (o.x() < gmin.x() || o.x() > gmax.x()) return;
        t_lo[0] = -FLT_MAX;
        t_hi[0] = FLT_MAX;
    } else {
        float a = (gmin.x() - o.x()) / d.x();
        float b = (gmax.x() - o.x()) / d.x();
        t_lo[0] = min2(a, b);
        t_hi[0] = max2(a, b);
    }
    if (d.y() == 0.0f) {
        if (o.y() < gmin.y() || o.y() > gmax.y()) return;
        t_lo[1] = -FLT_MAX;
        t_hi[1] = FLT_MAX;
    } else {
        float a = (gmin.y() - o.y()) / d.y();
        float b = (gmax.y() - o.y()) / d.y();
        t_lo[1] = min2(a, b);
        t_hi[1] = max2(a, b);
    }
    if (d.z() == 0.0f) {
        if (o.z() < gmin.z() || o.z() > gmax.z()) return;
        t_lo[2] = -FLT_MAX;
        t_hi[2] = FLT_MAX;
    } else {
        float a = (gmin.z() - o.z()) / d.z();
        float b = (gmax.z() - o.z()) / d.z();
        t_lo[2] = min2(a, b);
        t_hi[2] = max2(a, b);
    }

    float t_enter = max2(t_lo[0], max2(t_lo[1], t_lo[2]));
    float t_exit = min2(t_hi[0], min2(t_hi[1], t_hi[2]));
    if (t_enter > t_exit || t_exit < tmin) return;

    float t_start = max2(t_enter, tmin);
    Vec3f p = r.pointAtParameter(t_start);

    int ci = (int)floor((p.x() - gmin.x()) / nl);
    int cj = (int)floor((p.y() - gmin.y()) / nh);
    int ck = (int)floor((p.z() - gmin.z()) / nw);
    if (d.x() < 0 && ci > 0 && p.x() == gmin.x() + ci * nl) --ci;
    if (d.y() < 0 && cj > 0 && p.y() == gmin.y() + cj * nh) --cj;
    if (d.z() < 0 && ck > 0 && p.z() == gmin.z() + ck * nw) --ck;
    if (ci < 0) ci = 0;
    if (ci > nx - 1) ci = nx - 1;
    if (cj < 0) cj = 0;
    if (cj > ny - 1) cj = ny - 1;
    if (ck < 0) ck = 0;
    if (ck > nz - 1) ck = nz - 1;

    int sign_x = d.x() >= 0 ? 1 : -1;
    int sign_y = d.y() >= 0 ? 1 : -1;
    int sign_z = d.z() >= 0 ? 1 : -1;

    float t_next_x, t_next_y, t_next_z;
    float d_tx, d_ty, d_tz;
    if (d.x() == 0.0f) {
        t_next_x = FLT_MAX;
        d_tx = FLT_MAX;
    } else {
        float boundary = sign_x > 0 ? gmin.x() + (ci + 1) * nl : gmin.x() + ci * nl;
        t_next_x = (boundary - o.x()) / d.x();
        d_tx = fabs(nl / d.x());
    }
    if (d.y() == 0.0f) {
        t_next_y = FLT_MAX;
        d_ty = FLT_MAX;
    } else {
        float boundary = sign_y > 0 ? gmin.y() + (cj + 1) * nh : gmin.y() + cj * nh;
        t_next_y = (boundary - o.y()) / d.y();
        d_ty = fabs(nh / d.y());
    }
    if (d.z() == 0.0f) {
        t_next_z = FLT_MAX;
        d_tz = FLT_MAX;
    } else {
        float boundary = sign_z > 0 ? gmin.z() + (ck + 1) * nw : gmin.z() + ck * nw;
        t_next_z = (boundary - o.z()) / d.z();
        d_tz = fabs(nw / d.z());
    }

    Vec3f normal;
    if (t_enter == t_lo[0]) normal = Vec3f((float)-sign_x, 0, 0);
    else if (t_enter == t_lo[1]) normal = Vec3f(0, (float)-sign_y, 0);
    else normal = Vec3f(0, 0, (float)-sign_z);

    mi.setTMin(t_start);
    mi.setCell(ci, cj, ck);
    mi.setNextT(t_next_x, t_next_y, t_next_z);
    mi.setDt(d_tx, d_ty, d_tz);
    mi.setSign(sign_x, sign_y, sign_z);
    mi.setNormal(normal);
}

bool Grid::intersect(const Ray &r, Hit &h, float tmin)
{
    MarchingInfo mi;
    initializeRayMarch(mi, r, tmin);
    if (mi.getI() < 0) return false;

    MarchingInfo count = mi;
    int total = 0;
    while (count.getI() >= 0 && count.getI() < nx &&
           count.getJ() >= 0 && count.getJ() < ny &&
           count.getK() >= 0 && count.getK() < nz) {
        total++;
        if (getCellObjects(count.getI(), count.getJ(), count.getK()) != NULL)
            break;
        count.nextCell(false);
    }
    if (total == 0) return false;

    int step = 0;
    while (mi.getI() >= 0 && mi.getI() < nx &&
           mi.getJ() >= 0 && mi.getJ() < ny &&
           mi.getK() >= 0 && mi.getK() < nz) {
        addHitCellFaces(mi.getI(), mi.getJ(), mi.getK(), total, step);
        addEnteredFace(mi.getI(), mi.getJ(), mi.getK(), mi.getNormal(), total, step);
        Object3DVector *objs = getCellObjects(mi.getI(), mi.getJ(), mi.getK());
        if (objs != NULL) {
            if (mi.getTMin() < h.getT()) {
                h.set(mi.getTMin(), getCellMaterial(objs->getNumObjects()),
                      mi.getNormal(), r);
                return true;
            }
            return false;
        }
        step++;
        mi.nextCell();
    }
    return false;
}

Material *Grid::getMarchMaterial(int total_steps, int step)
{
    int idx = (CELL_MAT_NUM - 1) * step / max2(total_steps - 1, 1);
    if (idx < 0) idx = 0;
    if (idx > CELL_MAT_NUM - 1) idx = CELL_MAT_NUM - 1;
    return march_materials[idx];
}

Vec3f Grid::getCellCenter(int i, int j, int k) const
{
    Vec3f gmin = boundingBox->getMin();
    return Vec3f(gmin.x() + (i + 0.5f) * nl,
                 gmin.y() + (j + 0.5f) * nh,
                 gmin.z() + (k + 0.5f) * nw);
}

float Grid::getCellHalfDiagonal() const
{
    return (float)sqrt(0.25f * (nl * nl + nh * nh + nw * nw));
}

BoundingBox Grid::getCellBox(int i, int j, int k) const
{
    Vec3f gmin = boundingBox->getMin();
    Vec3f mn(gmin.x() + i * nl, gmin.y() + j * nh, gmin.z() + k * nw);
    return BoundingBox(mn, mn + Vec3f(nl, nh, nw));
}

void Grid::getCellRange(const Vec3f &bmin, const Vec3f &bmax,
                        int &i0, int &i1, int &j0, int &j1, int &k0, int &k1) const
{
    Vec3f gmin = boundingBox->getMin();
    Vec3f gmax = boundingBox->getMax();
    i0 = (int)floor((bmin.x() - gmin.x()) / nl);
    i1 = (int)floor((bmax.x() - gmin.x()) / nl);
    j0 = (int)floor((bmin.y() - gmin.y()) / nh);
    j1 = (int)floor((bmax.y() - gmin.y()) / nh);
    k0 = (int)floor((bmin.z() - gmin.z()) / nw);
    k1 = (int)floor((bmax.z() - gmin.z()) / nw);
    if (i0 < 0) i0 = 0;
    if (i1 > nx - 1) i1 = nx - 1;
    if (j0 < 0) j0 = 0;
    if (j1 > ny - 1) j1 = ny - 1;
    if (k0 < 0) k0 = 0;
    if (k1 > nz - 1) k1 = nz - 1;
}

void Grid::addHitCellFaces(int i, int j, int k, int total_steps, int step)
{
    Vec3f gmin = boundingBox->getMin();
    float x0 = gmin.x() + i * nl;
    float y0 = gmin.y() + j * nh;
    float z0 = gmin.z() + k * nw;
    float x1 = x0 + nl;
    float y1 = y0 + nh;
    float z1 = z0 + nw;
    Material *m = getMarchMaterial(total_steps, step);

    RayTree::AddHitCellFace(Vec3f(x0, y0, z0), Vec3f(x0, y0, z1), Vec3f(x0, y1, z1), Vec3f(x0, y1, z0), Vec3f(-1, 0, 0), m);
    RayTree::AddHitCellFace(Vec3f(x1, y0, z0), Vec3f(x1, y1, z0), Vec3f(x1, y1, z1), Vec3f(x1, y0, z1), Vec3f(1, 0, 0), m);
    RayTree::AddHitCellFace(Vec3f(x0, y0, z0), Vec3f(x1, y0, z0), Vec3f(x1, y0, z1), Vec3f(x0, y0, z1), Vec3f(0, -1, 0), m);
    RayTree::AddHitCellFace(Vec3f(x0, y1, z0), Vec3f(x0, y1, z1), Vec3f(x1, y1, z1), Vec3f(x1, y1, z0), Vec3f(0, 1, 0), m);
    RayTree::AddHitCellFace(Vec3f(x0, y0, z0), Vec3f(x0, y1, z0), Vec3f(x1, y1, z0), Vec3f(x1, y0, z0), Vec3f(0, 0, -1), m);
    RayTree::AddHitCellFace(Vec3f(x0, y0, z1), Vec3f(x1, y0, z1), Vec3f(x1, y1, z1), Vec3f(x0, y1, z1), Vec3f(0, 0, 1), m);
}

void Grid::addEnteredFace(int i, int j, int k, const Vec3f &normal, int total_steps, int step)
{
    Vec3f gmin = boundingBox->getMin();
    float x0 = gmin.x() + i * nl;
    float y0 = gmin.y() + j * nh;
    float z0 = gmin.z() + k * nw;
    float x1 = x0 + nl;
    float y1 = y0 + nh;
    float z1 = z0 + nw;
    Material *m = getMarchMaterial(total_steps, step);

    if (normal.x() < 0)
        RayTree::AddEnteredFace(Vec3f(x0, y0, z0), Vec3f(x0, y0, z1), Vec3f(x0, y1, z1), Vec3f(x0, y1, z0), Vec3f(-1, 0, 0), m);
    else if (normal.x() > 0)
        RayTree::AddEnteredFace(Vec3f(x1, y0, z0), Vec3f(x1, y1, z0), Vec3f(x1, y1, z1), Vec3f(x1, y0, z1), Vec3f(1, 0, 0), m);
    else if (normal.y() < 0)
        RayTree::AddEnteredFace(Vec3f(x0, y0, z0), Vec3f(x1, y0, z0), Vec3f(x1, y0, z1), Vec3f(x0, y0, z1), Vec3f(0, -1, 0), m);
    else if (normal.y() > 0)
        RayTree::AddEnteredFace(Vec3f(x0, y1, z0), Vec3f(x0, y1, z1), Vec3f(x1, y1, z1), Vec3f(x1, y1, z0), Vec3f(0, 1, 0), m);
    else if (normal.z() < 0)
        RayTree::AddEnteredFace(Vec3f(x0, y0, z0), Vec3f(x0, y1, z0), Vec3f(x1, y1, z0), Vec3f(x1, y0, z0), Vec3f(0, 0, -1), m);
    else
        RayTree::AddEnteredFace(Vec3f(x0, y0, z1), Vec3f(x1, y0, z1), Vec3f(x1, y1, z1), Vec3f(x0, y1, z1), Vec3f(0, 0, 1), m);
}

void Grid::paint(void)
{
    Vec3f gmin = boundingBox->getMin();
    for (int i = 0; i < nx; i++)
        for (int j = 0; j < ny; j++)
            for (int k = 0; k < nz; k++) {
                Object3DVector *objs = getCellObjects(i, j, k);
                if (objs == NULL) continue;
                getCellMaterial(objs->getNumObjects())->glSetMaterial();
                float x0 = gmin.x() + i * nl;
                float y0 = gmin.y() + j * nh;
                float z0 = gmin.z() + k * nw;
                float x1 = x0 + nl;
                float y1 = y0 + nh;
                float z1 = z0 + nw;
                glBegin(GL_QUADS);
                glNormal3f(-1, 0, 0);
                glVertex3f(x0, y0, z0);
                glVertex3f(x0, y0, z1);
                glVertex3f(x0, y1, z1);
                glVertex3f(x0, y1, z0);
                glNormal3f(1, 0, 0);
                glVertex3f(x1, y0, z0);
                glVertex3f(x1, y1, z0);
                glVertex3f(x1, y1, z1);
                glVertex3f(x1, y0, z1);
                glNormal3f(0, -1, 0);
                glVertex3f(x0, y0, z0);
                glVertex3f(x1, y0, z0);
                glVertex3f(x1, y0, z1);
                glVertex3f(x0, y0, z1);
                glNormal3f(0, 1, 0);
                glVertex3f(x0, y1, z0);
                glVertex3f(x0, y1, z1);
                glVertex3f(x1, y1, z1);
                glVertex3f(x1, y1, z0);
                glNormal3f(0, 0, -1);
                glVertex3f(x0, y0, z0);
                glVertex3f(x0, y1, z0);
                glVertex3f(x1, y1, z0);
                glVertex3f(x1, y0, z0);
                glNormal3f(0, 0, 1);
                glVertex3f(x0, y0, z1);
                glVertex3f(x1, y0, z1);
                glVertex3f(x1, y1, z1);
                glVertex3f(x0, y1, z1);
                glEnd();
            }
}
