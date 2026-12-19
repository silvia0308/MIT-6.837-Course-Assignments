#pragma once
#include <vector>
#include "spline.h"

class Curve : public Spline {
public:
    explicit Curve(int n) : vertices(n) {}
    int getNumVertices() override { return int(vertices.size()); }
    Vec3f getVertex(int i) override { return vertices.at(i); }
    void setVertex(int i, const Vec3f &v) { vertices.at(i) = v; }
    void moveControlPoint(int i, float x, float y) override;
    void Paint(ArgParser *args) override;
    virtual int getNumSegments() const = 0;
    virtual Vec3f evaluate(int segment, float t) const = 0;
protected:
    std::vector<Vec3f> vertices;
    void write(FILE *file, const char *type, const std::vector<Vec3f> &points);
};

class BezierCurve : public Curve {
public:
    explicit BezierCurve(int n) : Curve(n) {}
    int getNumSegments() const override { return (int(vertices.size())-1)/3; }
    Vec3f evaluate(int segment, float t) const override;
    void OutputBezier(FILE *file) override;
    void OutputBSpline(FILE *file) override;
    // Insertion/deletion is disabled to preserve complete cubic windows.
};

class BSplineCurve : public Curve {
public:
    explicit BSplineCurve(int n) : Curve(n) {}
    int getNumSegments() const override { return int(vertices.size())-3; }
    Vec3f evaluate(int segment, float t) const override;
    void OutputBezier(FILE *file) override;
    void OutputBSpline(FILE *file) override;
    void addControlPoint(int i, float x, float y) override;
    void deleteControlPoint(int i) override;
};
