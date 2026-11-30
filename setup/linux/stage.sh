#!/bin/sh
set -e
cd "$(dirname "$0")"

echo "COPYING FILES..."
rm -rf ./package/usr/bin ./package/usr/share/pixmaps
mkdir -p ./package/usr/bin ./package/usr/share/pixmaps
cp -a ../../release/bin/. ./package/usr/bin/
if [ -d ../../release/share ]; then
  cp -a ../../release/share/. ./package/usr/share/
fi
echo "DONE."
exit 0
