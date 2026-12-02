#!/bin/sh
set -e

if [ "$1" = "" ]; then
  echo "Usage: package.sh <App Version>"
  echo "eg: package.sh 1.5.0"
  exit 1
fi

if [ -z "$NFPM" ]; then
  NFPM=nfpm
fi

cd "$(dirname "$0")"

ARCH=$(uname -m)
case "$ARCH" in
  x86_64) ;;
  *) echo "unsupported arch: $ARCH" >&2; exit 1 ;;
esac
DEB_ARCH=amd64
ARCH_VER=$(printf '%s' "$1" | sed 's/[~-]/_/g')

rm -f ../qtmips64_*.deb ../qtmips64-*.rpm ../qtmips64-*.pkg.tar.zst

echo "BUILDING DEB..."
QTMIPS64_ARCH="$ARCH" QTMIPS64_VERSION="$1" QTMIPS64_RELEASE="" "$NFPM" package -p deb -f nfpm.yaml -t "../qtmips64_$1_${DEB_ARCH}.deb"

echo "BUILDING RPM..."
QTMIPS64_ARCH="$ARCH" QTMIPS64_VERSION="$1" QTMIPS64_RELEASE="1" "$NFPM" package -p rpm -f nfpm.yaml -t "../qtmips64-$1-1.${ARCH}.rpm"

echo "BUILDING ARCH..."
QTMIPS64_ARCH="$ARCH" QTMIPS64_VERSION="$ARCH_VER" QTMIPS64_RELEASE="1" "$NFPM" package -p archlinux -f nfpm.yaml -t "../qtmips64-${ARCH_VER}-1-${ARCH}.pkg.tar.zst"

echo "DONE."
exit 0
