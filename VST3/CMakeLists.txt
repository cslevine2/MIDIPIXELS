cmake_minimum_required(VERSION 3.20)
project(MIDIPIXELS_VST VERSION 0.1.0.3)

include(FetchContent)
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(vst3sdk
  GIT_REPOSITORY https://github.com/steinbergmedia/vst3sdk.git
  GIT_TAG master
  GIT_SUBMODULES_RECURSE TRUE
)
FetchContent_MakeAvailable(vst3sdk)
smtg_enable_vst3_sdk()

smtg_add_vst3plugin(MIDIPIXELS_VST
  source/midipixels_ids.h
  source/midipixels_shared.h
  source/midipixels_processor.h
  source/midipixels_processor.cpp
  source/midipixels_view.h
  source/midipixels_view.cpp
  source/midipixels_controller.h
  source/midipixels_controller.cpp
  source/midipixels_entry.cpp
)
target_link_libraries(MIDIPIXELS_VST PRIVATE sdk)
smtg_target_configure_version_file(MIDIPIXELS_VST)
