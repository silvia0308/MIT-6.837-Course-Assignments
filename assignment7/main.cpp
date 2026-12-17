#include "image.h"
#include "film.h"
#include "sampler.h"
#include "filter.h"
#include <memory>
#include <filesystem>
#include "ray.h"
#include "hit.h"
#include "camera.h"
#include "scene_parser.h"
#include "ray_tracer.h"
#include "glCanvas.h"
#include "grid.h"
#include "group.h"
#include "raytracing_stats.h"
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <GL/glut.h>

static SceneParser* g_scene = nullptr;
static RayTracer* g_tracer = nullptr;
static Grid* g_grid = nullptr;
static bool print_stats = false;

int width = 100;
int height = 100;

float depth_min = 0.0f;
float depth_max = 1.0f;
const char* depth_file = nullptr;
const char* normal_file = nullptr;

bool shade_back = false;
bool visualize_grid = false;

// sphere.cpp 使用这些全局变量
int theta_steps = 20;
int phi_steps = 10;
bool gouraud = false;

std::string output_path;
std::string depth_path;
std::string normal_path;

static std::unique_ptr<Sampler> sampler;
static std::unique_ptr<Filter> filter;
static int num_samples = 1;
static std::string samples_path, filter_path;
static int sample_zoom = 1, filter_zoom = 1;

void renderScene()
{
    if (output_path.empty() && depth_path.empty() && normal_path.empty() && samples_path.empty() && filter_path.empty()) {
        fprintf(stderr, "No output file specified; use -output to save a render.\n");
        return;
    }

    RayTracingStats::Initialize(width, height, g_scene->getGroup()->getBoundingBox(),
        g_grid != nullptr ? g_grid->getNx() : 0,
        g_grid != nullptr ? g_grid->getNy() : 0,
        g_grid != nullptr ? g_grid->getNz() : 0);

    Camera* camera = g_scene->getCamera();

    Film film(width, height, num_samples);
    Image color_image(width, height);
    Image* depth_image =
        depth_file != nullptr ? new Image(width, height) : nullptr;
    Image* normal_image =
        normal_file != nullptr ? new Image(width, height) : nullptr;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            Hit hit(FLT_MAX, nullptr, Vec3f(0, 0, 0));
            for (int n = 0; n < num_samples; ++n) {
                Vec2f offset = sampler->getSamplePosition(n);
                Vec2f point((x + offset.x()) / width, (y + offset.y()) / height);
                // Match the camera's viewport for rectangular images.
                if (width > height)
                    point.Set(point.x(), (point.y() - 0.5f) * height / width + 0.5f);
                else if (height > width)
                    point.Set((point.x() - 0.5f) * width / height + 0.5f, point.y());
                Ray ray = camera->generateRay(point);
                Vec3f color = g_tracer->traceRay(ray, camera->getTMin(), 0, 1.0f, 1.0f, hit);
                film.setSample(x, y, n, offset, color);
            }

            const bool intersected = hit.getMaterial() != nullptr;

            if (depth_image != nullptr) {
                float depth = 0.0f;

                if (intersected && depth_max != depth_min) {
                    depth = 1.0f -
                        (hit.getT() - depth_min) /
                        (depth_max - depth_min);

                    if (depth < 0.0f) depth = 0.0f;
                    if (depth > 1.0f) depth = 1.0f;
                }

                depth_image->SetPixel(
                    x, y, Vec3f(depth, depth, depth));
            }

            if (normal_image != nullptr) {
                Vec3f normal_color(0.0f, 0.0f, 0.0f);

                if (intersected) {
                    Vec3f normal = hit.getNormal();
                    normal_color.Set(
                        static_cast<float>(std::fabs(normal.x())),
                        static_cast<float>(std::fabs(normal.y())),
                        static_cast<float>(std::fabs(normal.z())));
                }

                normal_image->SetPixel(x, y, normal_color);
            }
        }
    }

    if (!samples_path.empty())
        film.renderSamples(samples_path.c_str(), sample_zoom);
    if (!filter_path.empty())
        film.renderFilter(filter_path.c_str(), filter_zoom, filter.get());
    if (!output_path.empty()) {
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x)
                color_image.SetPixel(x, y, filter->getColor(x, y, &film));
        color_image.SaveTGA(output_path.c_str());
    }

    if (depth_image != nullptr) {
        depth_image->SaveTGA(depth_path.c_str());
        delete depth_image;
    }

    if (normal_image != nullptr) {
        normal_image->SaveTGA(normal_path.c_str());
        delete normal_image;
    }
    if (print_stats) RayTracingStats::PrintStatistics();
}

void traceRayFunction(float x, float y)
{
    Camera* camera = g_scene->getCamera();
    Ray ray = camera->generateRay(Vec2f(x, y));
    Hit hit(FLT_MAX, nullptr, Vec3f(0.0f, 0.0f, 0.0f));

    g_tracer->traceRay(
        ray,
        camera->getTMin(),
        0,
        1.0f,
        1.0f,
        hit);
}

int main(int argc, char* argv[])
{
    int sample_type = 0, filter_type = 0;
    float filter_size = 0.5f;
    const char* samples_file = nullptr;
    const char* filter_file = nullptr;
    bool gui = false;
    bool shadows = false;
    int max_bounces = 0;
    float cutoff_weight = 0.0f;
    bool grid_requested = false;
    int grid_nx = 0;
    int grid_ny = 0;
    int grid_nz = 0;

    const char* input_file = nullptr;
    const char* output_file = nullptr;

    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "-input")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "-input requires a filename\n");
                return 1;
            }
            input_file = argv[++i];
        }
        else if (!strcmp(argv[i], "-size")) {
            if (i + 2 >= argc) {
                fprintf(stderr, "-size requires width and height\n");
                return 1;
            }
            width = atoi(argv[++i]);
            height = atoi(argv[++i]);
        }
        else if (!strcmp(argv[i], "-output")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "-output requires a filename\n");
                return 1;
            }
            output_file = argv[++i];
        }
        else if (!strcmp(argv[i], "-random_samples") || !strcmp(argv[i], "-uniform_samples") || !strcmp(argv[i], "-jittered_samples")) {
            if (i + 1 >= argc) { fprintf(stderr, "Sampling requires a count\n"); return 1; }
            sample_type = !strcmp(argv[i], "-random_samples") ? 1 : (!strcmp(argv[i], "-uniform_samples") ? 0 : 2);
            num_samples = atoi(argv[++i]);
        }
        else if (!strcmp(argv[i], "-box_filter") || !strcmp(argv[i], "-tent_filter") || !strcmp(argv[i], "-gaussian_filter")) {
            if (i + 1 >= argc) { fprintf(stderr, "Filter requires a radius or sigma\n"); return 1; }
            filter_type = !strcmp(argv[i], "-box_filter") ? 0 : (!strcmp(argv[i], "-tent_filter") ? 1 : 2);
            filter_size = float(atof(argv[++i]));
        }
        else if (!strcmp(argv[i], "-render_samples") || !strcmp(argv[i], "-render_filter")) {
            if (i + 2 >= argc) { fprintf(stderr, "Visualization requires filename and zoom\n"); return 1; }
            bool samples = !strcmp(argv[i], "-render_samples");
            const char* filename = argv[++i];
            int zoom = atoi(argv[++i]);
            if (samples) { samples_file = filename; sample_zoom = zoom; }
            else { filter_file = filename; filter_zoom = zoom; }
        }
        else if (!strcmp(argv[i], "-depth")) {
            if (i + 3 >= argc) {
                fprintf(stderr,
                    "-depth requires min, max, and filename\n");
                return 1;
            }
            depth_min = static_cast<float>(atof(argv[++i]));
            depth_max = static_cast<float>(atof(argv[++i]));
            depth_file = argv[++i];
        }
        else if (!strcmp(argv[i], "-normals")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "-normals requires a filename\n");
                return 1;
            }
            normal_file = argv[++i];
        }
        else if (!strcmp(argv[i], "-shade_back")) {
            shade_back = true;
        }
        else if (!strcmp(argv[i], "-tessellation")) {
            if (i + 2 >= argc) {
                fprintf(stderr,
                    "-tessellation requires two numbers\n");
                return 1;
            }
            theta_steps = atoi(argv[++i]);
            phi_steps = atoi(argv[++i]);
        }
        else if (!strcmp(argv[i], "-gouraud")) {
            gouraud = true;
        }
        else if (!strcmp(argv[i], "-gui")) {
            gui = true;
        }
        else if (!strcmp(argv[i], "-grid")) {
            if (i + 3 >= argc) {
                fprintf(stderr, "-grid requires nx, ny, nz\n");
                return 1;
            }
            grid_requested = true;
            grid_nx = atoi(argv[++i]);
            grid_ny = atoi(argv[++i]);
            grid_nz = atoi(argv[++i]);
        }
        else if (!strcmp(argv[i], "-visualize_grid")) {
            visualize_grid = true;
        }
        else if (!strcmp(argv[i], "-stats")) {
            print_stats = true;
        }
        else if (!strcmp(argv[i], "-shadows")) {
            shadows = true;
        }
        else if (!strcmp(argv[i], "-bounces")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "-bounces requires a number\n");
                return 1;
            }
            max_bounces = atoi(argv[++i]);
        }
        else if (!strcmp(argv[i], "-weight")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "-weight requires a number\n");
                return 1;
            }
            cutoff_weight =
                static_cast<float>(atof(argv[++i]));
        }
        else {
            fprintf(stderr,
                "Unknown command line argument: %s\n", argv[i]);
            return 1;
        }
    }

    if (input_file == nullptr || (!gui && output_file == nullptr && samples_file == nullptr && filter_file == nullptr && depth_file == nullptr && normal_file == nullptr)) {
        fprintf(stderr,
            "Usage: -input scene.txt [-gui] [-output result.tga] "
            "[-size width height] [-shadows] "
            "[-bounces n] [-weight w] [-grid nx ny nz] [-visualize_grid] [-stats]\n"
            "[-random_samples n | -uniform_samples n | -jittered_samples n] "
            "[-box_filter r | -tent_filter r | -gaussian_filter sigma] "
            "[-render_samples file zoom] [-render_filter file zoom]\n");
        return 1;
    }

    if (width <= 0 || height <= 0 ||
        max_bounces < 0 || cutoff_weight < 0.0f) {
        fprintf(stderr, "Invalid size, bounces, or weight\n");
        return 1;
    }

    if ((grid_requested && (grid_nx <= 0 || grid_ny <= 0 || grid_nz <= 0)) ||
        (visualize_grid && !grid_requested)) {
        fprintf(stderr, "-grid requires positive dimensions; -visualize_grid requires -grid\n");
        return 1;
    }

    int side = num_samples > 0 ? int(std::sqrt(float(num_samples))) : 0;
    if (num_samples <= 0 || (sample_type != 1 && side * side != num_samples) ||
        !std::isfinite(filter_size) || filter_size <= 0 || sample_zoom <= 0 || filter_zoom <= 0) {
        fprintf(stderr, "Samples must be positive (a square for uniform/jittered); filter and zoom must be positive\n");
        return 1;
    }
    if (sample_type == 1) sampler.reset(new RandomSampler(num_samples));
    else if (sample_type == 2) sampler.reset(new JitteredSampler(num_samples));
    else sampler.reset(new UniformSampler(num_samples));
    if (filter_type == 1) filter.reset(new TentFilter(filter_size));
    else if (filter_type == 2) filter.reset(new GaussianFilter(filter_size));
    else filter.reset(new BoxFilter(filter_size));

    namespace fs = std::filesystem;
    // Locate the assignment from either its root or a VS build directory.
    fs::path root = fs::current_path();
    while (!fs::exists(root / "inputs") && root.has_parent_path() && root != root.parent_path())
        root = root.parent_path();
    fs::path input_path(input_file);
    if (!fs::exists(input_path)) input_path = root / "inputs" / input_file;
    if (!fs::exists(input_path)) { fprintf(stderr, "Input scene not found: %s\n", input_file); return 1; }
    auto outputPath = [&root](const char* name) -> std::string {
        if (name == nullptr) return "";
        fs::path path(name);
        if (!path.has_parent_path()) path = root / "outputs" / path;
        if (path.has_parent_path()) fs::create_directories(path.parent_path());
        return path.string();
    };
    output_path = outputPath(output_file);
    depth_path = outputPath(depth_file);
    normal_path = outputPath(normal_file);
    samples_path = outputPath(samples_file);
    filter_path = outputPath(filter_file);

    SceneParser scene(input_path.string().c_str());

    Grid* grid = nullptr;
    if (grid_nx > 0 && grid_ny > 0 && grid_nz > 0) {
        BoundingBox* scene_bb = scene.getGroup()->getBoundingBox();
        grid = new Grid(scene_bb, grid_nx, grid_ny, grid_nz);
        scene.getGroup()->insertIntoGrid(grid, nullptr);
    }

    RayTracer tracer(
        &scene, grid, max_bounces, cutoff_weight, shadows, shade_back);

    g_scene = &scene;
    g_tracer = &tracer;
    g_grid = grid;

    if (gui) {
        glutInit(&argc, argv);
        GLCanvas canvas;
        canvas.initialize(&scene, renderScene, traceRayFunction,
            grid, visualize_grid && grid != nullptr);
    }
    else {
        renderScene();
    }

    delete grid;
    return 0;
}
