#include <png.h>

#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char **argv) {
  if (argc != 9) {
    std::cerr
        << "usage: check_png <file> <width> <height> <x> <y> <r> <g> <b>\n";
    return 1;
  }
  const auto width = static_cast<png_uint_32>(std::stoul(argv[2]));
  const auto height = static_cast<png_uint_32>(std::stoul(argv[3]));
  const auto x = static_cast<png_uint_32>(std::stoul(argv[4]));
  const auto y = static_cast<png_uint_32>(std::stoul(argv[5]));

  png_image image{};
  image.version = PNG_IMAGE_VERSION;
  if (!png_image_begin_read_from_file(&image, argv[1])) {
    std::cerr << image.message << '\n';
    return 1;
  }
  if (image.width != width || image.height != height || x >= width ||
      y >= height) {
    std::cerr << "unexpected dimensions: " << image.width << 'x' << image.height
              << '\n';
    png_image_free(&image);
    return 1;
  }
  image.format = PNG_FORMAT_RGB;
  std::vector<png_byte> pixels(PNG_IMAGE_SIZE(image));
  if (!png_image_finish_read(&image, nullptr, pixels.data(), 0, nullptr)) {
    std::cerr << image.message << '\n';
    return 1;
  }

  const std::size_t offset = (static_cast<std::size_t>(y) * width + x) * 3;
  const int red = pixels[offset];
  const int green = pixels[offset + 1];
  const int blue = pixels[offset + 2];
  if (red != std::stoi(argv[6]) || green != std::stoi(argv[7]) ||
      blue != std::stoi(argv[8])) {
    std::cerr << "unexpected pixel at " << x << ", " << y << ": " << red << ", "
              << green << ", " << blue << '\n';
    return 1;
  }
}
