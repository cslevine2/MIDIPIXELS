cmake_minimum_required(VERSION 3.20)
project(MIDIPIXELS_VST VERSION 0.0.5b)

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
  source/test_ids.h
  source/test_processor.h
  source/test_processor.cpp
  source/test_controller.h
  source/test_controller.cpp
  source/test_view.h
  source/test_view.cpp
  source/test_entry.cpp
  source/test_midi_state.h
)
target_link_libraries(MIDIPIXELS_VST PRIVATE sdk)
smtg_target_configure_version_file(MIDIPIXELS_VST)
