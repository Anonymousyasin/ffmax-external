#!/usr/bin/env bash
# Free Fire MAX external · build + deploy + run on device
# Termux / any rooted Android shell with an NDK installed.
#
#   ./ffmax.sh              build, deploy and run
#   ./ffmax.sh build        compile only
#   ./ffmax.sh deploy       copy the binary to /data/local/tmp
#   ./ffmax.sh run          launch it as root
#   ./ffmax.sh clean        remove build output
#
# Env overrides:
#   ABI=armeabi-v7a|arm64-v8a   default armeabi-v7a (the 2.135 offsets are 32-bit)
#   NDK=/path/to/ndk           else auto-detected
#   PKG=com.dts.freefiremax    game package the binary looks for
#   DEST=/data/local/tmp/eeeww where the binary lands on device

set -u

ROOT="$(cd "$(dirname "$0")" && pwd)"
ABI="${ABI:-armeabi-v7a}"
PKG="${PKG:-com.dts.freefiremax}"
PLATFORM="${PLATFORM:-android-23}"
BINARY_NAME="eeeww"
DEST="${DEST:-/data/local/tmp/$BINARY_NAME}"
BUILT="$ROOT/libs/$ABI/$BINARY_NAME"
REPO="${REPO:-Anonymousyasin/ffmax-external}"
RELEASE_URL="https://github.com/$REPO/releases/download/latest"

say() { printf '%s\n' "$*"; }
die() { printf 'error: %s\n' "$*" >&2; exit 1; }

find_ndk() {
    local dir
    for dir in \
        "${NDK:-}" \
        "${ANDROID_NDK_HOME:-}" \
        "${ANDROID_NDK_ROOT:-}" \
        "$HOME"/android-ndk* \
        "$HOME"/ndk* \
        "${PREFIX:-/nonexistent}"/opt/android-ndk* \
        "${PREFIX:-/nonexistent}"/ndk* \
        /opt/android-ndk* \
        /usr/local/android-ndk* \
        /data/data/com.aide.clone/no_backup/ndksupport-1710240003/android-ndk-aide; do
        [ -n "$dir" ] || continue
        if [ -x "$dir/ndk-build" ]; then
            say "$dir"
            return 0
        fi
    done
    return 1
}

do_build() {
    local ndk
    ndk="$(find_ndk)" || die "no NDK found · set NDK=/path/to/android-ndk"
    say "ndk    $ndk"
    say "abi    $ABI"
    say "pkg    $PKG"
    NDK_PROJECT_PATH="$ROOT" \
    NDK_APPLICATION_MK="$ROOT/jni/Application.mk" \
    "$ndk/ndk-build" -C "$ROOT" APP_ABI="$ABI" APP_PLATFORM="$PLATFORM" \
        || die "build failed"
    [ -f "$BUILT" ] || die "binary missing at $BUILT"
    say "built  $BUILT"
}

need_root() {
    su -c id >/dev/null 2>&1 || die "root required (su not available)"
}

do_download() {
    mkdir -p "$(dirname "$BUILT")"
    say "fetch   $RELEASE_URL/eeeww-$ABI"
    curl -fL --retry 3 -o "$BUILT" "$RELEASE_URL/eeeww-$ABI" || die "download failed"
    chmod 755 "$BUILT"
    say "ready   $BUILT"
}

do_deploy() {
    if [ ! -f "$BUILT" ]; then
        if find_ndk >/dev/null; then
            do_build
        else
            do_download
        fi
    fi
    need_root
    su -c "cat '$BUILT' > '$DEST' && chmod 755 '$DEST'" || die "deploy failed"
    say "deployed $DEST"
}

do_run() {
    need_root
    [ -f "$DEST" ] || do_deploy
    say "running · looking for $PKG"
    exec su -c "$DEST"
}

do_clean() {
    rm -rf "$ROOT/libs" "$ROOT/obj"
    say "cleaned"
}

case "${1:-all}" in
    all)      do_build; do_deploy; do_run ;;
    build)    do_build ;;
    download) do_download ;;
    deploy)   do_deploy ;;
    run)      do_run ;;
    clean)    do_clean ;;
    *)        say "usage: $0 [all|build|download|deploy|run|clean]"; exit 1 ;;
esac
