# FIFA Street (original Xbox), statically recompiled

cmake_minimum_required(VERSION 3.25)
project(ReStreet1PC VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Bundled, adapted SDK snapshot.
set(SDK "${CMAKE_CURRENT_SOURCE_DIR}/sdk")
include(${SDK}/cmake/XbeRecomp.cmake)

file(GLOB XBE_HOST_SOURCES CONFIGURE_DEPENDS src/*/*.cpp)
list(FILTER XBE_HOST_SOURCES EXCLUDE REGEX "/src/game/")

# partitions as xbe_symbols wrote them into config/game.toml
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS config/game.toml)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/config/game.toml)
    file(STRINGS config/game.toml GAME_PARTITIONS REGEX "^partitions *=")
    string(REGEX MATCH "[0-9]+" GAME_PARTITIONS "${GAME_PARTITIONS}")
endif()
# no config yet: build.bat writes it with xbe_symbols, the change reconfigures
if(NOT GAME_PARTITIONS)
    set(GAME_PARTITIONS 8)
endif()

# target name = GAME_EXE in build.bat, xbe = GAME_XBE
add_xbe_image(FIFAStreet default.xbe game.toml ${GAME_PARTITIONS} game)

# Enable the SDK's existing detailed logs for stability investigations.
option(FS1_DIAGNOSTICS "Enable detailed runtime logging" OFF)
if(FS1_DIAGNOSTICS)
    target_compile_options(FIFAStreet PRIVATE -UNDEBUG)
endif()

# Keep the development DLL newer than the host after host-only edits.
set_property(TARGET FIFAStreet_code APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/FIFAStreet.exe")

# Performance renderer and vendor upscalers from the reference port's MIT-licensed SDK.
target_include_directories(FIFAStreet PRIVATE third_party/dlss/include third_party/ffx/api/include third_party/ffx/upscalers/include third_party/xess/include)
target_link_libraries(FIFAStreet PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party/dlss/lib/nvsdk_ngx_d.lib shell32)
add_custom_command(TARGET FIFAStreet POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/dlss/bin/nvngx_dlss.dll
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/ffx/bin/amd_fidelityfx_loader_dx12.dll
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/ffx/bin/amd_fidelityfx_upscaler_dx12.dll
        ${CMAKE_CURRENT_SOURCE_DIR}/third_party/xess/bin/libxess.dll
        $<TARGET_FILE_DIR:FIFAStreet>)
add_executable(FIFAStreetConfig WIN32 launcher/main.cpp)
target_link_libraries(FIFAStreetConfig PRIVATE tomlplusplus::tomlplusplus comctl32 shell32 dxgi user32 gdi32)
target_compile_definitions(FIFAStreetConfig PRIVATE _CRT_SECURE_NO_WARNINGS)
target_link_options(FIFAStreetConfig PRIVATE -fuse-ld=lld)