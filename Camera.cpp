#include "Camera.h"

#include <Eigen/Geometry>

#include <cmath>
#include <stdexcept>

namespace reflecting {
namespace {

double pixelFraction(int index, int extent) {
  return extent == 1 ? 0.5 : static_cast<double>(index) / (extent - 1);
}

} // namespace

Camera::Camera(const CameraSettings &settings) : settings_(settings) {
  if (settings.width <= 0 || settings.height <= 0) {
    throw std::invalid_argument("resolution must be positive");
  }
  if (!std::isfinite(settings.distance) || settings.distance <= 0.0) {
    throw std::invalid_argument("distance to the image plane must be positive");
  }
  if (!std::isfinite(settings.right - settings.left) ||
      !std::isfinite(settings.top - settings.bottom) ||
      settings.left >= settings.right || settings.bottom >= settings.top) {
    throw std::invalid_argument("bounds must define a finite, positive area");
  }

  back_ = settings.eye - settings.lookAt;
  const double backLength = back_.norm();
  if (backLength == 0.0 || !std::isfinite(backLength)) {
    throw std::invalid_argument("eye and look must define a viewing direction");
  }
  back_ /= backLength;

  right_ = settings.up.cross(back_);
  const double rightLength = right_.norm();
  if (rightLength == 0.0 || !std::isfinite(rightLength)) {
    throw std::invalid_argument("up must define a direction across the view");
  }
  right_ /= rightLength;
  up_ = back_.cross(right_);
}

Ray Camera::rayForPixel(int column, int row) const {
  const double x =
      pixelFraction(column, width()) * (settings_.right - settings_.left) +
      settings_.left;
  // The scene's y axis points up, while PNG rows run from top to bottom.
  const double y = pixelFraction(height() - 1 - row, height()) *
                       (settings_.top - settings_.bottom) +
                   settings_.bottom;

  const Eigen::Vector3d pixel =
      settings_.eye - settings_.distance * back_ + x * right_ + y * up_;
  const Eigen::Vector3d direction = pixel - settings_.eye;
  return {pixel, direction.normalized()};
}

} // namespace reflecting
