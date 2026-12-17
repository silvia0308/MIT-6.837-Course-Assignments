#include <stdio.h>
#include <chrono>
#include "raytracing_stats.h"

int RayTracingStats::width;
int RayTracingStats::height;
BoundingBox* RayTracingStats::bbox;
int RayTracingStats::num_x;
int RayTracingStats::num_y;
int RayTracingStats::num_z;
unsigned long long RayTracingStats::start_time;
unsigned long long RayTracingStats::num_nonshadow_rays;
unsigned long long RayTracingStats::num_shadow_rays;
unsigned long long RayTracingStats::num_intersections;
unsigned long long RayTracingStats::num_grid_cells_traversed;

namespace {
unsigned long long nowMicroseconds() {
    return static_cast<unsigned long long>(
        std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
}
}

void RayTracingStats::Initialize(int w, int h, BoundingBox* box,
                                 int nx, int ny, int nz) {
    width = w;
    height = h;
    bbox = box;
    num_x = nx;
    num_y = ny;
    num_z = nz;
    start_time = nowMicroseconds();
    num_nonshadow_rays = num_shadow_rays = num_intersections = 0;
    num_grid_cells_traversed = 0;
}

void RayTracingStats::PrintStatistics() {
    const double elapsed = (nowMicroseconds() - start_time) / 1000000.0;
    const unsigned long long pixels = static_cast<unsigned long long>(width) * height;
    const unsigned long long rays = num_nonshadow_rays + num_shadow_rays;
    const unsigned long long cells = static_cast<unsigned long long>(num_x) * num_y * num_z;
    printf("********************************************\n");
    printf("RAY TRACING STATISTICS\n");
    printf("  total time                 %.6f seconds\n", elapsed);
    printf("  num pixels                 %llu (%dx%d)\n", pixels, width, height);
    printf("  scene bounds               ");
    if (bbox != nullptr) bbox->Print(); else printf("NULL\n");
    printf("  num grid cells             ");
    if (num_x > 0) printf("%llu (%dx%dx%d)\n", cells, num_x, num_y, num_z);
    else printf("NULL\n");
    printf("  num non-shadow rays        %llu\n", num_nonshadow_rays);
    printf("  num shadow rays            %llu\n", num_shadow_rays);
    printf("  total intersections        %llu\n", num_intersections);
    printf("  total cells traversed      %llu\n", num_grid_cells_traversed);
    printf("  rays per second            %.2f\n", elapsed > 0 ? rays / elapsed : 0.0);
    printf("  rays per pixel             %.2f\n", pixels > 0 ? double(rays) / pixels : 0.0);
    printf("  intersections per ray      %.2f\n", rays > 0 ? double(num_intersections) / rays : 0.0);
    printf("  cells traversed per ray    %.2f\n", rays > 0 ? double(num_grid_cells_traversed) / rays : 0.0);
    printf("********************************************\n");
}
