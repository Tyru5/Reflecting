file(MAKE_DIRECTORY "${WORK_DIR}")
set(camera [=[
# Camera
eye 0 0 3
look 0 0 0
up 0 1 0
d 1
bounds -1 -1 1 1
]=])

function(render)
  execute_process(COMMAND "${RAYTRACER}" ${ARGV}
    WORKING_DIRECTORY "${WORK_DIR}"
    COMMAND_ERROR_IS_FATAL ANY
  )
endfunction()

function(check_pixel)
  execute_process(COMMAND "${CHECK_PNG}" ${ARGV}
    WORKING_DIRECTORY "${WORK_DIR}"
    COMMAND_ERROR_IS_FATAL ANY
  )
endfunction()

function(expect_error message)
  execute_process(COMMAND "${RAYTRACER}" ${ARGN}
    WORKING_DIRECTORY "${WORK_DIR}"
    RESULT_VARIABLE result
    ERROR_VARIABLE error
  )
  if(NOT "${result}" STREQUAL "1" OR NOT "${error}" MATCHES "${message}")
    message(FATAL_ERROR "Expected failure matching '${message}', got ${result}: ${error}")
  endif()
endfunction()

if(CASE STREQUAL "reflections")
  file(WRITE "${WORK_DIR}/master_scene.txt" "${camera}" [=[
res 1 1
ambient 1 1 1
sphere 0 0 0 0.5 1 0 0 0.5 0.5 0.5 # red mirror
sphere 0 0 3.5 0.4 0 1 0
]=])
  render()
  check_pixel(masterwork.png 1 1 0 0 255 128 0)
  render(master_scene.txt direct.png)
  check_pixel(direct.png 1 1 0 0 255 0 0)
  render(--depth 1 master_scene.txt reflected.png)
  check_pixel(reflected.png 1 1 0 0 255 128 0)
  file(WRITE "${WORK_DIR}/inside.txt" "${camera}" [=[
res 1 1
ambient 1 1 1
sphere 0 0 2 1 0 0 1
]=])
  render(inside.txt inside.png)
  check_pixel(inside.png 1 1 0 0 0 0 255)
elseif(CASE STREQUAL "mixed_scene")
  file(MAKE_DIRECTORY "${WORK_DIR}/scene/models")
  file(WRITE "${WORK_DIR}/scene/models/colors.mtl" [=[
newmtl green
Ka 0 1 0
newmtl blue
Ka 0 0 1
]=])
  file(WRITE "${WORK_DIR}/scene/models/mesh sample.obj" [=[
mtllib colors.mtl
g far
v -1.5 -0.5 -2
v -0.5 -0.5 -2
v -1.0 0.5 -2
usemtl blue
f 1 2 3
g near
v -1.5 -0.5 1
v -0.5 -0.5 1
v -1.0 0.5 1
usemtl green
f 4 5 6
]=])
  file(WRITE "${WORK_DIR}/scene/mixed.txt" "${camera}" [=[
res 3 3
ambient 1 1 1
sphere 0 0 -1 0.5 1 0 0
model -1 0 0 0 0 1 180 "models/mesh sample.obj"
]=])
  render(scene/mixed.txt mixed.png)
  check_pixel(mixed.png 3 3 1 1 0 255 0)
  check_pixel(mixed.png 3 3 0 0 0 0 0)
elseif(CASE STREQUAL "invalid_input")
  file(WRITE "${WORK_DIR}/valid.txt" "${camera}" "res 1 1\n")
  file(WRITE "${WORK_DIR}/invalid.txt" "${camera}"
    "res 1 1\nsphere 0 0 0 0.5 1 0 0 0.8\n")
  expect_error("Usage:" valid.txt)
  expect_error("reflection depth must be an integer" --depth nope valid.txt out.png)
  expect_error("could not open scene" does-not-exist.txt out.png)
  expect_error("invalid.txt:8: expected a finite number in sphere" invalid.txt out.png)
  expect_error("could not write PNG" valid.txt does-not-exist/out.png)
else()
  message(FATAL_ERROR "Unknown test case '${CASE}'")
endif()
