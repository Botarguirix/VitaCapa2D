#!/bin/bash
# Compila la capa y el ejemplo: build/ejemplo.vpk. Necesita VitaSDK (variable VITASDK) y ninja.
export VITASDK=${VITASDK:-/usr/local/vitasdk}; export PATH=$VITASDK/bin:$PATH
cd "$(dirname "$0")" && mkdir -p build && rm -f build/ejemplo.vpk
# En Windows, vita-elf-create se cierra (0xC0000374) con ciertas disposiciones del ejecutable: se reintenta con más relleno.
for r in 16 24 32; do
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DRELLENO=$r >/dev/null || exit 1
    ninja -C build > build/salida.txt 2>&1; rc=$?
    cat build/salida.txt
    [ $rc = 0 ] && break
    grep -q 3221226356 build/salida.txt || exit $rc
done
[ $rc = 0 ] && ls -la build/ejemplo.vpk
exit $rc
