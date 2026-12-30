#!/usr/bin/env bash
set -euo pipefail

project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
build_dir="${BUILD_DIR:-$project_dir/build/dist-linux}"
dist_dir="${DIST_DIR:-$project_dir/dist-linux}"
app_version="${APP_VERSION:-$(tr -d '\r\n' < "$project_dir/VERSION")}"
machine_arch="$(uname -m)"

die() {
    printf 'dist-linux.sh: %s\n' "$*" >&2
    exit 1
}

[[ -n "$app_version" ]] || die "Could not read the version from VERSION; set APP_VERSION explicitly."
[[ "$app_version" =~ ^[0-9]+(\.[0-9]+)*$ ]] || die "Unsupported version string: $app_version"

case "$machine_arch" in
    x86_64|aarch64) appimage_arch="$machine_arch" ;;
    *) die "AppImage tooling is configured for x86_64 and aarch64; found $machine_arch." ;;
esac

for command_name in cmake makepkg zstd tar ldd pkg-config; do
    command -v "$command_name" >/dev/null 2>&1 || die "Missing required command: $command_name"
done
image_magick_bin="$(command -v magick || command -v convert || true)"
[[ -n "$image_magick_bin" ]] || die "ImageMagick (magick or convert) is required to make a square AppImage icon."

[[ "$EUID" -ne 0 ]] || die "Run this script as a normal user; makepkg refuses to run as root."

linuxdeploy_bin="${LINUXDEPLOY:-$(command -v linuxdeploy || true)}"
appimagetool_bin="${APPIMAGETOOL:-$(command -v appimagetool || true)}"
[[ -n "$linuxdeploy_bin" && -x "$linuxdeploy_bin" ]] || die "linuxdeploy is required for the AppImage. Install it or set LINUXDEPLOY."
[[ -n "$appimagetool_bin" && -x "$appimagetool_bin" ]] || die "appimagetool is required for the AppImage. Install it or set APPIMAGETOOL."

mkdir -p "$build_dir" "$dist_dir" "$build_dir/tools"

qt_plugin_bin="${LINUXDEPLOY_PLUGIN_QT:-$(command -v linuxdeploy-plugin-qt || true)}"
if [[ -z "$qt_plugin_bin" || ! -x "$qt_plugin_bin" ]]; then
    qt_plugin_bin="$build_dir/tools/linuxdeploy-plugin-qt-${appimage_arch}.AppImage"
    if [[ ! -x "$qt_plugin_bin" ]]; then
        command -v curl >/dev/null 2>&1 || die "curl is required to fetch linuxdeploy-plugin-qt."
        plugin_url="https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-${appimage_arch}.AppImage"
        printf 'Downloading linuxdeploy Qt plugin for %s...\n' "$appimage_arch"
        curl --fail --location --retry 3 "$plugin_url" --output "$qt_plugin_bin"
        chmod +x "$qt_plugin_bin"
    fi
fi

work_dir="$(mktemp -d "$build_dir/package.XXXXXXXX")"
cleanup() {
    rm -rf -- "$work_dir"
}
trap cleanup EXIT
source "$project_dir/packaging/presets.sh"
stage_presets
stage_visual_content

stage_dir="$work_dir/pkgroot"
appdir="$work_dir/Skreensaver-${app_version}-${machine_arch}.AppDir"
pkgbuild_dir="$work_dir/arch-package"
out_dir="$work_dir/out"
plugin_path_dir="$work_dir/plugin-path"
mkdir -p "$stage_dir" "$appdir" "$pkgbuild_dir" "$out_dir" "$plugin_path_dir"

cmake -S "$project_dir" -B "$build_dir" \
    -DCMAKE_BUILD_TYPE=Release -DSKREENSAVER_PACKAGE_VERSION="$app_version" -DSKREENSAVER_MILKDROP=ON -DSKREENSAVER_REQUIRE_PROJECTM=ON \
    -DSKREENSAVER_PHOSPHENE=ON -DSKREENSAVER_PROJECTM_ARCHIVE= \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DCMAKE_INSTALL_BINDIR=bin \
    -DCMAKE_INSTALL_DATADIR=share
cmake --build "$build_dir" --parallel
DESTDIR="$stage_dir" cmake --install "$build_dir"

binary="$stage_dir/usr/bin/skreensaver"
desktop_file="$stage_dir/usr/share/applications/skreensaver.desktop"
icon_file="$project_dir/assets/skreensaver.png"
[[ -x "$binary" ]] || die "CMake did not install the Skreensaver executable."
[[ -f "$desktop_file" ]] || die "CMake did not install the desktop entry."
[[ -f "$icon_file" ]] || die "Missing application icon: $icon_file"
appimage_icon="$work_dir/skreensaver.png"
"$image_magick_bin" "$icon_file" \
    -resize 512x512 -background none -gravity center \
    -extent 512x512 "$appimage_icon"

projectm_soname="$(ldd "$binary" | awk '/libprojectM-4[.]so/ && $3 ~ /^\// {print $1}')"
[[ -n "$projectm_soname" ]] || die "Expected dynamic linkage to libprojectM-4."
player_dir="$stage_dir/usr/bin/skreensaver-phosphene"
[[ -x "$player_dir/phosphene-player" && -s "$player_dir/all.tsv" ]] ||
    die "Missing installed Phosphene player or playlist."
# Use the same tree for makepkg, the portable tarball and AppImage.
content="$work_dir/content"
mkdir -p "$content/usr/bin" "$content/usr/share/skreensaver"
cp -R "$player_dir" "$content/usr/bin/"
cp -R "$work_dir/local-r5" "$content/usr/share/skreensaver/"
cp -R "$work_dir/MilkDrop" "$content/usr/share/projectM"
tar -C "$content" -cf "$pkgbuild_dir/visuals.tar" usr
visuals_sha="$(sha256sum "$pkgbuild_dir/visuals.tar" | awk '{print $1}')"

install -m 0755 "$binary" "$pkgbuild_dir/skreensaver"
install -m 0644 "$desktop_file" "$pkgbuild_dir/skreensaver.desktop"
install -m 0644 "$project_dir/README.md" "$pkgbuild_dir/README.md"
install -m 0644 "$project_dir/LICENSE" "$pkgbuild_dir/LICENSE"
binary_sha="$(sha256sum "$pkgbuild_dir/skreensaver" | awk '{print $1}')"
desktop_sha="$(sha256sum "$pkgbuild_dir/skreensaver.desktop" | awk '{print $1}')"
readme_sha="$(sha256sum "$pkgbuild_dir/README.md" | awk '{print $1}')"
license_sha="$(sha256sum "$pkgbuild_dir/LICENSE" | awk '{print $1}')"
cat > "$pkgbuild_dir/PKGBUILD" <<PKGBUILD
pkgname=skreensaver
pkgver=${app_version}
pkgrel=1
pkgdesc='Audio-reactive visual screensaver for Wayland and X11'
arch=('${machine_arch}')
license=('MIT' 'custom:ThirdPartyVisuals')
options=('!debug' '!strip')
depends=('glibc' 'gcc-libs' 'qt6-base' 'qt6-wayland' 'wayland' 'libxcb' 'libglvnd' 'sdl3' 'libprojectm' 'sdl2-compat' 'gdk-pixbuf2' 'libpulse')
optdepends=('pulse-native-provider: enable system audio capture')
source=('skreensaver' 'skreensaver.desktop' 'README.md' 'LICENSE' 'visuals.tar')
sha256sums=('${binary_sha}' '${desktop_sha}' '${readme_sha}' '${license_sha}' '${visuals_sha}')

package() {
    cp -a "\$srcdir/usr" "\$pkgdir/"
    install -Dm755 "\$srcdir/skreensaver" "\$pkgdir/usr/bin/skreensaver"
    # Only these two files are ELF binaries. Skip makepkg's full-tree strip pass.
    strip --strip-unneeded "\$pkgdir/usr/bin/skreensaver" "\$pkgdir/usr/bin/skreensaver-phosphene/phosphene-player"
    install -Dm644 "\$srcdir/skreensaver.desktop" "\$pkgdir/usr/share/applications/skreensaver.desktop"
    install -Dm644 "\$srcdir/README.md" "\$pkgdir/usr/share/doc/skreensaver/README.md"
    install -Dm644 "\$srcdir/LICENSE" "\$pkgdir/usr/share/licenses/skreensaver/LICENSE"
}
PKGBUILD

(
    cd -- "$pkgbuild_dir"
    PKGEXT='.pkg.tar.zst' makepkg --force --nodeps --noconfirm --cleanbuild --clean --nosign
)
arch_package="$pkgbuild_dir/skreensaver-${app_version}-1-${machine_arch}.pkg.tar.zst"
[[ -f "$arch_package" ]] || die "makepkg did not produce the main .pkg.tar.zst package."
arch_output="$out_dir/skreensaver-${app_version}-${machine_arch}.pkg.tar.zst"
install -m 0644 "$arch_package" "$arch_output"

# Make the AppDir desktop entry relocatable and use the bundled icon.
app_desktop="$work_dir/skreensaver-appimage.desktop"
sed -e 's#^Exec=.*#Exec=skreensaver#' \
    -e 's#^Icon=.*#Icon=skreensaver#' \
    "$desktop_file" > "$app_desktop"
if command -v desktop-file-validate >/dev/null 2>&1; then
    desktop-file-validate "$app_desktop"
fi

# Keep the CLI appimage tools usable on builders without FUSE.
export APPIMAGE_EXTRACT_AND_RUN=1
# The bundled strip in linuxdeploy is too old for Arch libraries with RELR sections.
export NO_STRIP=1
ln -s "$qt_plugin_bin" "$plugin_path_dir/linuxdeploy-plugin-qt"
export PATH="$plugin_path_dir:$PATH"
if [[ -z "${QMAKE:-}" ]]; then
    QMAKE="$(command -v qmake6 || command -v qmake || true)"
    [[ -z "$QMAKE" ]] || export QMAKE
fi
[[ -n "${QMAKE:-}" ]] || die "qmake6 is required to locate Qt's Wayland platform plugin."
qt_plugins_dir="$("$QMAKE" -query QT_INSTALL_PLUGINS 2>/dev/null || true)"
platform_dir="$qt_plugins_dir/platforms"
[[ -d "$platform_dir" ]] || die "Qt platform plugin directory not found: $platform_dir"
# Keep optional KDE image-format plugins out of the bundle. They are not used
# by Skreensaver and can depend on system-only codecs. Also skip optional
# plugins whose shared-library dependencies are not installed on the build host.
qt_plugins_staged="$work_dir/qt-plugins"
mkdir -p "$qt_plugins_staged"
for category_dir in "$qt_plugins_dir"/*; do
    [[ -d "$category_dir" ]] || continue
    category="$(basename -- "$category_dir")"
    mkdir -p "$qt_plugins_staged/$category"
    for plugin_file in "$category_dir"/*.so "$category_dir"/*.so.*; do
        [[ -f "$plugin_file" ]] || continue
        plugin_name="$(basename -- "$plugin_file")"
        if [[ "$category" == imageformats && "$plugin_name" == kimg_*.so* ]]; then
            printf 'Skipping optional Qt image plugin: %s\n' "$plugin_name"
            continue
        fi
        missing_deps="$(ldd "$plugin_file" 2>/dev/null | grep 'not found' || true)"
        if [[ -n "$missing_deps" ]]; then
            printf 'Skipping Qt plugin with missing dependencies: %s\n%s\n' "$plugin_name" "$missing_deps"
            continue
        fi
        cp -L -- "$plugin_file" "$qt_plugins_staged/$category/$plugin_name"
    done
done

wayland_plugins=()
shopt -s nullglob
for plugin_file in "$qt_plugins_staged/platforms"/libqwayland*.so; do
    [[ -f "$plugin_file" ]] && wayland_plugins+=("$(basename -- "$plugin_file")")
done
shopt -u nullglob
[[ ${#wayland_plugins[@]} -gt 0 ]] || die "No usable Qt Wayland platform plugin found in $platform_dir; install qt6-wayland and its dependencies."
EXTRA_PLATFORM_PLUGINS="$(printf '%s;' "${wayland_plugins[@]}")"
EXTRA_PLATFORM_PLUGINS="${EXTRA_PLATFORM_PLUGINS%;}"
export EXTRA_PLATFORM_PLUGINS

# Point the Qt deploy plugin at the curated plugin tree while preserving all
# other paths and version information returned by the real qmake.
real_qmake="$QMAKE"
qmake_wrapper="$work_dir/qmake-linuxdeploy"
cat > "$qmake_wrapper" <<'QMAKE_WRAPPER'
#!/usr/bin/env bash
set -euo pipefail
if [[ "$#" -eq 1 && "$1" == -query ]]; then
    "$REAL_QMAKE" "$@" | while IFS= read -r line; do
        case "$line" in
            QT_INSTALL_PLUGINS:*) printf 'QT_INSTALL_PLUGINS:%s\n' "$QT_PLUGIN_ROOT" ;;
            *) printf '%s\n' "$line" ;;
        esac
    done
else
    exec "$REAL_QMAKE" "$@"
fi
QMAKE_WRAPPER
chmod +x "$qmake_wrapper"
export REAL_QMAKE="$real_qmake"
export QT_PLUGIN_ROOT="$qt_plugins_staged"
export QMAKE="$qmake_wrapper"

# Only stage the player during dependency discovery.
mkdir -p "$appdir/usr"
cp -a "$content/usr/bin" "$appdir/usr/"
# The player dynamically loads gdk-pixbuf, so ldd alone cannot discover it.
sdl2="$(ldd "$player_dir/phosphene-player" | awk '/libSDL2-2[.]0[.]so/ && $3 ~ /^\// {print $3}')"
[[ -f "$sdl2" ]] || die "Missing SDL2 runtime for Phosphene."
pixbuf="$(pkg-config --variable=libdir gdk-pixbuf-2.0)/libgdk_pixbuf-2.0.so.0"
[[ -f "$pixbuf" ]] || die "Missing gdk-pixbuf2 runtime."
"$linuxdeploy_bin" \
    --appdir "$appdir" \
    --executable "$binary" \
    --library "$sdl2" --library "$pixbuf" \
    --desktop-file "$app_desktop" \
    --icon-file "$appimage_icon" \
    --plugin qt

[[ -x "$appdir/AppRun" ]] || die "linuxdeploy did not create an executable AppRun."
[[ -f "$appdir/usr/lib/$projectm_soname" ]] || die "linuxdeploy omitted $projectm_soname from AppDir."
missing="$(LD_LIBRARY_PATH="$appdir/usr/lib" ldd "$appdir/usr/bin/skreensaver" | awk '/not found/')"
[[ -z "$missing" ]] || die "Unresolved AppDir dependencies: $missing"
player="$appdir/usr/bin/skreensaver-phosphene/phosphene-player"
[[ -x "$player" ]] || die "Missing AppDir Phosphene player."
missing="$(LD_LIBRARY_PATH="$appdir/usr/lib" ldd "$player" | awk '/not found/')"
[[ -z "$missing" ]] || die "Missing Phosphene dependencies: $missing"
# makepkg has already consumed visuals.tar. Move the data without recopying it.
mkdir -p "$appdir/usr/share/skreensaver"
mv "$content/usr/share/projectM" "$appdir/usr/share/"
mv "$content/usr/share/skreensaver/local-r5" "$appdir/usr/share/skreensaver/"
install -m 0644 "$project_dir/README.md" "$appdir/README.md"
install -m 0644 "$project_dir/LICENSE" "$appdir/LICENSE"

appimage_output="$out_dir/skreensaver-${app_version}-${machine_arch}.AppImage"
"$appimagetool_bin" "$appdir" "$appimage_output"
chmod +x "$appimage_output"

tar_output="$out_dir/skreensaver-${app_version}-${machine_arch}.tar.gz"
tar -C "$work_dir" -czf "$tar_output" "$(basename -- "$appdir")"

if [[ "${WITH_PRESETS:-0}" == 1 ]]; then
    pack="skreensaver-presets-${app_version}.tar.zst"
    tar --zstd -C "$work_dir" -cf "$out_dir/$pack" MilkDrop
    tar --zstd -tf "$out_dir/$pack" >/dev/null
    install -m 0644 "$out_dir/$pack" "$dist_dir/"
    printf 'Created %s\n' "$pack"
fi
install -m 0644 "$arch_output" "$dist_dir/"
install -m 0644 "$tar_output" "$dist_dir/"
install -m 0755 "$appimage_output" "$dist_dir/"

printf '\nCreated packages in %s:\n' "$dist_dir"
printf '  %s\n' \
    "$(basename -- "$arch_output")" \
    "$(basename -- "$tar_output")" \
    "$(basename -- "$appimage_output")"
