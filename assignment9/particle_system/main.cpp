#include "glCanvas.h"
#include "parser.h"
#include <GL/glut.h>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char **argv) {
    try {
        const char *input = nullptr, *output = nullptr;
        float refresh = 0.1f, dt = 0.1f, acceleration_scale = 1;
        int integrator_color = 0, draw_vectors = 0, motion_blur = 0, steps = 100;
        int width = 250, height = 250;
        Vec3f camera(0,0,20);
        auto next = [&](int &i) -> const char * {
            if (++i >= argc) throw std::runtime_error("Missing option value");
            return argv[i];
        };
        auto number = [&](int &i) {
            std::string s = next(i); size_t end = 0;
            float n = std::stof(s, &end);
            if (end != s.size() || !std::isfinite(n)) throw std::runtime_error("Invalid number: " + s);
            return n;
        };
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "-input") input = next(i);
            else if (arg == "-refresh") refresh = number(i);
            else if (arg == "-dt") dt = number(i);
            else if (arg == "-draw_vectors") { draw_vectors = 1; acceleration_scale = number(i); }
            else if (arg == "-integrator_color") integrator_color = 1;
            else if (arg == "-motion_blur") motion_blur = 1;
            else if (arg == "-output") output = next(i);
            else if (arg == "-steps") steps = std::stoi(next(i));
            else if (arg == "-size") { width = std::stoi(next(i)); height = std::stoi(next(i)); }
            else if (arg == "-camera") {
                float x = number(i), y = number(i), z = number(i);
                camera = Vec3f(x,y,z);
            } else throw std::runtime_error("Unknown option: " + arg);
        }
        if (!input || dt <= 0 || refresh <= 0 || steps < 0 || width <= 0 || height <= 0 ||
            camera.Length() < 0.1f || (std::abs(camera.x()) + std::abs(camera.z()) < 0.001f))
            throw std::runtime_error("Use -input file with positive -dt, -refresh and valid camera/size");
        if (output) {
            std::filesystem::path path(output);
            if (path.extension() != ".tga") throw std::runtime_error("Output must be .tga");
            if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path());
        }
        Parser parser(input);
        glutInit(&argc, argv);
        GLCanvas::initialize(&parser, refresh, dt, integrator_color, draw_vectors,
                             acceleration_scale, motion_blur, output, steps, camera, width, height);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "particle_system: " << e.what() << '\n';
        return 1;
    }
}
