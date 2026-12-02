#!/bin/sh
set -e
cd "$(dirname "$0")"

echo "COPYING FILES..."
rm -rf ./package/usr/bin ./package/usr/share/pixmaps ./package/usr/share/doc/qtmips64
mkdir -p ./package/usr/bin ./package/usr/share/pixmaps
cp -a ../../release/bin/. ./package/usr/bin/
if [ -d ../../release/share ]; then
  cp -a ../../release/share/. ./package/usr/share/
fi

mkdir -p ./package/usr/share/doc/qtmips64
for pdf in QtMips64-manual.pdf QtMips64-set-instr.pdf; do
  if [ -f "../../site/$pdf" ]; then
    cp "../../site/$pdf" ./package/usr/share/doc/qtmips64/
  else
    echo "WARNING: falta $pdf; el paquete no incluirá ese PDF." >&2
  fi
done
echo "DONE."
exit 0
