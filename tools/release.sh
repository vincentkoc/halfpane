#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

tag=${1:-}
mode=${2:-}
if [[ ! $tag =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ || ( -n $mode && $mode != --publish ) ]]; then
  echo "Usage: tools/release.sh v0.1.0 [--publish]"
  exit 2
fi
: "${MPY_DIR:?Set MPY_DIR to a MicroPython 1.26 folder}"

tools/version.py "$tag"
out=build/release
rm -rf "$out" && mkdir -p "$out/dist"
tools/notes.py "$tag" >"$out/notes.md"

if [ -n "$mode" ]; then
  git fetch -q origin main
  [ -z "$(git status --porcelain)" ] || { echo "Commit your changes first"; exit 1; }
  [ "$(git rev-parse HEAD)" = "$(git rev-parse origin/main)" ] || { echo "This is not the latest main"; exit 1; }
  [ -z "$(git ls-remote origin "refs/tags/$tag")" ] || { echo "$tag is already on GitHub"; exit 1; }
fi

find_compiler() {
  local prefix
  for prefix in "$@"; do
    if command -v "${prefix}gcc" >/dev/null; then
      echo "$prefix"
      return
    fi
  done
  echo "Install one of these compilers: $*" >&2
  return 1
}
arm=$(find_compiler arm-none-eabi-)
riscv=$(find_compiler riscv64-unknown-elf- riscv32-unknown-elf- riscv32-esp-elf-)
xtensa=$(find_compiler xtensa-esp32-elf-)
python3 -c "import elftools, ar" 2>/dev/null || { echo "Run: pip install 'pyelftools>=0.25' ar"; exit 1; }

ALL=1 tools/everything.sh

make -s -C "$MPY_DIR/mpy-cross" -j4
module() {
  make -s -C mpy clean ARCH="$1" CROSS="$2"
  make -s -C mpy ARCH="$1" CROSS="$2" >"$out/$1.log" 2>&1 || { tail -5 "$out/$1.log"; return 1; }
  mkdir -p "$out/modules/$1"
  cp mpy/_halfpane.mpy "$out/modules/$1/"
}
module armv6m "$arm"
module armv7emsp "$arm"
module rv32imc "$riscv"
module xtensawin "$xtensa"
tools/mip.py "$out/modules" "$out/dist" "$tag"

mkdir "$out/halfpane-$tag"
cp src/*.c src/*.h LICENSE fonts/OFL*.txt "$out/halfpane-$tag/"
(cd "$out" && zip -qr "dist/halfpane-$tag-c.zip" "halfpane-$tag")
ls -l "$out/dist"

if [ -z "$mode" ]; then
  echo "Ready in $out. Nothing was published. Add --publish to tag and release it."
  exit
fi

git tag -m "Halfpane ${tag#v}" "$tag"
git push origin "$tag"
gh release create "$tag" --verify-tag --draft --title "Halfpane ${tag#v}" --notes-file "$out/notes.md" "$out"/dist/*
gh release edit "$tag" --draft=false
GOPROXY=https://proxy.golang.org go list -m "github.com/vincentkoc/halfpane@$tag"
echo "Released $tag. docs/releasing.md lists the registries that are left."
