#include "Scene.h"

#include "ModelObject.h"

#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace reflecting {
namespace {

class SceneReader {
public:
  explicit SceneReader(const std::filesystem::path &path)
      : path_(path), input_(path) {
    if (!input_) {
      throw std::runtime_error("could not open scene " + path_.string());
    }
  }

  bool next() {
    std::string line;
    while (std::getline(input_, line)) {
      ++lineNumber_;
      fields_.clear();
      fields_.str(line);
      if (fields_ >> keyword_ && !keyword_.starts_with('#')) {
        return true;
      }
    }
    if (input_.bad()) {
      fail("could not read scene");
    }
    return false;
  }

  void expect(std::string_view keyword) {
    if (!next() || keyword_ != keyword) {
      fail("expected " + std::string(keyword));
    }
  }

  [[nodiscard]] const std::string &keyword() const { return keyword_; }

  double number() {
    double value;
    if (!(fields_ >> value) || !std::isfinite(value)) {
      fail("expected a finite number in " + keyword_);
    }
    return value;
  }

  int extent() {
    int value;
    if (!(fields_ >> value) || value <= 0) {
      fail("resolution must contain positive integers");
    }
    return value;
  }

  Eigen::Vector3d vector() { return {number(), number(), number()}; }
  Color color() { return {number(), number(), number()}; }

  std::filesystem::path modelPath() {
    std::string name;
    if (!(fields_ >> std::quoted(name)) || name.empty()) {
      fail("expected an OBJ path");
    }
    const std::filesystem::path model(name);
    if (model.is_absolute()) {
      return model;
    }

    // Resolve relative paths from the scene first. Ancestor directories also
    // cover the shared assets used by the original example scenes.
    for (auto directory = std::filesystem::absolute(path_).parent_path();
         !directory.empty(); directory = directory.parent_path()) {
      for (const auto &base : {directory, directory / "extra_models"}) {
        if (const auto candidate = base / model;
            std::filesystem::is_regular_file(candidate)) {
          return candidate;
        }
      }
      if (model.has_parent_path() || directory == directory.root_path()) {
        break;
      }
    }
    if (std::filesystem::is_regular_file(model)) {
      return model;
    }
    fail("could not find OBJ " + name);
  }

  bool hasFields() {
    const auto next = (fields_ >> std::ws).peek();
    return next != std::char_traits<char>::eof() && next != '#';
  }

  void finish() {
    if (hasFields()) {
      fail("unexpected data after " + keyword_);
    }
  }

  [[noreturn]] void fail(const std::string &message) const {
    throw std::runtime_error(path_.string() + ":" +
                             std::to_string(lineNumber_) + ": " + message);
  }

private:
  std::filesystem::path path_;
  std::ifstream input_;
  std::istringstream fields_;
  std::string keyword_;
  std::size_t lineNumber_ = 0;
};

Camera readCamera(SceneReader &reader) {
  reader.expect("eye");
  const auto eye = reader.vector();
  reader.finish();
  reader.expect("look");
  const auto look = reader.vector();
  reader.finish();
  reader.expect("up");
  const auto up = reader.vector();
  reader.finish();
  reader.expect("d");
  const double distance = reader.number();
  reader.finish();
  reader.expect("bounds");
  const double left = reader.number();
  const double bottom = reader.number();
  const double right = reader.number();
  const double top = reader.number();
  reader.finish();
  reader.expect("res");
  const int width = reader.extent();
  const int height = reader.extent();
  reader.finish();

  try {
    return Camera(
        {eye, look, up, distance, left, bottom, right, top, width, height});
  } catch (const std::invalid_argument &error) {
    reader.fail("invalid camera settings: " + std::string(error.what()));
  }
}

} // namespace

Scene loadScene(const std::filesystem::path &path) {
  SceneReader reader(path);
  Scene scene{readCamera(reader), {}, {}, {}, {}};
  while (reader.next()) {
    if (reader.keyword() == "ambient") {
      scene.ambient = reader.color();
    } else if (reader.keyword() == "light") {
      const auto xyz = reader.vector();
      const double w = reader.number();
      const auto energy = reader.color();
      scene.lights.push_back({{xyz.x(), xyz.y(), xyz.z(), w}, energy});
    } else if (reader.keyword() == "sphere") {
      const auto center = reader.vector();
      const double radius = reader.number();
      if (radius <= 0.0) {
        reader.fail("sphere radius must be positive");
      }
      const auto color = reader.color();
      const auto reflectivity = reader.hasFields() ? reader.color() : Color{};
      scene.spheres.push_back(
          {center, radius, {color, color, color, reflectivity}});
    } else if (reader.keyword() == "model") {
      const auto translation = reader.vector();
      const auto axis = reader.vector();
      const double angle = reader.number();
      const auto modelPath = reader.modelPath();
      reader.finish();
      try {
        const auto triangles = loadModel(modelPath, translation, axis, angle);
        scene.triangles.insert(scene.triangles.end(), triangles.begin(),
                               triangles.end());
      } catch (const std::runtime_error &error) {
        reader.fail(error.what());
      }
      continue;
    } else {
      reader.fail("unknown scene directive " + reader.keyword());
    }
    reader.finish();
  }
  return scene;
}

} // namespace reflecting
