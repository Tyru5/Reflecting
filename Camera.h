// Original camera by Tyrus Malmstrom.

#ifndef REFLECTING_CAMERA_H
#define REFLECTING_CAMERA_H

#include <Eigen/Core>

#include "Ray.h"

namespace reflecting {

struct CameraSettings {
  Eigen::Vector3d eye;
  Eigen::Vector3d lookAt;
  Eigen::Vector3d up;
  double distance;
  double left;
  double bottom;
  double right;
  double top;
  int width;
  int height;
};

class Camera {
public:
  explicit Camera(const CameraSettings &settings);

  [[nodiscard]] int width() const { return settings_.width; }
  [[nodiscard]] int height() const { return settings_.height; }
  [[nodiscard]] Ray rayForPixel(int column, int row) const;

private:
  CameraSettings settings_;
  Eigen::Vector3d back_;
  Eigen::Vector3d right_;
  Eigen::Vector3d up_;
};

} // namespace reflecting

#endif
