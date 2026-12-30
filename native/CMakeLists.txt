cmake_minimum_required(VERSION 3.25)
project(VillageFactory VERSION 1.0.1 LANGUAGES CXX)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Village Factory requires Windows x64 MSVC")
endif()
enable_testing()

set(COMMONLIB_SOURCE "" CACHE PATH "CommonLibSSE-NG source")
set(COMMONLIB_BUILD "" CACHE PATH "Existing build containing CommonLibSSE and vcpkg_installed")
set(DEPS "${COMMONLIB_BUILD}/vcpkg_installed/x64-windows-static-md")
set(CL "${COMMONLIB_BUILD}/CommonLibSSE")

add_library(VillageFactory SHARED
  src/Plugin.cpp
  src/Storage.cpp
  src/World.cpp
  src/Simulation.cpp
  src/Board.cpp
  src/Planner.cpp
  src/BuildPresentation.cpp
  src/WorkshopOverlay.cpp
  src/ResidentRoutes.cpp
  src/GuestHousing.cpp
)
target_compile_options(VillageFactory PRIVATE /std:c++latest /Zc:preprocessor /utf-8 /EHsc /W4 /permissive-)
target_link_options(VillageFactory PRIVATE /LTCG /INCREMENTAL:NO)
target_compile_definitions(VillageFactory PRIVATE
  NDEBUG WINVER=0x0601 _WIN32_WINNT=0x0601 SKSE_SUPPORT_PATCH_SAFETY=1
  ENABLE_SKYRIM_SE=1 ENABLE_SKYRIM_AE=1 HAS_SKYRIM_MULTI_TARGETING=1
  SPDLOG_COMPILED_LIB SPDLOG_FMT_EXTERNAL SPDLOG_WCHAR_TO_UTF8_SUPPORT USING_XINPUT NOMINMAX)
target_include_directories(VillageFactory SYSTEM PRIVATE "${COMMONLIB_SOURCE}/include"
  "${CL}/_commonlib_shared_include" "${DEPS}/include" "${DEPS}/include/directxtk")
target_link_libraries(VillageFactory PRIVATE "${CL}/Release/CommonLibSSE.lib"
  "${CL}/Release/commonlib-shared.lib" "${DEPS}/lib/spdlog.lib" "${DEPS}/lib/fmt.lib"
  "${DEPS}/lib/DirectXTK.lib" advapi32 bcrypt d3d11 d3dcompiler dbghelp dxgi ole32 shell32 user32 version ws2_32)
set_target_properties(VillageFactory PROPERTIES MSVC_RUNTIME_LIBRARY MultiThreadedDLL)
target_precompile_headers(VillageFactory PRIVATE <RE/Skyrim.h> <SKSE/SKSE.h>)
install(TARGETS VillageFactory RUNTIME DESTINATION SKSE/Plugins)

add_executable(VillageFactoryTests tests/SimulationTests.cpp src/Simulation.cpp)
target_include_directories(VillageFactoryTests PRIVATE src)
target_compile_options(VillageFactoryTests PRIVATE /std:c++latest /utf-8 /EHsc /W4 /permissive-)
set_target_properties(VillageFactoryTests PROPERTIES MSVC_RUNTIME_LIBRARY MultiThreadedDLL)
add_test(NAME SimulationTests COMMAND VillageFactoryTests)
