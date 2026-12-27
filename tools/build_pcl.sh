#!/bin/sh
# Build the arm64 PCL static libraries from the sources installed with PixInsight.
# Usage: tools/build_pcl.sh [PIXINSIGHT_DIR] [WORK_DIR]
# The installation is only read. Libraries end up in WORK_DIR/lib/arm64.
set -eu
pi=${1:-/Applications/PixInsight}
work=${2:-.build/pcl}
[ -f "$pi/src/pcl/macosx/g++/makefile-arm64" ] || { echo "PCL sources not found in $pi" >&2; exit 1; }
sdk=$(xcrun --sdk macosx --show-sdk-path)
mkdir -p "$work/lib/arm64" "$work/src"
work=$(cd "$work" && pwd)
cp -R "$pi/src/pcl" "$pi/src/3rdparty" "$work/src/"
export PCLSRCDIR="$work/src" PCLINCDIR="$pi/include" PCLLIBDIR64="$work/lib/arm64" PCLBINDIR64="$work/lib/arm64"
for dir in pcl 3rdparty/lcms 3rdparty/lz4 3rdparty/zlib 3rdparty/zstd; do
   make="$work/src/$dir/macosx/g++"
   sed -i '' "s|-isysroot [^ ]*|-isysroot $sdk|" "$make/makefile-arm64"
   (cd "$make" && make -j "$(sysctl -n hw.ncpu)" -f makefile-arm64)
done
ls "$work/lib/arm64"
