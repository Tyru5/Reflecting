#ifndef REFLECTING_SCENE_H
#define REFLECTING_SCENE_H

#include <filesystem>
#include <vector>

#include "Camera.h"
#include "Color.h"

namespace reflecting {

struct Material {
  Color ambient;
  Color diffuse;
  Color specular;
  Color reflectivity;
};

struct Sphere {
  Eigen::Vector3d center;
  double radius;
  Material material;
};

struct Triangle {
  Eigen::Vector3d vertex;
  Eigen::Vector3d edge1;
  Eigen::Vector3d edge2;
  Eigen::Vector3d normal;
  Material material;
};

struct Light {
  Eigen::Vector4d position;
  Color energy;
};

struct Scene {
  Camera camera;
  Color ambient;
  std::vector<Light> lights;
  std::vector<Sphere> spheres;
  std::vector<Triangle> triangles;
};

[[nodiscard]] Scene loadScene(const std::filesystem::path &path);

} // namespace reflecting

#endif
