#!/usr/bin/env bash
set -euo pipefail

project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
build_dir="${BUILD_DIR:-$project_dir/build/windows-ucrt64}"
dist_dir="${DIST_DIR:-$project_dir/dist-windows}"
app_version="${APP_VERSION:-$(tr -d '\r\n' < "$project_dir/VERSION")}"

die() {
    printf 'dist-windows.sh: %s\n' "$*" >&2
    exit 1
}

[[ "${MSYSTEM:-}" == UCRT64 ]] || die "Run this script from the MSYS2 UCRT64 terminal (MSYSTEM=UCRT64)."
[[ "$app_version" =~ ^[0-9]+(\.[0-9]+)*$ ]] || die "Could not read a valid version from VERSION; set APP_VERSION explicitly."

for command_name in cmake ldd objdump zip cygpath awk sort find; do
    command -v "$command_name" >/dev/null 2>&1 || die "Missing required command: $command_name"
done

windeployqt_bin="${WINDEPLOYQT:-$(command -v windeployqt6 || command -v windeployqt || true)}"
[[ -n "$windeployqt_bin" && -x "$windeployqt_bin" ]] || die "windeployqt6 is required; install the Qt 6 tools in the UCRT64 environment."

iscc_bin="${ISCC:-}"
if [[ -z "$iscc_bin" ]]; then
    for candidate in ISCC.exe iscc.exe iscc; do
        iscc_bin="$(command -v "$candidate" || true)"
        [[ -z "$iscc_bin" ]] || break
    done
fi
if [[ -z "$iscc_bin" ]] && command -v where.exe >/dev/null 2>&1; then
    iscc_windows_path="$(where.exe ISCC.exe 2>/dev/null | sed -n '1{s/\r$//;p;}' || true)"
    if [[ -n "$iscc_windows_path" ]]; then
        iscc_bin="$(cygpath -u "$iscc_windows_path")"
    fi
fi
if [[ "$iscc_bin" == [A-Za-z]:* ]]; then
    iscc_bin="$(cygpath -u "$iscc_bin")"
fi
[[ -n "$iscc_bin" && -x "$iscc_bin" ]] || die "Inno Setup 7 ISCC.exe was not found. Add it to PATH or set ISCC to its path."

if ! iscc_version="$("$iscc_bin" --version 2>&1)"; then
    die "Could not query the Inno Setup compiler version: $iscc_version"
fi
iscc_version_number="$(printf '%s\n' "$iscc_version" | grep -Eo '[0-9]+(\.[0-9]+)+' | head -n 1 || true)"
[[ "${iscc_version_number%%.*}" == 7 ]] || die "Inno Setup 7 is required; found: ${iscc_version:-unknown version}"

cmake -S "$project_dir" -B "$build_dir" -DCMAKE_BUILD_TYPE=Release -DSKREENSAVER_PACKAGE_VERSION="$app_version" -DSKREENSAVER_MILKDROP=ON -DSKREENSAVER_REQUIRE_PROJECTM=ON
cmake --build "$build_dir" --parallel
binary="$build_dir/skreensaver.exe"
[[ -f "$binary" ]] || die "CMake did not produce $binary."

mkdir -p "$build_dir" "$dist_dir"
work_dir="$(mktemp -d "$build_dir/package.XXXXXXXX")"
cleanup() {
    rm -rf -- "$work_dir"
}
trap cleanup EXIT
source "$project_dir/packaging/presets.sh"
stage_presets

payload_dir="$work_dir/payload"
out_dir="$work_dir/out"
mkdir -p "$payload_dir" "$out_dir"
cp -R "$work_dir/MilkDrop" "$payload_dir/"
cp -- "$binary" "$payload_dir/skreensaver.exe"
# Inspect the actual PE import, including the ABI suffix used by UCRT64.
projectm_dll="$(objdump -p "$binary" | awk 'tolower($0) ~ /dll name: (lib)?projectm-4(-[0-9]+)?[.]dll/ {sub(/\r$/, "", $3); print $3}')"
[[ -n "$projectm_dll" ]] || die "No projectM 4 DLL import in skreensaver.exe."
runtime_dir="${MINGW_PREFIX:-/ucrt64}/bin"
[[ -f "$runtime_dir/$projectm_dll" ]] || die "Install mingw-w64-ucrt-x86_64-libprojectm to supply $projectm_dll."
cp -- "$runtime_dir/$projectm_dll" "$payload_dir/"
cp -- "$project_dir/README.md" "$payload_dir/README.md"
cp -- "$project_dir/LICENSE" "$payload_dir/LICENSE.txt"

"$windeployqt_bin" --release --compiler-runtime --no-translations \
    --dir "$payload_dir" "$payload_dir/skreensaver.exe"

# Add every UCRT64 DLL dependency, including transitive dependencies.
dependency_prefix="${MINGW_PREFIX:-/ucrt64}/bin/"
while true; do
    copied=0
    while IFS= read -r dll_path; do
        [[ -f "$dll_path" ]] || continue
        dll_name="$(basename -- "$dll_path")"
        if [[ ! -f "$payload_dir/$dll_name" ]]; then
            cp -- "$dll_path" "$payload_dir/$dll_name"
            printf 'Copied UCRT64 dependency: %s\n' "$dll_name"
            copied=1
        fi
    done < <(
        find "$payload_dir" -type f \
            \( -iname '*.dll' -o -iname '*.exe' \) \
            -exec ldd {} \; 2>/dev/null |
        awk -v prefix="$dependency_prefix" 'index($3, prefix) == 1 {print $3}' |
        sort -u
    )
    [[ "$copied" -eq 1 ]] || break
done

missing_dependencies="$(
    find "$payload_dir" -type f \
        \( -iname '*.dll' -o -iname '*.exe' \) \
        -exec ldd {} \; 2>/dev/null |
    grep 'not found' || true
)"
[[ -z "$missing_dependencies" ]] || die "Unresolved runtime dependencies remain:\n$missing_dependencies"

[[ -s "$payload_dir/$projectm_dll" ]] || die "Missing projectM DLL in Windows payload."
[[ -s "$payload_dir/MilkDrop/Skreensaver-Aurora.milk" ]] || die "Missing starter preset."
archive_name="Skreensaver-${app_version}-ucrt64.zip"
installer_name="Skreensaver-${app_version}-x64-setup"
archive_stage="$out_dir/$archive_name"
(
    cd -- "$payload_dir"
    zip -q -r "$archive_stage" .
)
zip -T "$archive_stage" >/dev/null

payload_windows_path="$(cygpath -aw "$payload_dir")"
iss_file="$work_dir/skreensaver.iss"
cat > "$iss_file" <<INNO
#define MyAppName "Skreensaver"
#define MyAppVersion "${app_version}"

[Setup]
AppId={{74E0EB20-6291-4D41-B801-7E3607AB24C1}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
DefaultDirName={autopf}\\Skreensaver
DefaultGroupName=Skreensaver
UninstallDisplayIcon={app}\\skreensaver.exe
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=lowest
OutputBaseFilename=${installer_name}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchiveExtraction=full

[Tasks]
Name: "milkpack"; Description: "Download extra MilkDrop presets and textures from GitHub (Internet required)"; Flags: unchecked
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"

[Files]
Source: "${payload_windows_path}\\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "https://github.com/projectM-visualizer/presets-cream-of-the-crop/archive/0180df21f5e0bd39b9060cc5de420ed2f1f9e509.zip"; DestDir: "{app}\\MilkDrop"; DestName: "presets.zip"; ExternalSize: 250000000; Tasks: milkpack; Flags: external download extractarchive ignoreversion recursesubdirs createallsubdirs
Source: "https://github.com/projectM-visualizer/presets-milkdrop-texture-pack/archive/6368812f27bc747b517218fbf89d21d59afce4d9.zip"; DestDir: "{app}\\MilkDrop\\textures"; DestName: "textures.zip"; ExternalSize: 250000000; Tasks: milkpack; Flags: external download extractarchive ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\\Skreensaver"; Filename: "{app}\\skreensaver.exe"
Name: "{autodesktop}\\Skreensaver"; Filename: "{app}\\skreensaver.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\\skreensaver.exe"; Description: "Launch Skreensaver"; Flags: postinstall nowait skipifsilent
INNO

iss_windows_path="$(cygpath -aw "$iss_file")"
out_windows_path="$(cygpath -aw "$out_dir")"
"$iscc_bin" --output-dir="$out_windows_path" "$iss_windows_path"
installer_stage="$out_dir/${installer_name}.exe"
[[ -f "$installer_stage" ]] || die "Inno Setup completed without creating the installer."

if [[ "${WITH_PRESETS:-0}" == 1 ]]; then
    pack="skreensaver-presets-${app_version}.zip"
    (cd "$work_dir" && zip -q -r "$out_dir/$pack" MilkDrop)
    zip -T "$out_dir/$pack" >/dev/null
    cp -- "$out_dir/$pack" "$dist_dir/"
    printf 'Created %s\n' "$pack"
fi
cp -- "$archive_stage" "$dist_dir/$archive_name"
cp -- "$installer_stage" "$dist_dir/${installer_name}.exe"

printf '\nCreated Windows packages in %s:\n' "$dist_dir"
printf '  %s\n' "$archive_name" "${installer_name}.exe"
