#!/usr/bin/env bash
# Offline CMake integration test. Small fixture libraries exercise lookup, linking and installation.
set -euo pipefail
module=$(realpath "$(dirname "$0")/../cmake/LinuxDependencies.cmake")
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"
export HOME="$tmp/home" XDG_DATA_HOME="$tmp/test data" GIT_CONFIG_NOSYSTEM=1 GIT_ALLOW_PROTOCOL=file
mkdir -p home sdl pm app
unset CMAKE_PREFIX_PATH SDL3_DIR SDL3_ROOT
cat > sdl/CMakeLists.txt <<'EOF'
cmake_minimum_required(VERSION 3.21)
project(SDL3 C CXX)
add_library(SDL3-static STATIC sdl.c)
install(TARGETS SDL3-static EXPORT SDL3Config ARCHIVE DESTINATION lib)
install(EXPORT SDL3Config FILE SDL3staticTargets.cmake NAMESPACE SDL3:: DESTINATION lib/cmake/SDL3)
install(FILES SDL3Config.cmake SDL3headersTargets.cmake DESTINATION lib/cmake/SDL3)
set_target_properties(SDL3-static PROPERTIES EXPORT_NAME SDL3)
EOF
cat > sdl/SDL3Config.cmake <<'EOF'
include("${CMAKE_CURRENT_LIST_DIR}/SDL3headersTargets.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/SDL3staticTargets.cmake")
EOF
echo 'add_library(SDL3::Headers INTERFACE IMPORTED)' > sdl/SDL3headersTargets.cmake
echo 'int sdl(void){ return 3; }' > sdl/sdl.c
cat > pm/CMakeLists.txt <<'EOF'
cmake_minimum_required(VERSION 3.21)
project(projectM C CXX)
add_library(projectM-4 SHARED pm.c)
set_target_properties(projectM-4 PROPERTIES SOVERSION 4 VERSION 4.1.6)
install(TARGETS projectM-4 LIBRARY DESTINATION lib)
install(FILES projectM.h DESTINATION include/projectM-4)
EOF
echo 'int projectm(void){ return 4; }' > pm/pm.c
echo 'int projectm(void);' > pm/projectM.h
for repo in sdl pm; do
    git -C "$repo" init -q
    git -C "$repo" add .
    git -C "$repo" -c user.name=Fixture -c user.email=fixture@example.org commit -qm fixture
done
git -C sdl tag release-3.2.28
git -C pm tag v4.1.6
git config --global "url.file://$tmp/sdl.insteadOf" https://github.com/libsdl-org/SDL.git
git config --global "url.file://$tmp/pm.insteadOf" https://github.com/projectM-visualizer/projectm.git
sed -e "s/7f3ae3d57459e59943a4ecfefc8f6277ec6bf540/$(git -C sdl rev-parse HEAD)/" \
    -e "s/3158ee615eaafd93a8912b5f6dd84a9c47b2e00a/$(git -C pm rev-parse HEAD)/" "$module" >app/deps.cmake
cat > app/CMakeLists.txt <<'EOF'
cmake_minimum_required(VERSION 3.21)
project(test C CXX)
include(GNUInstallDirs)
# Ignore any real SDL3 and projectM installations on the test host.
set(CMAKE_FIND_USE_CMAKE_SYSTEM_PATH OFF)
set(CMAKE_FIND_USE_PACKAGE_REGISTRY OFF)
set(CMAKE_FIND_USE_SYSTEM_ENVIRONMENT_PATH OFF)
include(deps.cmake)
sk_find_sdl()
add_executable(skreensaver main.c)
sk_find_projectm()
target_include_directories(skreensaver PRIVATE "${PROJECTM_INCLUDE_DIR}")
target_link_libraries(skreensaver PRIVATE SDL3::SDL3 "${PROJECTM_LIBRARY}")
install(TARGETS skreensaver DESTINATION bin)
EOF
cat >app/main.c <<'EOF'
#include <projectM-4/projectM.h>
int sdl(void);
int main(void){return sdl()!=3 || projectm()!=4;}
EOF
configure() {
    cmake -S app -B "$1" -DCMAKE_INSTALL_PREFIX="$tmp/$1-out" -DGIT_EXECUTABLE="$(command -v git)" "${@:2}"
}
if configure missing -DSKREENSAVER_FETCH_DEPS=OFF >missing.log 2>&1; then exit 1; fi
grep -q 'Install SDL3' missing.log
# A stray copy without targets must never shadow the installed config, including on retry.
cp sdl/SDL3Config.cmake app/
configure fresh "-DSDL3_DIR=$tmp/app" "-DCMAKE_PREFIX_PATH=$tmp/app"
configure fresh -DSKREENSAVER_FETCH_DEPS=OFF "-DSDL3_DIR=$tmp/app"
grep -Fq "SDL3_DIR:PATH=$tmp/fresh/_skdeps/sdl3-3.2.28/prefix/lib/cmake/SDL3" fresh/CMakeCache.txt
cmake --build fresh
cmake --install fresh
le="$XDG_DATA_HOME/linux-essentials/skreensaver"
mkdir -p "$le"
for name in sdl3-3.2.28 projectM-4.1.6; do
    cp -a "fresh/_skdeps/$name/prefix" "$le/$name"
done
rm -rf fresh
fresh-out/bin/skreensaver
mv "$le/projectM-4.1.6" hidden-pm
if configure no_pm -DSKREENSAVER_FETCH_DEPS=OFF >no_pm.log 2>&1; then exit 1; fi
grep -q 'Install projectM 4' no_pm.log
mv hidden-pm "$le/projectM-4.1.6"
configure reuse -DSKREENSAVER_FETCH_DEPS=OFF "-DCMAKE_PREFIX_PATH=$tmp/app"
cmake --build reuse
cmake --install reuse
mv "$le" away
reuse-out/bin/skreensaver
configure custom -DSKREENSAVER_FETCH_DEPS=OFF "-DCMAKE_PREFIX_PATH=$tmp/away/sdl3-3.2.28;$tmp/away/projectM-4.1.6"
cmake --build custom
cmake --install custom
custom-out/bin/skreensaver
echo 'Linux dependency checks passed'
