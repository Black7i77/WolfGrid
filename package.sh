#!/bin/sh
# Package an existing Linux x86-64 build using the type-2 AppImage runtime.
set -eu
cd "$(dirname "$0")"
: "${RUNTIME:?Set RUNTIME to the path of the x86-64 AppImage runtime}"
: "${BINARY:=./wolfgrid}"
: "${OUTPUT:=WolfGrid-v0.1-x86_64.AppImage}"
: "${MKSQUASHFS:=mksquashfs}"
test -f "$RUNTIME" && test -x "$BINARY"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
app="$tmp/AppDir"
mkdir -p "$app"
cp "$BINARY" "$app/wolfgrid"
cp -r assets wolfgrid.desktop README.md LICENSE NOTICES.md "$app/"
cp assets/wolfgrid.svg "$app/"
ln -s wolfgrid.svg "$app/.DirIcon"
if [ -n "${SDL_LIBRARY:-}" ]; then
    mkdir "$app/lib"
    cp -L "$SDL_LIBRARY" "$app/lib/libSDL2-2.0.so.0"
fi
cat > "$app/AppRun" <<'SCRIPT'
#!/bin/sh
set -eu
base=${APPDIR:-$(dirname "$0")}
if [ -d "$base/lib" ]; then
    export LD_LIBRARY_PATH="$base/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi
exec "$base/wolfgrid" "$@"
SCRIPT
chmod 755 "$app/AppRun" "$app/wolfgrid"
"$MKSQUASHFS" "$app" "$tmp/fs" -all-root -noappend -no-progress -comp gzip -processors 2
cat "$RUNTIME" "$tmp/fs" > "$OUTPUT"
chmod 755 "$OUTPUT"
