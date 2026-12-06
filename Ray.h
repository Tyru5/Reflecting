#ifndef REFLECTING_RAY_H
#define REFLECTING_RAY_H

#include <Eigen/Core>

namespace reflecting {

struct Ray {
  Eigen::Vector3d origin;
  Eigen::Vector3d direction;

  [[nodiscard]] Eigen::Vector3d at(double distance) const {
    return origin + distance * direction;
  }
};

} // namespace reflecting

#endif
