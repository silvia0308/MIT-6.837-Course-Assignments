MIT 6.837 Fall 2004 - Assignment 9: Particle Systems

Build and run (Windows / Visual Studio 2022)
------------------------------------------
Open assignment9.sln, select Release | x64, and build.
The solution keeps the assignment8 raytracer and curve_editor projects and adds
particle_system. The existing ../third_party/freeglut installation is reused.

From this assignment9 directory:
  x64\Release\particle_system.exe -input inputs/system9_01_hose.txt -refresh 0.1 -dt 0.1
  x64\Release\particle_system.exe -input inputs/system9_05_circle_midpoint.txt -refresh 0.05 -dt 0.05 -integrator_color -motion_blur

Mouse: left drag rotates, right drag zooms.
Keyboard: p pauses/resumes, s steps once, r restarts, q quits.
Restart deletes existing particles, resets simulation time and reseeds each
generator independently to zero, so repeated runs are reproducible.

Implementation
--------------
The assignment8 ray_tracer and curve_editor sources are preserved. The new
particle program directly shares ray_tracer/vectors.h, matrix.h, matrix.C,
image.h and image.C. It uses the course-provided Particle, ParticleSet, System,
Parser and GLCanvas framework, with Windows compatibility and export changes.
The official framework was downloaded from the assignment page. The two local
reference solutions were consulted for comparison; force fields, integrators
and generators were implemented separately here. In particular, generation
uses separate deterministic random streams and cumulative emission counts.

forcefield.h: gravity is acceleration independent of mass; constant, radial
and vertical fields specify force and divide by mass. Radial force is -k*p;
vertical force is (0,-k*y,0).
integrator.cpp: explicit Euler and explicit Midpoint, including color/age and
last-position updates. Integrator colors are red and green respectively.
generator.cpp: hose and expanding ring with position/velocity/color/mass/life
randomness. Birth/death colors are clamped and mass/life stay positive.
Hose rate is desired_num_particles/lifespan; ring rate grows with radius.
Cumulative counts retain fractional emission instead of rounding each step.
Ring radius equals simulation time; the ground and emission center are shifted
to y=-4. Ring positional jitter is 0.3*position_randomness to keep the rim thin.
parser.cpp: bounds token reads, reports invalid input and unsupported types.
glCanvas.cpp/main.cpp: retain the course GUI and provide deterministic TGA export.

No extra-credit features were added: no Runge Kutta, Wind, damping, collisions,
new generators or particle interactions. The optional system9_06 and system9_09
are omitted. system9_07_wave.txt contains only the original Euler and Midpoint
systems (num_systems 2); consequently its images have no blue RK curve.

Sample Results and export
-------------------------
outputs/commands.txt records every command used to produce the final 22 images.
Run them from this directory, replacing particle_system with
x64\Release\particle_system.exe (or add x64\Release to PATH).
The original -refresh, -dt and drawing options are preserved. Only input paths,
export steps/output paths and two fire camera positions were added.

Additional command options:
  -output file.tga    render the actual OpenGL back buffer and exit
  -steps N           simulation updates before export (default 100)
  -camera x y z      camera position looking at the origin (default 0 0 20)
  -size width height image/window size (default 250 250)
Without -output, the normal interactive viewer runs with the requested refresh.
Export advances exactly N steps, independently of wall-clock refresh timing.
Exports use the same OpenGL geometry and drawing routine as the viewer and save
through assignment8's Image::SaveTGA; they require an available OpenGL context.

Final images:
  outputs/tga/output9_*.tga : 22 original rendered frames
  outputs/png/output9_*.png : 22 lossless PNG conversions
  01a-d: hose, dt=0.1/0.05, points and motion blur
  02a-c: gravity, vectors and two motion-blur times
  03a-c: constant force, vectors and two motion-blur times
  04a-c: Euler circle, dt=0.1/0.05/0.01
  05a-c: Midpoint circle, dt=0.1/0.05/0.01
  07a-c: wave, dt=0.2/0.05/0.01 (Euler and Midpoint only)
  08a-c: fire, early/front, angled and overhead views
Assignment8 input scenes, output images and generated meshes have been removed.

To convert regenerated TGAs with Python/Pillow:
  python -c "from pathlib import Path; from PIL import Image; p=Path('outputs/png'); p.mkdir(exist_ok=True); [Image.open(f).save(p/(f.stem+'.png')) for f in Path('outputs/tga').glob('output9_*.tga')]"

Validation
----------
All 22 frames were rendered, converted, opened and visually compared against
the course samples. Euler spirals outward, smaller timesteps reduce its drift,
Midpoint stays close to a circle, and the wave shows the expected differences.
Gravity bends equal-speed streams equally despite different masses; constant
force bends the heavier stream less. Fire changes from yellow to red with age.
Random particle positions and exact capture times differ from the samples.

Temporary C++ checks passed for field/mass formulas, Euler and Midpoint updates,
Midpoint convergence, age/color, low-rate emission, generator reproducibility,
ring placement/rate, particle removal, and System restart. CLI invalid-input
checks passed. The assignment8 reflective teapot rendered successfully at 64x64.
Temporary test sources, projects, executables and comparison images were removed.
