# freeglut 3.8.0 (Visual Studio 2022)

assignment3 through assignment6 share this directory. Keep it beside the assignment directories when copying the repository.

The include and lib directories contain the headers and prebuilt static libraries required by these projects. Both x64 and x86 provide Debug and Release libraries. FREEGLUT_STATIC is defined by each project; no freeglut DLL is needed. The headers select the matching static library and Windows OpenGL libraries automatically.

Each .vcxproj locates the dependency relative to its own directory:

- IncludePath: $(MSBuildProjectDirectory)\..\..\third_party\freeglut\include
- LibraryPath (x64): $(MSBuildProjectDirectory)\..\..\third_party\freeglut\lib\x64
- LibraryPath (Win32): $(MSBuildProjectDirectory)\..\..\third_party\freeglut\lib\x86

Source: https://github.com/freeglut/freeglut/releases/tag/v3.8.0
The source archive is retained at ../freeglut-3.8.0.tar.gz; license: COPYING.
These libraries were built with freeglut's XParseGeometry replacement enabled.
Extracted sources and CMake build directories are unnecessary for building the assignments and are not retained here.