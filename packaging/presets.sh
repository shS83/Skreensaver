# Sourced by the two distribution scripts after their staging directories exist.
# Only copy files from an explicitly selected, redistributable collection.
stage_presets() {
    local target="$work_dir/MilkDrop" file rel
    mkdir -p "$target"
    install -m 0644 "$project_dir/presets/Skreensaver-Aurora.milk" "$target/"
    case "${WITH_PRESETS:-0}" in
        0) return 0 ;;
        1) ;;
        *) die "WITH_PRESETS must be 0 or 1." ;;
    esac
    [[ -n "${PRESETS_DIR:-}" && -d "$PRESETS_DIR" ]] ||
        die "Set PRESETS_DIR to a folder of presets and textures cleared for distribution."
    local root
    root="$(cd "$PRESETS_DIR" && pwd -P)"
    [[ "$root" != / && "$work_dir/" != "$root/"* ]] || die "Choose a separate preset directory."
    find "$root" -mindepth 1 -name '.*' -prune -o -type f \( -iname '*.milk' -o -iname '*.png' -o \
        -iname '*.jpg' -o -iname '*.jpeg' -o -iname '*.bmp' -o -iname '*.tga' -o \
        -iname '*.dds' -o -iname 'license*' -o -iname 'copying*' -o -iname '*.txt' -o -iname '*.md' \) \
        ! -iname '*.exe' ! -iname '*.dll' -print0 > "$work_dir/assets"
    local total=0
    while IFS= read -r -d '' file; do
        rel="${file#"$root"/}"
        case "${rel,,}" in
            *.milk) ((total+=1)) ;;
            *.png|*.jpg|*.jpeg|*.bmp|*.tga|*.dds|*.txt|*.md|license|copying|*/license|*/copying) ;;
            *) continue ;;
        esac
        install -Dm644 "$file" "$target/$rel"
    done < "$work_dir/assets"
    ((total>0)) || die "No .milk files in PRESETS_DIR."
    printf 'Staged %s additional presets.\n' "$total"
}

# Stage trusted local assets only. Redistribution requires separate permission.
stage_visual_content() {
    local archive="${PROJECTM_ARCHIVE:-$project_dir/projectM.tar.gz}"
    local r5="${R5_ROOT:-$project_dir/local-r5}"
    local unpack="$work_dir/projectM-data" data count dir
    [[ -s "$archive" ]] || die "Missing projectM preset archive: $archive"
    [[ -s "$r5/scenes/bin/your_logo.pur3s" ]] || die "Missing R5 scene data in $r5"
    mkdir -p "$unpack" "$work_dir/local-r5"
    tar -xzf "$archive" --no-same-owner --no-same-permissions -C "$unpack"
    [[ -z "$(find "$unpack" ! -type d ! -type f -print -quit)" ]] ||
        die "Unexpected links or special files in projectM archive."
    data="$unpack"
    if [[ -d "$unpack/usr/share/projectM" ]]; then
        data="$unpack/usr/share/projectM"
    elif [[ -d "$unpack/projectM" ]]; then
        data="$unpack/projectM"
    elif [[ -e "$unpack/usr" || -e "$unpack/etc" || -e "$unpack/home" ]]; then
        die "Unexpected projectM archive root."
    fi
    count="$(find "$data" -type f -iname '*.milk' -printf . | wc -c)"
    ((count > 0)) || die "Archive contains no MilkDrop presets."
    [[ -z "$(find "$data" -type f \( -iname '*.exe' -o -iname '*.dll' \) -print -quit)" ]] ||
        die "Unexpected executable in projectM archive."
    cp -R "$data/." "$work_dir/MilkDrop/"
    # Copy only the runtime resources, never the Windows installation.
    (
        cd "$r5"
        find scenes/bin -type f -name '*.pur3s' -print0
        find scenes -maxdepth 1 -type f -name '*.xml' -print0
        find shaders -type f -name '*.glsl' -print0
        find tex -type f \( -iname '*.png' -o -iname '*.jpg' -o -iname '*.jpeg' \) -print0
        find data -type f -name '*.t2n3v3' -print0
    ) > "$work_dir/r5-files"
    tar -C "$r5" --null -T "$work_dir/r5-files" -cf - | tar -xf - -C "$work_dir/local-r5"
    for dir in scenes/bin shaders tex data; do
        [[ -d "$work_dir/local-r5/$dir" ]] || die "Missing R5 resources: $dir"
    done
    printf 'Bundling %s presets and local R5 data. Verify redistribution rights before publishing.\n' "$count"
}

stage_windows_visuals() {
    local dest="$1" resources="$1/skreensaver-phosphene" src="$project_dir/phosphene"
    mkdir -p "$resources"
    cp -R "$work_dir/MilkDrop" "$work_dir/local-r5" "$dest/"
    cp -R "$src"/{*.frag,*.vert,*.tsv,*.t2n3v3,R4-assets} "$resources/"
    local player="$build_dir/phosphene/player/phosphene-player.exe"
    [[ -s "$player" ]] || die "Missing Windows Phosphene player: $player"
    cp "$player" "$resources/"
    # A child process looks beside its own EXE for runtime libraries.
    local runtime="${MINGW_PREFIX:-/ucrt64}/bin"
    [[ -s "$runtime/SDL2.dll" ]] || die "Install the UCRT64 SDL2 runtime."
    cp "$runtime/SDL2.dll" "$resources/"
    local dll
    for dll in SDL3.dll libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll; do
        if [[ -f "$runtime/$dll" ]]; then cp "$runtime/$dll" "$resources/"; fi
    done
}
