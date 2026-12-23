cmake_minimum_required(VERSION 3.5)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain")
endif()

project(bbpsx_hello C)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "bloodbornePSX V")
set(VITA_TITLEID  "BBPS00001")
set(VITA_VERSION  "01.09")

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -std=gnu17 -O2 -Wl,-q")

add_executable(bbpsx_hello main.c)

target_link_libraries(bbpsx_hello
 ScePower_stub
  SceAudio_stub
  vitaGL vitashark SceShaccCgExt mathneon taihen_stub stdc++
  SceShaccCg_stub SceKernelDmacMgr_stub
  SceGxm_stub SceDisplay_stub SceCtrl_stub SceTouch_stub
  SceAppMgr_stub SceAppUtil_stub SceCommonDialog_stub SceSysmodule_stub
  SceLibKernel_stub SceKernelThreadMgr_stub SceSysmem_stub
  m c
)

vita_create_self(bbpsx_hello.self bbpsx_hello UNSAFE)
# the bubble's icon and LiveArea pictures: tools/make_livearea.py makes them; without them the VPK still builds, with a plain bubble
set(ART "")
foreach(f icon0.png pic0.png livearea/contents/bg.png livearea/contents/startup.png livearea/contents/template.xml)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/${f}")
    list(APPEND ART FILE "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/${f}" "sce_sys/${f}")
  endif()
endforeach()
# the character creator's heads and hair (tools/convert_looks.py), if made: it can also be put in ux0:data/bbpsx/
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/looks.bin")
  list(APPEND ART FILE "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/looks.bin" "looks.bin")
endif()
# pictures behind the title menu's other pages (tools/make_livearea.py), if made
foreach(k 1 2 3 4)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/art_${k}.bin")
    list(APPEND ART FILE "${CMAKE_CURRENT_SOURCE_DIR}/sce_sys/art_${k}.bin" "art_${k}.bin")
  endif()
endforeach()
vita_create_vpk(bbpsx_hello.vpk ${VITA_TITLEID} bbpsx_hello.self
  VERSION ${VITA_VERSION} NAME ${VITA_APP_NAME}
  ${ART}
)
