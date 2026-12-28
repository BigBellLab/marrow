#!/bin/sh
# Verified SHA-256 installer for Marrow (https://github.com/BigBellLab/marrow) on macOS & Linux.
# Usage:
#   sh install.sh
#   MARROW_VERSION=0.1.0 sh install.sh
set -eu

REPO="BigBellLab/marrow"
INSTALL_DIR="${MARROW_INSTALL_DIR:-$HOME/.marrow/bin}"
VERSION="${MARROW_VERSION:-}"

need_cmd() {
    command -v "$1" >/dev/null 2>&1 || {
        echo "error: required command '$1' not found" >&2
        exit 1
    }
}

need_cmd curl
need_cmd tar
need_cmd uname

OS="$(uname -s)"
ARCH="$(uname -m)"
case "$OS/$ARCH" in
    Darwin/arm64)  HOST="macos-arm64" ;;
    Linux/x86_64)  HOST="linux-x86_64" ;;
    Linux/aarch64) HOST="linux-arm64" ;;
    Linux/arm64)   HOST="linux-arm64" ;;
    *)
        echo "error: no prebuilt Marrow archive for $OS/$ARCH (build from source with BLOOD 0.0.25+)" >&2
        exit 1
        ;;
esac

if [ -z "$VERSION" ]; then
    echo "Checking latest Marrow release from github.com/$REPO..."
    TAG="$(curl -fsSL -H 'User-Agent: marrow-installer' "https://api.github.com/repos/$REPO/releases/latest" \
        | sed -n 's/.*"tag_name"[[:space:]]*:[[:space:]]*"\([^"]*\)".*/\1/p' | head -n 1)"
    if [ -z "$TAG" ]; then
        echo "error: could not determine latest release tag. Set MARROW_VERSION=x.y.z or build from source." >&2
        exit 1
    fi
    VERSION="${TAG#v}"
fi

TAG="v$VERSION"
ARCHIVE="marrow-$VERSION-$HOST.tar.gz"
BASE_URL="https://github.com/$REPO/releases/download/$TAG"

TMP="$(mktemp -d "${TMPDIR:-/tmp}/marrow-install.XXXXXX")"
cleanup() { rm -rf "$TMP" || :; }
trap cleanup EXIT

echo "Downloading $ARCHIVE ($TAG)..."
curl -fsSL "$BASE_URL/$ARCHIVE" -o "$TMP/$ARCHIVE"
curl -fsSL "$BASE_URL/SHA256SUMS.txt" -o "$TMP/SHA256SUMS.txt"

(
    cd "$TMP"
    grep "  $ARCHIVE\$" SHA256SUMS.txt > archive.sha256 || {
        echo "error: $ARCHIVE not listed in SHA256SUMS.txt" >&2
        exit 1
    }
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum -c archive.sha256
    elif command -v shasum >/dev/null 2>&1; then
        shasum -a 256 -c archive.sha256
    else
        echo "error: neither sha256sum nor shasum found to verify download" >&2
        exit 1
    fi
)

mkdir -p "$TMP/extract" "$INSTALL_DIR"
tar -xzf "$TMP/$ARCHIVE" -C "$TMP/extract"

BIN="$(find "$TMP/extract" -type f -name marrow | head -n 1)"
if [ -z "$BIN" ]; then
    echo "error: marrow binary not found inside $ARCHIVE" >&2
    exit 1
fi

chmod 755 "$BIN"
cp "$BIN" "$INSTALL_DIR/marrow.new"
mv -f "$INSTALL_DIR/marrow.new" "$INSTALL_DIR/marrow"

echo "Installed Marrow $VERSION to $INSTALL_DIR/marrow"
"$INSTALL_DIR/marrow" --version
echo ""
echo "Add to PATH if needed:"
echo "  export PATH=\"$INSTALL_DIR:\$PATH\""
echo "Then run 'marrow init' inside any repository."
