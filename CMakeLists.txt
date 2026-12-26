cmake_minimum_required(VERSION 3.24)

project(ModOrigins VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MODORIGINS_TESTS "Build the tests" ON)

include(FetchContent)

if(MSVC)
  # Link the C++ runtime statically, so that players don't depend on the version installed on their PC.
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  set(YAML_MSVC_SHARED_RT OFF CACHE BOOL "" FORCE)
  add_compile_options(/utf-8 /MP /bigobj)
  add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
endif()

# ---------------------------------------------------------------------------
# Dependencies, pinned to exact versions
# ---------------------------------------------------------------------------
set(YAML_CPP_BUILD_CONTRIB OFF CACHE BOOL "" FORCE)
set(YAML_CPP_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(YAML_CPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(YAML_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(YAML_CPP_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(yaml-cpp
  GIT_REPOSITORY https://github.com/jbeder/yaml-cpp.git
  GIT_TAG yaml-cpp-0.9.0
  GIT_SHALLOW TRUE)
FetchContent_Declare(json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.12.0
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(yaml-cpp json)

# ---------------------------------------------------------------------------
# Core: no game dependencies, builds and runs everywhere
# ---------------------------------------------------------------------------
file(GLOB CORE_FILES CONFIGURE_DEPENDS src/core/*.cpp src/core/*.hpp)
add_library(ModOriginsCore STATIC ${CORE_FILES})
target_include_directories(ModOriginsCore PUBLIC src/core)
target_link_libraries(ModOriginsCore PRIVATE yaml-cpp::yaml-cpp nlohmann_json::nlohmann_json)

if(MODORIGINS_TESTS)
  enable_testing()
  add_executable(mod-origins-tests tests/tests.cpp)
  target_link_libraries(mod-origins-tests PRIVATE ModOriginsCore)
  add_test(NAME core COMMAND mod-origins-tests)

  add_executable(mod-origins-scan tests/scan.cpp)
  target_link_libraries(mod-origins-scan PRIVATE ModOriginsCore)
endif()

# ---------------------------------------------------------------------------
# Plugin: Windows only
# ---------------------------------------------------------------------------
if(WIN32)
  add_subdirectory(src/plugin)

  if(MODORIGINS_TESTS)
    # Runs the index in the virtual file system of Mod Organizer 2. Needs usvfs_x64.dll, see build.yml.
    add_executable(mod-origins-mo2 tests/mo2.cpp)
    target_link_libraries(mod-origins-mo2 PRIVATE ModOriginsCore)
    if(MINGW)
      target_link_options(mod-origins-mo2 PRIVATE -municode)
    endif()

    add_library(mock-red4ext SHARED tests/mock_red4ext.cpp)
    set_target_properties(mock-red4ext PROPERTIES PREFIX "" OUTPUT_NAME RED4ext RUNTIME_OUTPUT_DIRECTORY $<1:${CMAKE_BINARY_DIR}/mock>)
    target_compile_definitions(mock-red4ext PRIVATE _CRT_SECURE_NO_WARNINGS)
  endif()

  # cmake --install <build> --prefix <folder> creates the layout for Vortex, MO2 and the game folder
  set(PLUGIN_DIR red4ext/plugins/ModOrigins)
  install(TARGETS ModOrigins RUNTIME DESTINATION ${PLUGIN_DIR} COMPONENT mod)
  install(FILES data/names.json LICENSE THIRD_PARTY_LICENSES DESTINATION ${PLUGIN_DIR} COMPONENT mod)
  install(DIRECTORY scripts/ DESTINATION ${PLUGIN_DIR}/Scripts COMPONENT mod FILES_MATCHING PATTERN "*.reds")
endif()
