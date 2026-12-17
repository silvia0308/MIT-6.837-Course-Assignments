#include <filesystem>
#include <string>
#include <GL/glut.h>
#include "arg_parser.h"
#include "spline_parser.h"
#include "glCanvas.h"

int main(int argc,char **argv) {
    ArgParser args(argc,argv);
    namespace fs=std::filesystem;
    if (!args.input_file || args.curve_tessellation<1 || args.revolution_tessellation<3 || args.patch_tessellation<1) {
        fprintf(stderr,"Specify -input and positive tessellations (revolution >= 3).\n"); return 1;
    }
    fs::path root=fs::current_path();
    while(!fs::exists(root/"inputs") && root!=root.parent_path()) root=root.parent_path();
    fs::path input=args.input_file;
    if(!fs::exists(input)) input=root/"inputs"/args.input_file;
    if(!fs::exists(input)) input=root/"outputs"/args.input_file;
    if(!fs::exists(input)) { fprintf(stderr,"Cannot find input: %s\n",args.input_file); return 1; }
    auto path=[&](char *name,bool mesh) {
        if(!name) return std::string();
        fs::path p=name;
        if(!p.has_parent_path()) p=root/(mesh ? "meshes" : "outputs")/p;
        if(p.has_parent_path()) fs::create_directories(p.parent_path());
        return p.string();
    };
    std::string output=path(args.output_file,true), bezier=path(args.output_bezier_file,false),
                bspline=path(args.output_bspline_file,false);
    args.output_file=output.empty()?nullptr:output.data();
    args.output_bezier_file=bezier.empty()?nullptr:bezier.data();
    args.output_bspline_file=bspline.empty()?nullptr:bspline.data();
    SplineParser splines(input.string().c_str());
    if(args.gui) { glutInit(&argc,argv); GLCanvas::initialize(&args,&splines); }
    splines.SaveBezier(&args); splines.SaveBSpline(&args); splines.SaveTriangles(&args);
}
