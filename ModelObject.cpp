#include "ModelObject.h"

#include <Eigen/Geometry>
#include <tiny_obj_loader.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <numbers>
#include <stdexcept>

namespace reflecting {
namespace {

Eigen::Vector3d readVertex(const std::vector<tinyobj::real_t> &values,
                           int index) {
  const auto vertex = static_cast<std::size_t>(index);
  if (index < 0 || vertex >= values.size() / 3) {
    throw std::runtime_error("OBJ contains an invalid vertex or normal index");
  }
  const Eigen::Vector3d result(values[3 * vertex], values[3 * vertex + 1],
                               values[3 * vertex + 2]);
  if (!result.allFinite()) {
    throw std::runtime_error("OBJ contains a non-finite vertex or normal");
  }
  return result;
}

Color readColor(const tinyobj::real_t (&rgb)[3]) {
  return {rgb[0], rgb[1], rgb[2]};
}

Material readMaterial(const std::vector<tinyobj::material_t> &materials,
                      int id) {
  if (id == -1) {
    constexpr Color neutral{0.8, 0.8, 0.8};
    return {neutral, neutral, {}, {}};
  }
  const auto index = static_cast<std::size_t>(id);
  if (index >= materials.size()) {
    throw std::runtime_error("OBJ contains an invalid material index");
  }
  const auto &material = materials[index];
  return {readColor(material.ambient),
          readColor(material.diffuse),
          readColor(material.specular),
          {}};
}

} // namespace

std::vector<Triangle> loadModel(const std::filesystem::path &path,
                                const Eigen::Vector3d &translation,
                                const Eigen::Vector3d &rotationAxis,
                                double angleDegrees) {
  Eigen::Matrix3d rotation = Eigen::Matrix3d::Identity();
  if (angleDegrees != 0.0) {
    const double axisLength = rotationAxis.norm();
    if (axisLength == 0.0 || !std::isfinite(axisLength)) {
      throw std::runtime_error(
          "model rotation requires a finite, nonzero axis");
    }
    constexpr double radiansPerDegree = std::numbers::pi / 180.0;
    rotation = Eigen::AngleAxisd(angleDegrees * radiansPerDegree,
                                 rotationAxis / axisLength)
                   .toRotationMatrix();
  }

  tinyobj::ObjReaderConfig options;
  options.vertex_color = false;
  tinyobj::ObjReader reader;
  if (!reader.ParseFromFile(path.string(), options)) {
    throw std::runtime_error("could not load OBJ " + path.string() + ": " +
                             reader.Error());
  }
  if (!reader.Warning().empty()) {
    std::cerr << path.string() << ": " << reader.Warning() << '\n';
  }

  const auto &attributes = reader.GetAttrib();
  const auto &materials = reader.GetMaterials();
  std::vector<Triangle> triangles;
  for (const auto &shape : reader.GetShapes()) {
    const auto &mesh = shape.mesh;
    std::size_t offset = 0;
    for (std::size_t face = 0; face < mesh.num_face_vertices.size(); ++face) {
      const std::size_t count = mesh.num_face_vertices[face];
      if (count != 3 || mesh.indices.size() - offset < count) {
        throw std::runtime_error("could not triangulate OBJ " + path.string());
      }
      if (face >= mesh.material_ids.size()) {
        throw std::runtime_error("OBJ is missing face material assignments");
      }
      std::array<Eigen::Vector3d, 3> vertices;
      for (std::size_t corner = 0; corner < count; ++corner) {
        vertices[corner] =
            rotation * readVertex(attributes.vertices,
                                  mesh.indices[offset + corner].vertex_index) +
            translation;
      }
      const int normalIndex = mesh.indices[offset].normal_index;
      offset += count;

      const Eigen::Vector3d edge1 = vertices[1] - vertices[0];
      const Eigen::Vector3d edge2 = vertices[2] - vertices[0];
      const Eigen::Vector3d faceNormal = edge1.cross(edge2);
      if (faceNormal.squaredNorm() == 0.0) {
        continue;
      }

      Eigen::Vector3d normal = faceNormal;
      if (normalIndex >= 0) {
        const Eigen::Vector3d vertexNormal =
            readVertex(attributes.normals, normalIndex);
        if (vertexNormal.squaredNorm() > 0.0) {
          normal = rotation * vertexNormal;
        }
      }
      triangles.push_back({vertices[0], edge1, edge2, normal.normalized(),
                           readMaterial(materials, mesh.material_ids[face])});
    }
  }
  if (triangles.empty()) {
    throw std::runtime_error("OBJ has no non-degenerate faces: " +
                             path.string());
  }
  return triangles;
}

} // namespace reflecting
