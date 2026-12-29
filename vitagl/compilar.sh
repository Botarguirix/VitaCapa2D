#!/bin/bash
# Recomendado: hace una vitaGL que arranca unos 4 s antes, en vitagl/build/libvitaGL.a (CMakeLists.txt la usa si existe).
# Baja vitaGL (github.com/Rinnegatamante/vitaGL, LGPL-3.0) en el commit ee07531 y aplica vitagl.patch: compilador de shaders solo cuando
# hace falta, marcas de tiempo del arranque y sin logotipo.
set -e
export VITASDK=${VITASDK:-/usr/local/vitasdk}; export PATH=$VITASDK/bin:$PATH
H="$(cd "$(dirname "$0")" && pwd)"; D="$H/build"
if [ ! -d "$D/.git" ]; then
  mkdir -p "$D" && cd "$D" && git init -q && git remote add origin https://github.com/Rinnegatamante/vitaGL.git
  git fetch -q --depth 1 origin ee075319f1a3220db2fd12f67ff69591e7db2ccc && git checkout -q FETCH_HEAD
  git apply "$H/vitagl.patch"
fi
cd "$D" && make NO_DEBUG=1 LAZY_SHADER_COMPILER=1 NO_SPLASHSCREEN=1 -j4 >/dev/null && ls -la libvitaGL.a
