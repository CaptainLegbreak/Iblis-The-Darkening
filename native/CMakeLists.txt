# The Darkening's native code (native/README.md): two libraries from the same sources, darkening.dll as Hellfire
# 1.01 makes its levels and darkening_diablo.dll as Diablo 1.09 does. Build with MSVC for x64 against Iblis Engine's
# mod interface:
#   cmake -S native -B native/build -G Ninja -DIBLIS_ENGINE_INCLUDE=<Iblis-Engine>/engine/include
#   ninja -C native/build
# and put both DLLs in the engine mod's native\ folder (tools/engine_pack.py --native does).
cmake_minimum_required(VERSION 3.20)
# msvc-wine (a cross build from Linux) links its test programs under Wine slowly: compile-only checks are enough
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
project(DarkeningNative CXX)
set(IBLIS_ENGINE_INCLUDE "${CMAKE_SOURCE_DIR}/../../iblis-engine/engine/include" CACHE PATH "Iblis Engine's engine/include")
file(GLOB DEVILUTION_SOURCES ${CMAKE_SOURCE_DIR}/devilution/Source/*.cpp)
foreach(target darkening darkening_diablo)
  add_library(${target} SHARED ${DEVILUTION_SOURCES} ${CMAKE_SOURCE_DIR}/src/darkening_native.cpp ${CMAKE_SOURCE_DIR}/src/devilution_stubs.cpp
    ${CMAKE_SOURCE_DIR}/src/darkening_spells.cpp ${CMAKE_SOURCE_DIR}/src/darkening_uniques.cpp ${CMAKE_SOURCE_DIR}/src/darkening_warrior.cpp ${CMAKE_SOURCE_DIR}/src/darkening_monk.cpp ${CMAKE_SOURCE_DIR}/src/darkening_quests.cpp
    ${CMAKE_SOURCE_DIR}/src/items_glue.cpp ${CMAKE_SOURCE_DIR}/src/darkening_stores.cpp)
  target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/src ${IBLIS_ENGINE_INCLUDE})
  # /EHs, not /EHsc: app_fatal throws through Devilution's extern "C" functions
  target_compile_options(${target} PRIVATE /O2 /EHs /W1)
  target_link_options(${target} PRIVATE /MAP)   # for crash reports (the engine logs library offsets)
endforeach()
# Devilution's items.cpp, whole: its names the rest has as stand-ins take a prefix (src/items_names.h)
set_source_files_properties(${CMAKE_SOURCE_DIR}/devilution/Source/items.cpp PROPERTIES
  COMPILE_OPTIONS "/FI${CMAKE_SOURCE_DIR}/src/items_names.h")
target_compile_definitions(darkening PRIVATE HELLFIRE)
