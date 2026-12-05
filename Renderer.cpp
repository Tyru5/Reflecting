#include "Renderer.h"

#include <Eigen/Geometry>
#include <png.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace reflecting {
namespace {

constexpr double reflectionOffset = 0.00001;
constexpr double shininess = 16.0;
constexpr std::size_t channels = 3;

struct Hit {
  double distance = std::numeric_limits<double>::infinity();
  Eigen::Vector3d normal = Eigen::Vector3d::Zero();
  const Material *material = nullptr;
};

double sphereDistance(const Sphere &sphere, const Ray &ray,
                      double minDistance) {
  const Eigen::Vector3d toCenter = sphere.center - ray.origin;
  const double projection = toCenter.dot(ray.direction);
  const double discriminant =
      sphere.radius * sphere.radius -
      (toCenter.squaredNorm() - projection * projection);
  if (discriminant < 0.0) {
    return -1.0;
  }

  const double root = std::sqrt(discriminant);
  const double entry = projection - root;
  return entry >= minDistance ? entry : projection + root;
}

double triangleDistance(const Triangle &triangle, const Ray &ray) {
  // Solve for the two barycentric coordinates and the distance along the ray.
  const Eigen::Vector3d p = ray.direction.cross(triangle.edge2);
  const double determinant = triangle.edge1.dot(p);
  if (std::abs(determinant) < 1e-12) {
    return -1.0;
  }

  const Eigen::Vector3d offset = ray.origin - triangle.vertex;
  const double u = offset.dot(p) / determinant;
  if (u < 0.0 || u > 1.0) {
    return -1.0;
  }

  const Eigen::Vector3d q = offset.cross(triangle.edge1);
  const double v = ray.direction.dot(q) / determinant;
  if (v < 0.0 || u + v > 1.0) {
    return -1.0;
  }
  return triangle.edge2.dot(q) / determinant;
}

Hit closestHit(const Scene &scene, const Ray &ray, double minDistance) {
  Hit hit;
  for (const auto &sphere : scene.spheres) {
    const double distance = sphereDistance(sphere, ray, minDistance);
    if (distance >= minDistance && distance < hit.distance) {
      const Eigen::Vector3d normal = ray.at(distance) - sphere.center;
      hit = {distance, normal.normalized(), &sphere.material};
    }
  }
  for (const auto &triangle : scene.triangles) {
    const double distance = triangleDistance(triangle, ray);
    if (distance >= minDistance && distance < hit.distance) {
      hit = {distance, triangle.normal, &triangle.material};
    }
  }
  return hit;
}

Color shade(const Scene &scene, const Material &material,
            const Eigen::Vector3d &position, const Eigen::Vector3d &normal,
            const Eigen::Vector3d &view) {
  Color color = scene.ambient * material.ambient;
  for (const auto &light : scene.lights) {
    Eigen::Vector3d toLight = light.position.head<3>();
    if (light.position.w() != 0.0) {
      toLight = toLight / light.position.w() - position;
    }
    toLight.normalize();
    const double diffuse = normal.dot(toLight);
    if (diffuse > 0.0) {
      color += material.diffuse * light.energy * diffuse;
      const Eigen::Vector3d reflectedLight = 2.0 * diffuse * normal - toLight;
      color += material.specular * light.energy *
               std::pow(view.dot(reflectedLight), shininess);
    }
  }
  return color;
}

void trace(const Scene &scene, const Ray &ray, unsigned depth,
           double minDistance, Color throughput, Color &accum) {
  const Hit hit = closestHit(scene, ray, minDistance);
  if (hit.material == nullptr) {
    return;
  }

  const Eigen::Vector3d position = ray.at(hit.distance);
  accum += throughput *
           shade(scene, *hit.material, position, hit.normal, -ray.direction);
  if (depth > 0 && !hit.material->reflectivity.isBlack()) {
    const Eigen::Vector3d reflected =
        ray.direction - 2.0 * ray.direction.dot(hit.normal) * hit.normal;
    trace(scene, {position, reflected.normalized()}, depth - 1,
          reflectionOffset, throughput * hit.material->reflectivity, accum);
  }
}

std::uint8_t toByte(double channel) {
  if (!(channel >= 0.0)) {
    return 0;
  }
  return static_cast<std::uint8_t>(std::round(255.0 * std::min(channel, 1.0)));
}

} // namespace

void renderToPng(const Scene &scene, unsigned reflectionDepth,
                 const std::filesystem::path &path) {
  const int width = scene.camera.width();
  const int height = scene.camera.height();
  constexpr auto maxRowBytes = std::numeric_limits<png_int_32>::max();
  if (static_cast<std::size_t>(width) > maxRowBytes / channels) {
    throw std::runtime_error("resolution is too wide for an RGB PNG");
  }

  const std::size_t rowBytes = static_cast<std::size_t>(width) * channels;
  std::vector<std::uint8_t> pixels;
  if (static_cast<std::size_t>(height) > pixels.max_size() / rowBytes) {
    throw std::runtime_error("resolution is too large");
  }
  pixels.resize(rowBytes * static_cast<std::size_t>(height));

  const auto renderRows = [&](int firstRow, int endRow) {
    for (int row = firstRow; row < endRow; ++row) {
      auto offset = static_cast<std::size_t>(row) * rowBytes;
      for (int column = 0; column < width; ++column) {
        Color color;
        trace(scene, scene.camera.rayForPixel(column, row), reflectionDepth,
              0.0, {1.0, 1.0, 1.0}, color);
        pixels[offset++] = toByte(color.red);
        pixels[offset++] = toByte(color.green);
        pixels[offset++] = toByte(color.blue);
      }
    }
  };

  const auto availableWorkers =
      std::max(1u, std::thread::hardware_concurrency());
  const int workerCount = static_cast<int>(
      std::min(availableWorkers, static_cast<unsigned>(height)));
  const int rowsPerWorker = height / workerCount;
  const int extraRows = height % workerCount;
  {
    // Each worker owns disjoint rows. jthread joins before libpng reads them.
    std::vector<std::jthread> workers;
    workers.reserve(static_cast<std::size_t>(workerCount - 1));
    int firstRow = 0;
    for (int worker = 0; worker < workerCount - 1; ++worker) {
      const int endRow =
          firstRow + rowsPerWorker + (worker < extraRows ? 1 : 0);
      workers.emplace_back(renderRows, firstRow, endRow);
      firstRow = endRow;
    }
    renderRows(firstRow, height);
  }

  png_image image{};
  image.version = PNG_IMAGE_VERSION;
  image.width = static_cast<png_uint_32>(width);
  image.height = static_cast<png_uint_32>(height);
  image.format = PNG_FORMAT_RGB;
  const auto filename = path.string();
  if (!png_image_write_to_file(&image, filename.c_str(), 0, pixels.data(), 0,
                               nullptr)) {
    throw std::runtime_error("could not write PNG " + filename + ": " +
                             image.message);
  }
}

} // namespace reflecting
