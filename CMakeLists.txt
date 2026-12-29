cmake_minimum_required(VERSION 3.16)
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain")
endif()
project(VitaCapa2D CXX C)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG")
set(CMAKE_C_FLAGS_RELEASE "-O2 -DNDEBUG")
add_compile_options(-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -ffast-math -ffunction-sections -fdata-sections)
add_link_options(-Wl,--gc-sections)

# La capa, como biblioteca: enlaza vitacapa2d desde tu proyecto
add_library(vitacapa2d STATIC src/archivos.cpp src/log.cpp src/ini.cpp src/dxt.cpp src/gfx.cpp src/audio.cpp src/stb_vorbis_impl.c
  src/sf/Graphics.cpp src/sf/Text.cpp src/sf/Audio.cpp src/sf/Window.cpp)
target_include_directories(vitacapa2d PUBLIC src)
set(VGL_LOCAL ${CMAKE_CURRENT_SOURCE_DIR}/vitagl/build/libvitaGL.a)   # la hace vitagl/compilar.sh (opcional)
if(EXISTS ${VGL_LOCAL})
  set(VITAGL_LIB ${VGL_LOCAL})
  target_compile_definitions(vitacapa2d PRIVATE VGL_INIT_MARKS)
else()
  set(VITAGL_LIB vitaGL)
endif()
target_link_libraries(vitacapa2d PUBLIC
  ${VITAGL_LIB} vitashark SceShaccCgExt mathneon taihen_stub SceShaccCg_stub png16 z m
  SceGxm_stub SceDisplay_stub SceCtrl_stub SceSysmodule_stub SceCommonDialog_stub SceAppMgr_stub
  SceAudio_stub SceAudiodec_stub ScePower_stub SceKernelDmacMgr_stub SceIme_stub SceTouch_stub)

# El ejemplo, solo si se compila este repositorio y no como parte de otro
if(NOT CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
  return()
endif()
if(NOT RELLENO)
  set(RELLENO 16)
endif()
add_executable(ejemplo ejemplo/main.cpp)
target_compile_definitions(ejemplo PRIVATE RELLENO=${RELLENO})
target_link_libraries(ejemplo vitacapa2d)
set(E ejemplo/sce_sys)
vita_create_self(eboot.bin ejemplo UNSAFE)
vita_create_vpk(ejemplo.vpk VCAP00001 eboot.bin VERSION 01.00 NAME "VitaCapa2D"
  FILE ejemplo/datos/bola.png datos/bola.png FILE ejemplo/datos/bip.wav datos/bip.wav
  FILE ejemplo/datos/musica.ogg datos/musica.ogg FILE ejemplo/datos/musica.aac datos/musica.aac
  FILE ejemplo/datos/fuente.ttf datos/fuente.ttf FILE ejemplo/datos/fuente-OFL.txt datos/fuente-OFL.txt
  FILE LICENSE LICENSE FILE LICENCIAS_TERCEROS.md LICENCIAS_TERCEROS.md
  FILE ${E}/icon0.png sce_sys/icon0.png
  FILE ${E}/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
  FILE ${E}/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
  FILE ${E}/livearea/contents/template.xml sce_sys/livearea/contents/template.xml)
