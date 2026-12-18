# The Darkening's converter (docs/CONVERTER.md): darkening_convert.dll, which Iblis Engine loads once to make the
# mod's art and sound from the player's own Diablo and Hellfire archives, and darkening_convert_cli, the same
# converter run from the command line (its checks). The repository's own code, not Devilution's (that is native/).
#   cmake -S convert -B convert/build -G Ninja -DIBLIS_ENGINE_INCLUDE=<Iblis-Engine>/engine/include
#   ninja -C convert/build
cmake_minimum_required(VERSION 3.20)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
project(DarkeningConvert CXX)
set(CMAKE_CXX_STANDARD 17)
set(IBLIS_ENGINE_INCLUDE "${CMAKE_SOURCE_DIR}/../../iblis-engine/engine/include" CACHE PATH "Iblis Engine's engine/include")
set(SOURCES ${CMAKE_SOURCE_DIR}/src/convert.cpp ${CMAKE_SOURCE_DIR}/src/mpq.cpp ${CMAKE_SOURCE_DIR}/src/wav.cpp
    ${CMAKE_SOURCE_DIR}/src/sprite.cpp
    ${CMAKE_SOURCE_DIR}/src/levels.cpp)
add_library(darkening_convert SHARED ${SOURCES})
add_executable(darkening_convert_cli ${SOURCES} ${CMAKE_SOURCE_DIR}/src/cli.cpp)
foreach(target darkening_convert darkening_convert_cli)
  target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/src ${IBLIS_ENGINE_INCLUDE})
  if(MSVC)
    target_compile_options(${target} PRIVATE /O2 /EHsc /W3)
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
  else()
    target_compile_options(${target} PRIVATE -O2 -Wall)
    find_package(Threads REQUIRED)
    target_link_libraries(${target} PRIVATE Threads::Threads)
  endif()
endforeach()
