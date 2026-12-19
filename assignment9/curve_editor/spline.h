#pragma once
#include <cstdio>
#include "vectors.h"
#include "triangle_mesh.h"
class ArgParser;

class Spline {
public:
    virtual ~Spline() = default;
    virtual void Paint(ArgParser *args) = 0;
    virtual void OutputBezier(FILE *file) = 0;
    virtual void OutputBSpline(FILE *file) = 0;
    virtual int getNumVertices() { return 0; }
    virtual Vec3f getVertex(int i) { return Vec3f(0,0,0); }
    virtual void moveControlPoint(int i, float x, float y) {}
    virtual void addControlPoint(int i, float x, float y) {}
    virtual void deleteControlPoint(int i) {}
    virtual TriangleMesh *OutputTriangles(ArgParser *args) { return new TriangleMesh(0,0); }
};
