#include <GL/glut.h>
#include "curve.h"
#include "arg_parser.h"

void Curve::moveControlPoint(int i, float x, float y) {
    if (i >= 0 && i < getNumVertices()) vertices[i].Set(x,y,vertices[i].z());
}
void BSplineCurve::addControlPoint(int i, float x, float y) {
    if (i >= 0 && i <= getNumVertices()) vertices.insert(vertices.begin()+i, Vec3f(x,y,0));
}
void BSplineCurve::deleteControlPoint(int i) {
    if (getNumVertices() > 4 && i >= 0 && i < getNumVertices()) vertices.erase(vertices.begin()+i);
}
Vec3f BezierCurve::evaluate(int segment, float t) const {
    int i = segment*3;
    float s = 1-t;
    return vertices[i]*(s*s*s) + vertices[i+1]*(3*s*s*t)
         + vertices[i+2]*(3*s*t*t) + vertices[i+3]*(t*t*t);
}
Vec3f BSplineCurve::evaluate(int i, float t) const {
    float s=1-t, t2=t*t, t3=t2*t;
    return (vertices[i]*(s*s*s) + vertices[i+1]*(3*t3-6*t2+4)
         + vertices[i+2]*(-3*t3+3*t2+3*t+1) + vertices[i+3]*t3)*(1.0f/6);
}
void Curve::Paint(ArgParser *args) {
    glDisable(GL_LIGHTING);
    glLineWidth(1); glColor3f(0,0,1);
    glBegin(GL_LINE_STRIP);
    for (const auto &p : vertices) glVertex3f(p.x(),p.y(),p.z());
    glEnd();
    glLineWidth(3); glColor3f(0,1,0);
    for (int s=0; s<getNumSegments(); ++s) {
        glBegin(GL_LINE_STRIP);
        for (int j=0; j<=args->curve_tessellation; ++j) {
            Vec3f p=evaluate(s,float(j)/args->curve_tessellation);
            glVertex3f(p.x(),p.y(),p.z());
        }
        glEnd();
    }
    glPointSize(5); glColor3f(1,0,0);
    glBegin(GL_POINTS);
    for (const auto &p : vertices) glVertex3f(p.x(),p.y(),p.z());
    glEnd();
}
void Curve::write(FILE *file, const char *type, const std::vector<Vec3f> &points) {
    fprintf(file,"%s\nnum_vertices %d\n",type,int(points.size()));
    for (const auto &p : points) fprintf(file,"%.9g %.9g %.9g\n",p.x(),p.y(),p.z());
}
void BezierCurve::OutputBezier(FILE *file) { write(file,"bezier",vertices); }
void BSplineCurve::OutputBSpline(FILE *file) { write(file,"bspline",vertices); }
void BezierCurve::OutputBSpline(FILE *file) {
    if (vertices.size()!=4) {
        fprintf(stderr,"Conversion requires four points; saving original Bezier curve.\n");
        OutputBezier(file); return;
    }
    // G_bspline = G_bezier B_bezier inverse(B_bspline).
    const auto &p=vertices;
    std::vector<Vec3f> q={p[0]*6-p[1]*7+p[2]*2,
                         p[1]*2-p[2], p[2]*2-p[1],
                         p[1]*2-p[2]*7+p[3]*6};
    write(file,"bspline",q);
}
void BSplineCurve::OutputBezier(FILE *file) {
    if (vertices.size()!=4) {
        fprintf(stderr,"Conversion requires four points; saving original BSpline curve.\n");
        OutputBSpline(file); return;
    }
    const auto &p=vertices;
    std::vector<Vec3f> q={(p[0]+p[1]*4+p[2])*(1.0f/6),
                         (p[1]*2+p[2])*(1.0f/3),
                         (p[1]+p[2]*2)*(1.0f/3),
                         (p[1]+p[2]*4+p[3])*(1.0f/6)};
    write(file,"bezier",q);
}
