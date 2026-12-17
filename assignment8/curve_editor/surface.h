#pragma once
#include <memory>
#include "curve.h"

class Surface : public Spline {};
class SurfaceOfRevolution : public Surface {
public:
    explicit SurfaceOfRevolution(Curve *c) : curve(c) {}
    void Paint(ArgParser *args) override { curve->Paint(args); }
    void OutputBezier(FILE *file) override;
    void OutputBSpline(FILE *file) override;
    int getNumVertices() override { return curve->getNumVertices(); }
    Vec3f getVertex(int i) override { return curve->getVertex(i); }
    void moveControlPoint(int i,float x,float y) override { curve->moveControlPoint(i,x,y); }
    void addControlPoint(int i,float x,float y) override { curve->addControlPoint(i,x,y); }
    void deleteControlPoint(int i) override { curve->deleteControlPoint(i); }
    TriangleMesh *OutputTriangles(ArgParser *args) override;
private:
    std::unique_ptr<Curve> curve;
};
class BezierPatch : public Surface {
public:
    void setVertex(int i,const Vec3f &p) { vertices[i]=p; }
    void Paint(ArgParser *args) override;
    void OutputBezier(FILE *file) override;
    void OutputBSpline(FILE *file) override { OutputBezier(file); }
    TriangleMesh *OutputTriangles(ArgParser *args) override;
    Vec3f evaluate(float t,float s) const;
private:
    Vec3f vertices[16];
};
