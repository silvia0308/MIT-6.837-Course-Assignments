Assignment 9 extra credit

Reference and input-file source:
https://groups.csail.mit.edu/graphics/classes/6.837/F04/assignments/assignment9/

Implemented classical fourth-order Runge-Kutta for the coupled position and
velocity equations, including intermediate force evaluation times. Position
is committed once per step (preserving motion blur), and age advances once.
Integrator colors: Euler = red, Midpoint = green, Runge-Kutta = blue.
The parser now accepts rungekutta_integrator and wind_forcefield.

Added the official circle RK4 and wind input files and restored the official
three-system wave comparison. All scene parameters match the MIT input files.

Wind is an original smooth, deterministic, spatially and temporally varying
force field. The assignment does not specify a unique wind formula, so these
images are not intended to reproduce the reference wind images exactly.
For position (x,y,z) and time t, force / magnitude is:
  x: 0.35 sin(1.5t + 0.35y) + 0.15 sin(3.1t + 0.2z)
  y: 0.1 sin(1.1t + 0.3x)
  z: 0.2 cos(1.9t + 0.3x)
Acceleration is force / mass. The field has no mutable random state; restarting
the scene reproduces its gusts. This implementation does not use Perlin noise.

Build from an x64 Native Tools Command Prompt for Visual Studio 2022,
with assignment9 as the working directory:
  msbuild assignment9\particle_system.vcxproj /p:Configuration=Release /p:Platform=x64 /v:minimal

Render and convert (Python with Pillow installed):
  python scripts/render_extra_credit.py

The script runs all seven requested command configurations. It uses the
existing -output / -steps interface and default 250x250 camera settings.
TGA files are retained in outputs/; PNG files are saved in outputs/png/.
Every PNG is checked against the decoded TGA for exact RGB pixel equality.

Output names             dt       refresh   steps     simulation time
output9_06a               0.1      0.1        100       10 s, vectors 0.02
output9_06b               0.05     0.05       200       10 s, motion blur
output9_06c               0.01     0.01      1000       10 s, motion blur
output9_07a               0.2      0.01       100       20 s, motion blur
output9_07b               0.05     0.01       400       20 s, motion blur
output9_07c               0.01     0.01      2000       20 s, motion blur
output9_09a               0.05     0.05        40        2 s, motion blur
output9_09b               0.05     0.05        80        4 s, motion blur
output9_09c               0.05     0.05       120        6 s, motion blur

All circle and wave renders enable -integrator_color. The three wind images
show different times of the same requested configuration. The previous wave
outputs are replaced with the complete Euler/Midpoint/RK4 comparison. Large
Euler steps grow unstable; red curves leaving the image are expected. At small
steps the three methods nearly overlap and depth testing can hide blue segments.
In batch mode refresh does not affect simulation time (steps * dt).

Numerical checks, from the same x64 Native Tools Command Prompt:
  cl /nologo /EHsc /std:c++17 /O2 /DFREEGLUT_STATIC /Iparticle_system /Iray_tracer /I..\third_party\freeglut\include tests\particle_numerics.cpp particle_system\integrator.cpp particle_system\particle.cpp /Fox64\Release\ /Fex64\Release\particle_numerics.exe /link /LIBPATH:..\third_party\freeglut\lib\x64
  x64\Release\particle_numerics.exe

Checks include exact constant/time-dependent acceleration solutions, particle
aging, fourth-order circular-orbit convergence, wind determinism, time/position
dependence, zero magnitude, and scaling with magnitude and inverse mass.
