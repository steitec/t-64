#!/bin/bash
# Publishes the standalone web flasher of a release to the gh-pages branch, served at https://steitec.github.io/t-64/.
# The app comes from the GitHub release of the tag; bootloader and partition table (partitions_standalone.csv) come
# from the local build: run `pio run -e tdeck` before.
# Usage: scripts/publish_web_flasher.sh v0.3.0
# Trial without publishing: SITE_DIR=/tmp/site scripts/publish_web_flasher.sh v0.3.0
set -euo pipefail
TAG=${1:?tag, e.g. v0.3.0}
VER=${TAG#v}
NAME=T-64
REPO=steitec/t-64
APP=t-64-$TAG-app.bin
ROOT=$(git rev-parse --show-toplevel)
BUILD=$ROOT/.pio/build/tdeck
TMP=$(mktemp -d)
WT=
cleanup() {
    rm -rf "$TMP"
    if [ -n "$WT" ]; then git -C "$ROOT" worktree remove --force "$WT"; fi
}
trap cleanup EXIT

# Build the whole site first; nothing is touched if a step fails.
SITE=$TMP/site
mkdir "$SITE"
gh release download "$TAG" -R "$REPO" -D "$SITE" -p "$APP" -p SHA256SUMS
(cd "$SITE" && sha256sum -c SHA256SUMS)
cp "$BUILD/bootloader.bin" "$BUILD/partitions.bin" "$SITE"
head -c $((0x5000)) /dev/zero | tr '\0' '\377' > "$SITE/nvs-empty.bin"  # clears settings of another firmware
(cd "$SITE" && sha256sum -- *.bin > SHA256SUMS)
sed "s/__VERSION__/$VER/" "$ROOT/web/index.html" > "$SITE/index.html"
curl -sSfL -o "$SITE/screenshot.png" https://raw.githubusercontent.com/wiki/steitec/t-64/images/basic.png
touch "$SITE/.nojekyll"

# new_install_prompt_erase must be true: with false, ESP Web Tools erases the whole flash without asking.
manifest() {  # name, then pairs of file and offset
    local name=$1 parts=""
    shift
    while [ $# -gt 0 ]; do
        [ -f "$SITE/$1" ] || { echo "missing: $1"; exit 1; }
        parts+="${parts:+, }{ \"path\": \"$1\", \"offset\": $(($2)) }"
        shift 2
    done
    cat > "$SITE/$name" <<JSON
{
  "name": "$NAME",
  "version": "$VER",
  "new_install_prompt_erase": true,
  "new_install_improv_wait_time": 0,
  "builds": [
    { "chipFamily": "ESP32-S3", "parts": [ $parts ] }
  ]
}
JSON
}
manifest manifest-install.json bootloader.bin 0x0 partitions.bin 0x8000 nvs-empty.bin 0x9000 "$APP" 0x10000
manifest manifest-update.json "$APP" 0x10000

if [ -n "${SITE_DIR:-}" ]; then
    mkdir -p "$SITE_DIR"
    cp -a "$SITE/." "$SITE_DIR"
    echo "trial: site in $SITE_DIR, nothing published"
    exit 0
fi

WT=$(mktemp -d)
if git -C "$ROOT" ls-remote --exit-code --heads origin gh-pages > /dev/null; then
    git -C "$ROOT" fetch -q origin gh-pages
    git -C "$ROOT" worktree add -q -B gh-pages "$WT" FETCH_HEAD
    git -C "$WT" rm -rqf --ignore-unmatch .
else
    git -C "$ROOT" worktree add -q --orphan -b gh-pages "$WT"
fi
cp -a "$SITE/." "$WT"
git -C "$WT" add -A
git -C "$WT" commit -qm "Web flasher for $NAME $VER"
git -C "$WT" push -q origin gh-pages
echo "published $TAG to gh-pages"
