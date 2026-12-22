APP_VERSION=0.8.1
ARTIFACT="GBA-S40-$APP_VERSION"
GPSP="$EXAMPLE_DIR/../core/gpsp"
APP_FLAGS=("-I$EXAMPLE_DIR/native" "-I$GPSP" "-I$GPSP/libretro" "-I$GPSP/libretro/libretro-common/include")
APP_SOURCES=("$EXAMPLE_DIR/native/gba_s40.c" "$EXAMPLE_DIR/native/s40_filestream.c" "$EXAMPLE_DIR/native/intro3d.c")
