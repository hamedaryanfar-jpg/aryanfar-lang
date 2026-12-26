#!/bin/sh
set -e

INSTALL_DIR="${ARYANFAR_HOME:-$HOME/.local/aryanfar}"
BIN_DIR="$HOME/.local/bin"

echo "Installing Aryanfar Compiler v0.2..."

mkdir -p "$INSTALL_DIR/bin" "$INSTALL_DIR/runtime" "$BIN_DIR"

# If running from inside the aryanfar-lang repo, build directly from local source
if [ -f "Makefile" ] && [ -f "src/main.cpp" ]; then
    make
    cp bin/aryanfar "$INSTALL_DIR/bin/aryanfar"
    cp runtime/af_gpu.m "$INSTALL_DIR/runtime/af_gpu.m"
else
    TMP_DIR="$(mktemp -d)"
    trap 'rm -rf "$TMP_DIR"' EXIT
    REPO_URL="${ARYANFAR_REPO:-https://github.com/hamedaryanfar-jpg/aryanfar-lang.git}"
    echo "Cloning $REPO_URL..."
    git clone --depth 1 "$REPO_URL" "$TMP_DIR/aryanfar"
    cd "$TMP_DIR/aryanfar"
    make
    cp bin/aryanfar "$INSTALL_DIR/bin/aryanfar"
    cp runtime/af_gpu.m "$INSTALL_DIR/runtime/af_gpu.m"
fi

ln -sf "$INSTALL_DIR/bin/aryanfar" "$BIN_DIR/aryanfar"

echo ""
echo "Aryanfar installed successfully to: $BIN_DIR/aryanfar"
case ":$PATH:" in
    *":$BIN_DIR:"*) ;;
    *)
        echo ""
        echo "Add Aryanfar to your PATH by running:"
        echo "  export PATH=\"\$HOME/.local/bin:\$PATH\""
        ;;
esac
echo ""
echo "Try it now:"
echo "  aryanfar new myapp && cd myapp && aryanfar run app.af"
