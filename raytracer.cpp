// Reflecting began as a project of mine at CSU in CS410 project on recursive
// ray tracing.

#include "Renderer.h"
#include "Scene.h"

#include <charconv>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string_view>
#include <system_error>

namespace {

constexpr unsigned defaultReflectionDepth = 6;
constexpr unsigned maxReflectionDepth = 64;

void printUsage(std::ostream &out) {
  out << "Usage: raytracer\n"
         "       raytracer [--depth N] <scene.txt> <output.png>\n"
         "With no arguments, render master_scene.txt to masterwork.png.\n"
         "For an explicit scene, use --depth N to enable reflections (0-"
      << maxReflectionDepth << ").\n";
}

} // namespace

int main(int argc, char *argv[]) {
  if (argc == 2 && std::string_view(argv[1]) == "--help") {
    printUsage(std::cout);
    return EXIT_SUCCESS;
  }

  std::filesystem::path scenePath = "master_scene.txt";
  std::filesystem::path outputPath = "masterwork.png";
  unsigned depth = defaultReflectionDepth;
  if (argc != 1) {
    depth = 0;
    int firstPath = 1;

    if (std::string_view(argv[1]) == "--depth") {
      if (argc != 5) {
        printUsage(std::cerr);
        return EXIT_FAILURE;
      }
      const std::string_view value(argv[2]);
      const auto *end = value.data() + value.size();
      const auto result = std::from_chars(value.data(), end, depth);
      if (result.ec != std::errc{} || result.ptr != end ||
          depth > maxReflectionDepth) {
        std::cerr << "raytracer: reflection depth must be an integer from 0 to "
                  << maxReflectionDepth << '\n';
        return EXIT_FAILURE;
      }
      firstPath = 3;
    }

    if (argc != firstPath + 2) {
      printUsage(std::cerr);
      return EXIT_FAILURE;
    }

    scenePath = argv[firstPath];
    outputPath = argv[firstPath + 1];
  }

  try {
    const auto scene = reflecting::loadScene(scenePath);
    std::cout << "Target resolution: " << scene.camera.width() << " by "
              << scene.camera.height() << '\n';
    reflecting::renderToPng(scene, depth, outputPath);
    return EXIT_SUCCESS;
  } catch (const std::exception &error) {
    std::cerr << "raytracer: " << error.what() << '\n';
    return EXIT_FAILURE;
  }
}
