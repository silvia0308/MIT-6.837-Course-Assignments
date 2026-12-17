#include <cmath>
#include <GL/glut.h>
#include "surface.h"
#include "arg_parser.h"

void SurfaceOfRevolution::OutputBezier(FILE *file) {
    fprintf(file,"surface_of_revolution\n"); curve->OutputBezier(file);
}
void SurfaceOfRevolution::OutputBSpline(FILE *file) {
    fprintf(file,"surface_of_revolution\n"); curve->OutputBSpline(file);
}
TriangleMesh *SurfaceOfRevolution::OutputTriangles(ArgParser *args) {
    int n=args->curve_tessellation, m=args->revolution_tessellation;
    int segments=curve->getNumSegments();
    auto *mesh=new TriangleNet(segments*n,m);
    for (int i=0; i<=segments*n; ++i) {
        int segment=i==segments*n ? segments-1 : i/n;
        float t=float(i-segment*n)/n;
        Vec3f p=curve->evaluate(segment,t);
        for (int j=0; j<=m; ++j) {
            // Reuse angle zero at the seam to avoid floating point cracks.
            float angle=j==m ? 0.0f : 6.28318530718f*j/m;
            float c=std::cos(angle), s=std::sin(angle);
            mesh->SetVertex(i,j,Vec3f(p.x()*c+p.z()*s,p.y(),-p.x()*s+p.z()*c));
        }
    }
    return mesh;
}
static void basis(float t,float b[4]) {
    float s=1-t; b[0]=s*s*s; b[1]=3*s*s*t; b[2]=3*s*t*t; b[3]=t*t*t;
}
Vec3f BezierPatch::evaluate(float t,float s) const {
    float a[4],b[4]; basis(t,a); basis(s,b);
    Vec3f p(0,0,0);
    for (int i=0;i<4;++i) for (int j=0;j<4;++j) p+=vertices[4*i+j]*(a[j]*b[i]);
    return p;
}
TriangleMesh *BezierPatch::OutputTriangles(ArgParser *args) {
    int n=args->patch_tessellation;
    auto *mesh=new TriangleNet(n,n);
    for (int i=0;i<=n;++i) for (int j=0;j<=n;++j)
        mesh->SetVertex(i,j,evaluate(float(i)/n,float(j)/n));
    return mesh;
}
void BezierPatch::OutputBezier(FILE *file) {
    fprintf(file,"bezier_patch\n");
    for (const auto &p:vertices) fprintf(file,"%.9g %.9g %.9g\n",p.x(),p.y(),p.z());
}
void BezierPatch::Paint(ArgParser *args) {
    glDisable(GL_LIGHTING); glColor3f(0,0,1); glLineWidth(1);
    for(int i=0;i<4;++i) for(int axis=0;axis<2;++axis) {
        glBegin(GL_LINE_STRIP);
        for(int j=0;j<4;++j) { const auto &p=vertices[axis ? j*4+i : i*4+j]; glVertex3f(p.x(),p.y(),p.z()); }
        glEnd();
    }
    glColor3f(0,1,0);
    int n=args->patch_tessellation;
    for(int i=0;i<=n;++i) for(int axis=0;axis<2;++axis) {
        glBegin(GL_LINE_STRIP);
        for(int j=0;j<=n;++j) {
            Vec3f p=axis ? evaluate(float(i)/n,float(j)/n) : evaluate(float(j)/n,float(i)/n);
            glVertex3f(p.x(),p.y(),p.z());
        }
        glEnd();
    }
    glColor3f(1,0,0); glPointSize(5); glBegin(GL_POINTS);
    for(const auto &p:vertices) glVertex3f(p.x(),p.y(),p.z());
    glEnd();
}
