#ifndef _GRID_H_
#define _GRID_H_

#include "object3d.h"
#include "boundingbox.h"
#include "vectors.h"
#include "ray.h"
#include "object3dvector.h"
#include <vector>

#define CELL_MAT_NUM 32

class Object3DVector;

class MarchingInfo
{
public:
    MarchingInfo();
    void nextCell(bool countStatistics = true);
    float getNextT() const { return min2(t_next_x, min2(t_next_y, t_next_z)); }

    float getTMin() const { return tmin; }
    int getI() const { return i; }
    int getJ() const { return j; }
    int getK() const { return k; }
    const Vec3f& getNormal() const { return normal; }

    void setTMin(float t) { tmin = t; }
    void setCell(int _i, int _j, int _k) { i = _i; j = _j; k = _k; }
    void setNextT(float tx, float ty, float tz) { t_next_x = tx; t_next_y = ty; t_next_z = tz; }
    void setDt(float dtx, float dty, float dtz) { d_tx = dtx; d_ty = dty; d_tz = dtz; }
    void setSign(int sx, int sy, int sz) { sign_x = sx; sign_y = sy; sign_z = sz; }
    void setNormal(const Vec3f& n) { normal = n; }

private:
    float tmin;
    int i, j, k;
    float t_next_x, t_next_y, t_next_z;
    float d_tx, d_ty, d_tz;
    int sign_x, sign_y, sign_z;
    Vec3f normal;
};

class Grid : public Object3D
{
public:
    Grid(BoundingBox *bb, int _nx, int _ny, int _nz);
    ~Grid();

    bool intersect(const Ray &r, Hit &h, float tmin);
    void paint(void);
    bool intersectObjects(const Ray& r, Hit& h, float tmin);
    Object3D* makeGridObject(Object3D* primitive, Matrix* matrix);
    void addInfiniteObject(Object3D* object);

    void setCell(int i, int j, int k, Object3D *obj);
    void insertIntoCellsWithinBounds(const Vec3f &bmin, const Vec3f &bmax, Object3D *obj);
    Object3DVector *getCellObjects(int i, int j, int k) const;
    void initializeRayMarch(MarchingInfo &mi, const Ray &r, float tmin) const;

    int getNx() const { return nx; }
    int getNy() const { return ny; }
    int getNz() const { return nz; }
    Vec3f getCellCenter(int i, int j, int k) const;
    float getCellHalfDiagonal() const;
    BoundingBox getCellBox(int i, int j, int k) const;
    void getCellRange(const Vec3f &bmin, const Vec3f &bmax,
                      int &i0, int &i1, int &j0, int &j1, int &k0, int &k1) const;

protected:
    int nx, ny, nz;
    float nl, nh, nw;
    Object3DVector **cells;
    Object3DVector infinite_objects;
    std::vector<Object3D*> transformed_objects;
    Material *cell_materials[CELL_MAT_NUM];
    Material *march_materials[CELL_MAT_NUM];

    Material *getCellMaterial(int count);
    Material *getMarchMaterial(int total_steps, int step);
    void addHitCellFaces(int i, int j, int k, int total_steps, int step);
    void addEnteredFace(int i, int j, int k, const Vec3f &normal, int total_steps, int step);
};

#endif
