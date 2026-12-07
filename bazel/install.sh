#!/usr/bin/env bash
# Installs flake-top-panel from a Bazel build. Run it through Bazel:
#
#   bazel run --config=release //:install -- [options]
#   bazel build --config=release //:install && sudo bazel-bin/install [options]
#
# Options:
#   --prefix=DIR      installation prefix (default: /usr/local)
#   --destdir=DIR     stage the files under DIR, as DESTDIR does for make
#   --no-kwin-plugin  leave out the KWin app-bridge script
set -euo pipefail

prefix=/usr/local
destdir=
kwin_plugin=1
for arg in "$@"; do
  case "$arg" in
    --prefix=*) prefix="${arg#*=}" ;;
    --destdir=*) destdir="${arg#*=}" ;;
    --no-kwin-plugin) kwin_plugin=0 ;;
    -h|--help) sed -n '2,10s/^# \{0,1\}//p' "$0"; exit 0 ;;
    *) echo "install: unknown option: $arg" >&2; exit 64 ;;
  esac
done

# `bazel run` starts us inside the runfiles tree; bazel-bin/install does not.
runfiles="${RUNFILES_DIR:-$0.runfiles}"
src="$runfiles/_main"
if [[ ! -x "$src/flake-top-panel" ]]; then
  echo "install: no build found in $src; run this through Bazel (see above)" >&2
  exit 1
fi

# `bazel run` runs us from the runfiles; resolve relative paths against the
# directory Bazel was started in.
resolve() {
  case "$1" in
    /*|'') printf '%s' "$1" ;;
    *) printf '%s/%s' "${BUILD_WORKING_DIRECTORY:-$PWD}" "$1" ;;
  esac
}
destdir="$(resolve "$destdir")"
root="$destdir$prefix"

install -Dm755 "$src/flake-top-panel" "$root/bin/flake-top-panel"

shell_dir="$root/share/flake-top-panel/shell"
rm -rf "$shell_dir"
mkdir -p "$shell_dir"
# -L: the runfiles are symlinks to the sources.
cp -RL "$src/res/shell/." "$shell_dir/"

if (( kwin_plugin )); then
  kwin_dir="$root/share/kwin/scripts/marcus-app-bridge"
  rm -rf "$kwin_dir"
  mkdir -p "$kwin_dir"
  cp -RL "$src/plugins/kde/app-bridge/metadata.json" "$src/plugins/kde/app-bridge/contents" "$kwin_dir/"
fi

echo "Installed flake-top-panel to $root"
