BUILD_DIR ?= build

.PHONY: all raytracer clean test
all: raytracer

raytracer:
	cmake -S . -B "$(BUILD_DIR)" -DCMAKE_BUILD_TYPE=Release
	cmake --build "$(BUILD_DIR)" --parallel
	cmake -E copy_if_different "$(BUILD_DIR)/raytracer" raytracer

test: all
	ctest --test-dir "$(BUILD_DIR)" --output-on-failure

clean:
	if test -f "$(BUILD_DIR)/CMakeCache.txt"; then cmake --build "$(BUILD_DIR)" --target clean; fi
	cmake -E rm -f raytracer
