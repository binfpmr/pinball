cmake_minimum_required(VERSION 3.24)
project(pinball CXX)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra)

# Prebuilt raylib (Linux x86-64), downloaded into build/. It loads GL and
# audio at run time, so no -dev packages are needed.
include(FetchContent)
FetchContent_Declare(raylib_bin
  URL https://github.com/raysan5/raylib/releases/download/6.2/raylib-6.2_linux_amd64.tar.gz
  URL_HASH SHA256=586bbc32f3596d439382b1c5dbc6c1c573eb7e1d00fe92be7d4deb116883720d)
FetchContent_MakeAvailable(raylib_bin)
find_package(Threads REQUIRED)

# Game rules and physics: no raylib dependency, so it can be tested headless.
add_library(game STATIC src/game.cpp)
target_include_directories(game PUBLIC src)

add_executable(pinball src/main.cpp src/fullscreen.cpp src/sounds.cpp src/art.cpp)
target_include_directories(pinball SYSTEM PRIVATE ${raylib_bin_SOURCE_DIR}/include)
target_link_libraries(pinball PRIVATE game ${raylib_bin_SOURCE_DIR}/lib/libraylib.a
                      Threads::Threads ${CMAKE_DL_LIBS} m
                      -l:libX11.so.6)  # the runtime library; libx11-dev is not needed

enable_testing()
add_executable(sim_test tests/sim_test.cpp)
target_link_libraries(sim_test PRIVATE game)
# 200 simulated games in four independent parts; run with: ctest -j4
foreach(first 1 51 101 151)
  add_test(NAME sim_from_${first} COMMAND sim_test ${first} 50)
  set_tests_properties(sim_from_${first} PROPERTIES TIMEOUT 120)
endforeach()
