#ifndef REFLECTING_RENDERER_H
#define REFLECTING_RENDERER_H

#include <filesystem>

#include "Scene.h"

namespace reflecting {

void renderToPng(const Scene &scene, unsigned reflectionDepth,
                 const std::filesystem::path &path);

} // namespace reflecting

#endif
