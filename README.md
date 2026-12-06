# Reflecting

Reflecting is a CPU ray tracer for spheres and Wavefront OBJ meshes. It began as Tyrus Malmstrom’s CS410 project on recursive reflections.

![Original master scene render](./masterwork_show.png)

## Build and run

You’ll need CMake 3.25 or later, a C++20 compiler, and the libpng development files. On macOS with Homebrew, install the build dependencies with `brew install cmake libpng`. On Debian or Ubuntu, install `build-essential`, `cmake`, and `libpng-dev` and check that CMake meets the version requirement.

Run these commands from the repository root.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

CMake uses an installed Eigen 3.4–5.x when available. Otherwise it downloads a pinned Eigen release. It also downloads a pinned TinyObjLoader release. CMake writes `build/compile_commands.json` with Makefile and Ninja generators, which clangd can use for the same include paths as the compiler.

```sh
./build/raytracer scene4.txt scene4.png
./build/raytracer --depth 6 master_scene.txt masterwork.png
./build/raytracer
```

An explicit scene renders without reflections by default. `--depth N` sets the maximum number of reflection bounces from 0 through 64. The no-argument command uses six bounces and renders `master_scene.txt` to `masterwork.png` in the current directory. The supplied master scene is 10,000 × 10,000 pixels.

`make` also works as a wrapper around CMake and places a copy of the executable at `./raytracer`. Use `make test` to run the regression checks.

## Scene format

The first six records describe the camera, in order. The remaining records describe lights, spheres, and models. The renderer accepts blank lines and `#` comments.

```text
eye 0 0 3
look 0 0 0
up 0 1 0
d 1
bounds -1 -1 1 1
res 640 480

ambient 0.1 0.1 0.1
light -3 4 3 1 1 1 1
sphere 0 0 0 1 0.8 0.2 0.2 0.5 0.5 0.5
```

- `bounds` gives the left, bottom, right, and top of the image plane. `d` is the positive distance from the eye to that plane.
- `light x y z w r g b` describes a position when `w` is nonzero or a direction toward the light when `w` is zero.
- `sphere x y z radius r g b [reflect-r reflect-g reflect-b]` accepts optional mirror reflection coefficients that default to zero.
- `model tx ty tz ax ay az angle file.obj` rotates the mesh around the given axis in degrees, then translates it. Paths are resolved from the scene first. Put paths containing spaces in double quotes.

## Read the code

1. [Scene.cpp](./Scene.cpp) turns the scene file into typed camera settings, geometry, and lights. [ModelObject.cpp](./ModelObject.cpp) loads OBJ meshes, applies their transforms, and supplies triangles to the renderer.
2. [Camera.cpp](./Camera.cpp) builds the camera coordinate system and generates each ray on demand. The ray starts on the image plane, which preserves the framing of the original scenes.
3. [Renderer.cpp](./Renderer.cpp) finds the nearest hit across both kinds of geometry, applies lighting, and traces reflected rays up to the depth limit. Threads write disjoint rows into one RGB buffer, then libpng saves it.

[The original assignment notes](./README.txt), [the ray tracing diagram](./300px-Ray_trace_diagram.svg.png), and the bundled Eigen and png++ sources are part of the project history. The archived [scene_3.txt](./scenes/extra_test_scenes/scene_3.txt) references a missing asset, `test01.obj`.
