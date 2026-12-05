#ifndef REFLECTING_MODEL_OBJECT_H
#define REFLECTING_MODEL_OBJECT_H

#include <filesystem>
#include <vector>

#include "Scene.h"

namespace reflecting {

[[nodiscard]] std::vector<Triangle>
loadModel(const std::filesystem::path &path, const Eigen::Vector3d &translation,
          const Eigen::Vector3d &rotationAxis, double angleDegrees);

} // namespace reflecting

#endif
