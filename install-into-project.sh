#!/usr/bin/env bash
set -Eeuo pipefail

PROJECT_ROOT="${1:-}"

if [[ -z "$PROJECT_ROOT" ]]; then
    printf 'Usage: %s /absolute/path/to/UnrealProject\n' "$0" >&2
    exit 1
fi

PROJECT_ROOT="$(readlink -f "$PROJECT_ROOT")"

if [[ ! -d "$PROJECT_ROOT" ]]; then
    printf 'Project directory not found: %s\n' "$PROJECT_ROOT" >&2
    exit 1
fi

mapfile -t UPROJECTS < <(
    find "$PROJECT_ROOT" -maxdepth 1 -type f -name '*.uproject' -print
)

if [[ "${#UPROJECTS[@]}" -ne 1 ]]; then
    printf 'Expected exactly one .uproject in %s; found %s\n' \
        "$PROJECT_ROOT" "${#UPROJECTS[@]}" >&2
    exit 1
fi

DESTINATION="$PROJECT_ROOT/Plugins/UnrealOpenCoder"

if [[ -e "$DESTINATION" ]]; then
    printf 'Destination already exists: %s\n' "$DESTINATION" >&2
    exit 1
fi

mkdir -p "$PROJECT_ROOT/Plugins"

git clone \
    https://github.com/1Floki0525/UnrealOpenCoder.git \
    "$DESTINATION"

printf 'INSTALL_UNREAL_OPENCODER=PASS\n'
printf 'installed_plugin=%s\n' "$DESTINATION"
