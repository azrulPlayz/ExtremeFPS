#!/bin/sh
# Host-only checks. Requires g++ and Mesa libEGL/libGLESv2.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
CPP="$HERE/../../app/src/main/cpp"
OUT=$(mktemp -d)
LIBDIR=/usr/lib/x86_64-linux-gnu

g++ -std=c++17 -Wall -Wextra -fno-exceptions -fno-rtti -I"$HERE/include" -I"$CPP" \
    "$HERE/test_main.cpp" "$CPP/input/InputSystem.cpp" "$CPP/player/PlayerController.cpp" \
    "$CPP/scene/Scene.cpp" "$CPP/renderer/Renderer.cpp" "$CPP/renderer/Shader.cpp" \
    "$CPP/renderer/ArmAsset.cpp" "$CPP/renderer/ArmRenderer.cpp" "$CPP/animation/Skeleton.cpp" \
    "$CPP/animation/HandPose.cpp" "$CPP/animation/ArmAnimator.cpp" \
    "$LIBDIR/libEGL.so.1" "$LIBDIR/libGLESv2.so.2" -lpthread -o "$OUT/hosttest"
cp "$HERE/../../app/src/main/assets/models/arms.bin" "$OUT/"

cd "$OUT" && ./hosttest
echo "output: $OUT"
