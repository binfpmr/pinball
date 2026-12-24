cmake_minimum_required(VERSION 3.24)
project(pinball CXX)

get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT multi_config AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/W3 /utf-8)
  # The prebuilt raylib uses the release runtime DLL (/MD), and a program must
  # not mix runtimes, so use it in Debug builds too.
  set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreadedDLL)
else()
  add_compile_options(-Wall -Wextra)
endif()

# Prebuilt raylib, downloaded into the build directory. Nothing to install.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Please build for 64-bit x64 (Visual Studio: choose x64, not x86).")
endif()
set(raylib_url https://github.com/raysan5/raylib/releases/download/6.2)
if(MSVC)
  set(raylib_file raylib-6.2_win64_msvc16.zip)
  set(raylib_hash 8467b5dd6db4d7ab942f3148a3d30d93be6ed9b2fab88069d177e59604268ebd)
  set(raylib_lib raylib.lib)
elseif(MINGW)
  set(raylib_file raylib-6.2_win64_mingw-w64.zip)
  set(raylib_hash 48ba378d100fe7e13fc2c35d708764b855b815596f3b0a31746e37259283961f)
  set(raylib_lib libraylib.a)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(raylib_file raylib-6.2_linux_amd64.tar.gz)
  set(raylib_hash 586bbc32f3596d439382b1c5dbc6c1c573eb7e1d00fe92be7d4deb116883720d)
  set(raylib_lib libraylib.a)
else()
  message(FATAL_ERROR "No prebuilt raylib is set up for this system.")
endif()
include(FetchContent)
FetchContent_Declare(raylib_bin URL ${raylib_url}/${raylib_file} URL_HASH SHA256=${raylib_hash})
FetchContent_MakeAvailable(raylib_bin)

# Game rules and physics: no raylib dependency, so it can be tested headless.
add_library(game STATIC src/game.cpp src/game.hpp)
target_include_directories(game PUBLIC src)

add_executable(pinball src/main.cpp src/controls.cpp src/controls.hpp src/fullscreen.cpp src/fullscreen.hpp
               src/sounds.cpp src/sounds.hpp src/art.cpp src/art.hpp)
target_include_directories(pinball SYSTEM PRIVATE ${raylib_bin_SOURCE_DIR}/include)
target_link_libraries(pinball PRIVATE game ${raylib_bin_SOURCE_DIR}/lib/${raylib_lib})
if(WIN32)
  target_link_libraries(pinball PRIVATE opengl32 gdi32 winmm shell32 user32)
  set_target_properties(pinball PROPERTIES WIN32_EXECUTABLE ON)  # no console window
  if(MSVC)
    target_link_options(pinball PRIVATE /ENTRY:mainCRTStartup)   # but still a plain main()
  elseif(MINGW)
    target_link_options(pinball PRIVATE -static)                 # no compiler DLLs needed
  endif()
else()
  find_package(Threads REQUIRED)
  # X11 is the runtime library, so libx11-dev is not needed. GL and audio are
  # loaded at run time.
  target_link_libraries(pinball PRIVATE Threads::Threads ${CMAKE_DL_LIBS} m -l:libX11.so.6)
endif()
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT pinball)

enable_testing()
add_executable(sim_test tests/sim_test.cpp)
target_link_libraries(sim_test PRIVATE game)
if(MINGW)
  target_link_options(sim_test PRIVATE -static)
endif()
# 200 simulated games in four independent parts; run with: ctest -j4
foreach(first 1 51 101 151)
  add_test(NAME sim_from_${first} COMMAND sim_test ${first} 50)
  set_tests_properties(sim_from_${first} PROPERTIES TIMEOUT 120)
endforeach()
