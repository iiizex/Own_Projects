# 7ABA ARENA - CMake (Visual Studio "Open Folder", VS Code, CLion).
# Windows + MinGW (w64devkit)  : kayakhod raylib mn REQUIREMENTS/raylib
# Linux / macOS                : khass raylib mtsalla (pkg-config) wla FetchContent
cmake_minimum_required(VERSION 3.16)
project(arena C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(LOGIC src/util.c src/map.c src/grid.c src/bike.c src/game.c src/bot.c src/skins.c src/profile.c)
set(NETSRC src/net.c src/online.c)
set(FRONT src/main.c src/render.c src/hud.c src/ui.c src/audio.c src/postfx.c ${NETSRC})

# ---- raylib ----
set(BUNDLED ${CMAKE_SOURCE_DIR}/REQUIREMENTS/raylib)
if(WIN32 AND EXISTS ${BUNDLED}/lib/libraylib.a)
  add_library(raylib STATIC IMPORTED)
  set_target_properties(raylib PROPERTIES IMPORTED_LOCATION ${BUNDLED}/lib/libraylib.a
                        INTERFACE_INCLUDE_DIRECTORIES ${BUNDLED}/include)
  set(RL_EXTRA opengl32 gdi32 winmm shell32)
else()
  find_package(raylib QUIET)
  if(NOT raylib_FOUND)
    include(FetchContent)
    FetchContent_Declare(raylib GIT_REPOSITORY https://github.com/raysan5/raylib.git GIT_TAG 5.5)
    FetchContent_MakeAvailable(raylib)
  endif()
  set(RL_EXTRA "")
endif()

add_executable(arena ${FRONT} ${LOGIC})
target_include_directories(arena PRIVATE src)
target_link_libraries(arena PRIVATE raylib ${RL_EXTRA} $<$<BOOL:${WIN32}>:ws2_32> m)
if(MSVC)
  message(FATAL_ERROR "Utilise MinGW (w64devkit) : libraylib.a mkhdoum b gcc, machi MSVC. Chof REQUIREMENTS/README.md")
endif()

# l-game kay-qra assets/ mn dossier dyal l-exe => kan-copyiw-hom b3d kol build
add_custom_command(TARGET arena POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:arena>/assets)

# ---- tests (bla raylib) ----
add_executable(meta_test tests/test_meta.c ${LOGIC})
add_executable(arena_test tests/test_logic.c ${LOGIC})
add_executable(online_test tests/test_online.c ${NETSRC} src/profile.c src/skins.c src/util.c)
foreach(t meta_test arena_test online_test)
  target_include_directories(${t} PRIVATE src)
  target_link_libraries(${t} PRIVATE $<$<BOOL:${WIN32}>:ws2_32> m)
endforeach()
