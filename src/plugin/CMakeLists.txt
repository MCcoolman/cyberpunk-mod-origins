set(RED4EXT_HEADER_ONLY ON CACHE BOOL "" FORCE)

FetchContent_Declare(red4ext_sdk
  GIT_REPOSITORY https://github.com/psiberx/RED4ext.SDK.git
  GIT_TAG e397a37478c0b788bea743aefe6124ad347e4776) # game version 2.51, same revision as TweakXL
FetchContent_Declare(redlib
  GIT_REPOSITORY https://github.com/psiberx/cp2077-red-lib.git
  GIT_TAG 6c624c9e04bc952bf3ab5d3f35a98a7643bc03a7)
FetchContent_MakeAvailable(red4ext_sdk redlib)

file(GLOB PLUGIN_FILES CONFIGURE_DEPENDS *.cpp *.hpp)
add_library(ModOrigins SHARED ${PLUGIN_FILES})
target_link_libraries(ModOrigins PRIVATE ModOriginsCore RED4ext::SDK RedLib)
target_compile_definitions(ModOrigins PRIVATE
  WINVER=0x0A00
  MODORIGINS_VERSION_MAJOR=${ModOrigins_VERSION_MAJOR}
  MODORIGINS_VERSION_MINOR=${ModOrigins_VERSION_MINOR}
  MODORIGINS_VERSION_PATCH=${ModOrigins_VERSION_PATCH})

if(MSVC)
  # No C++ runtime to install, and a symbol file for crash reports
  set_property(TARGET ModOrigins PROPERTY MSVC_DEBUG_INFORMATION_FORMAT ProgramDatabase)
  target_link_options(ModOrigins PRIVATE /DEBUG:FULL /OPT:REF /OPT:ICF)
endif()
