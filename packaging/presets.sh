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
