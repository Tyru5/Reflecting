#ifndef REFLECTING_COLOR_H
#define REFLECTING_COLOR_H

namespace reflecting {

struct Color {
  double red = 0.0;
  double green = 0.0;
  double blue = 0.0;

  constexpr Color &operator+=(Color other) {
    red += other.red;
    green += other.green;
    blue += other.blue;
    return *this;
  }

  [[nodiscard]] constexpr bool isBlack() const {
    return red == 0.0 && green == 0.0 && blue == 0.0;
  }
};

[[nodiscard]] constexpr Color operator*(Color left, Color right) {
  return {left.red * right.red, left.green * right.green,
          left.blue * right.blue};
}

[[nodiscard]] constexpr Color operator*(Color color, double scale) {
  return {color.red * scale, color.green * scale, color.blue * scale};
}

} // namespace reflecting

#endif
