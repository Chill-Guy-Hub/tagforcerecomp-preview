cmake_minimum_required(VERSION 3.21)
project(TagForceRecomp LANGUAGES NONE)

# Runtime and native tests share C++17, including on compilers whose default
# is C++20 (where filesystem::path::u8string returns std::u8string).
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(TF_BUILD_LINUX_RUNTIME "Build native Linux x86-64 software runtime" OFF)
option(TF_BUILD_WINDOWS_RUNTIME "Build the existing Windows runtime executable" OFF)
include(CTest)
find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)

if(BUILD_TESTING)
    add_test(NAME build_driver
        COMMAND "${Python3_EXECUTABLE}" -m unittest discover
            -s "${PROJECT_SOURCE_DIR}/tools/build" -p test_build_driver.py)
    add_test(NAME shader_generator
        COMMAND "${Python3_EXECUTABLE}" -m unittest discover
            -s "${PROJECT_SOURCE_DIR}/tools/build" -p test_spv2h.py)
endif()

option(TF_BUILD_PLATFORM_TESTS "Compile native tests for portable runtime services" OFF)
if(TF_BUILD_PLATFORM_TESTS)
    enable_language(CXX)
    add_library(tf_platform_fixture SHARED tools/build/platform_fixture.cpp)
    add_executable(tf_platform_test
        tools/build/test_platform.cpp runtime/core/platform_library.cpp runtime/core/util.cpp)
    target_compile_features(tf_platform_test PRIVATE cxx_std_17)
    target_include_directories(tf_platform_test PRIVATE runtime/core)
    if(CMAKE_DL_LIBS)
        target_link_libraries(tf_platform_test PRIVATE ${CMAKE_DL_LIBS})
    endif()
    if((CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME STREQUAL "Windows")
        AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
        add_executable(tf_coro_test
            tools/build/test_coro.cpp runtime/core/coro.cpp runtime/core/coro_posix.cpp)
        target_compile_features(tf_coro_test PRIVATE cxx_std_17)
        target_include_directories(tf_coro_test PRIVATE runtime/core)
        if(BUILD_TESTING)
            add_test(NAME host_coroutines COMMAND tf_coro_test)
        endif()
    endif()
    # Compile the actual host translation unit natively, independent of the
    # still Windows-only application link.
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
            find_package(Threads REQUIRED)
            add_executable(tf_linux_disc_test tools/build/test_disc_linux.cpp
                runtime/core/iso.cpp runtime/core/isofolder.cpp runtime/core/install.cpp
                runtime/core/util.cpp runtime/gpu/pacing.cpp)
            target_include_directories(tf_linux_disc_test PRIVATE runtime/core runtime/hle runtime/gpu runtime/mods)
            target_compile_definitions(tf_linux_disc_test PRIVATE PSP_TRACE)
            target_link_libraries(tf_linux_disc_test PRIVATE Threads::Threads)
            if(BUILD_TESTING)
                add_test(NAME linux_disc_roundtrip COMMAND tf_linux_disc_test)
            endif()
            add_library(tf_linux_compile OBJECT
                runtime/core/savestate.cpp runtime/hle/hle_io.cpp
                runtime/hle/hle_utility.cpp runtime/hle/hle_ge.cpp
                runtime/core/kernel.cpp runtime/hle/hle_audio.cpp runtime/hle/hle_mpeg.cpp
                runtime/gpu/gpu.cpp runtime/gpu/hdfont.cpp runtime/gpu/interp.cpp)
            target_compile_definitions(tf_linux_compile PRIVATE PSP_TRACE)
            target_include_directories(tf_linux_compile PRIVATE
                runtime runtime/core runtime/hle runtime/mods runtime/gpu runtime/audio runtime/ui)
            add_executable(tf_linux_host_test tools/build/test_linux_host.cpp
                runtime/core/gameid.cpp runtime/core/util.cpp runtime/gpu/raster_pool.cpp)
            target_include_directories(tf_linux_host_test PRIVATE runtime/core runtime/gpu)
            target_link_libraries(tf_linux_host_test PRIVATE Threads::Threads)
            if(BUILD_TESTING)
                foreach(count IN ITEMS 1 4)
                    add_test(NAME linux_host_${count} COMMAND tf_linux_host_test)
                    set_tests_properties(linux_host_${count} PROPERTIES
                        ENVIRONMENT "TF_RASTER_THREADS=${count}" TIMEOUT 30)
                endforeach()
            endif()
        endif()
        add_library(tf_host_compile OBJECT runtime/core/host.cpp)
        target_compile_features(tf_host_compile PRIVATE cxx_std_17)
        target_compile_definitions(tf_host_compile PRIVATE PSP_TRACE)
        target_include_directories(tf_host_compile PRIVATE runtime/core runtime/hle runtime/mods)
        add_library(tf_jit_compile OBJECT runtime/core/jit.cpp)
        target_compile_features(tf_jit_compile PRIVATE cxx_std_17)
        target_compile_definitions(tf_jit_compile PRIVATE PSP_TRACE)
        target_include_directories(tf_jit_compile PRIVATE runtime/core runtime/hle)
    endif()
    add_executable(tf_jit_platform_test
        tools/build/test_platform_jit.cpp runtime/core/platform_jit.cpp runtime/core/util.cpp)
    target_compile_features(tf_jit_platform_test PRIVATE cxx_std_17)
    target_include_directories(tf_jit_platform_test PRIVATE runtime/core)
    if(BUILD_TESTING)
        add_test(NAME jit_host_services COMMAND tf_jit_platform_test)
    endif()
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" OR CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        find_package(Threads REQUIRED)
        add_executable(tf_audio_test
            tools/build/test_platform_audio.cpp
            runtime/audio/platform_audio.cpp runtime/audio/audio_out.cpp
            runtime/core/platform_library.cpp runtime/core/util.cpp)
        target_include_directories(tf_audio_test PRIVATE runtime/core runtime/audio)
        target_link_libraries(tf_audio_test PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
        if(BUILD_TESTING)
            add_test(NAME native_audio_output COMMAND tf_audio_test)
            set_tests_properties(native_audio_output PROPERTIES TIMEOUT 20)
        endif()
    endif()
    add_executable(tf_memory_test
        tools/build/test_platform_memory.cpp runtime/core/platform_memory.cpp)
    target_compile_features(tf_memory_test PRIVATE cxx_std_17)
    target_include_directories(tf_memory_test PRIVATE runtime/core)
    if(BUILD_TESTING)
        add_test(NAME host_virtual_memory COMMAND tf_memory_test)
    endif()
    if(BUILD_TESTING)
        add_test(NAME platform_services
            COMMAND tf_platform_test "$<TARGET_FILE:tf_platform_fixture>")
        set_tests_properties(platform_services PROPERTIES ENVIRONMENT "TF_INI=portable-test.ini")
    endif()
endif()

if(TF_BUILD_LINUX_RUNTIME)
    if(TF_BUILD_WINDOWS_RUNTIME OR NOT CMAKE_SYSTEM_NAME STREQUAL "Linux"
        OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
        message(FATAL_ERROR "linux-elf requires Linux x86-64")
    endif()
    enable_language(CXX)
    find_package(Threads REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(HOST_LIBS REQUIRED IMPORTED_TARGET
        sdl2>=2.0.14 freetype2 gdk-pixbuf-2.0 gobject-2.0 libavcodec>=59 libavutil>=57)
    file(GLOB sources CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/runtime/*/*.cpp")
    # Direct3D is Windows-only. SDL supplies Linux dialogs and window controls.
    list(FILTER sources EXCLUDE REGEX "/gpu_d3d11[.]cpp$")
    option(TF_CHECK_D3D11_CROSS "Also compile the Windows D3D11 object with MinGW" OFF)
    if(TF_CHECK_D3D11_CROSS)
        find_program(TF_MINGW_CXX NAMES x86_64-w64-mingw32-g++-posix x86_64-w64-mingw32-g++ REQUIRED)
        set(d3d_object "${CMAKE_CURRENT_BINARY_DIR}/d3d11.obj")
        add_custom_command(OUTPUT "${d3d_object}"
            COMMAND "${TF_MINGW_CXX}" -std=c++17 -Iruntime/core -Iruntime/gpu
                -c runtime/gpu/gpu_d3d11.cpp -o "${d3d_object}"
            DEPENDS runtime/gpu/gpu_d3d11.cpp runtime/gpu/gpu.h runtime/gpu/gfx.h runtime/core/util.h
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" VERBATIM)
        add_custom_target(check_d3d11 ALL DEPENDS "${d3d_object}")
    endif()
    option(TF_LINUX_VULKAN "Compile Vulkan presentation on Linux" ON)
    if(TF_LINUX_VULKAN)
        find_program(TF_GLSLC NAMES glslc REQUIRED)
        find_path(TF_VULKAN_INCLUDE_DIR NAMES vulkan/vulkan.h REQUIRED)
        set(TF_SHADER_HEADER "${PROJECT_SOURCE_DIR}/gen/gpu_spv.h")
        add_custom_target(tf_shaders
            COMMAND "${CMAKE_COMMAND}" -E env "GLSLC=${TF_GLSLC}"
                "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/build/spv2h.py"
            BYPRODUCTS "${TF_SHADER_HEADER}"
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
            VERBATIM)
    else()
        list(FILTER sources EXCLUDE REGEX "/gpu_vulkan[.]cpp$")
    endif()
    # Swaps (decomp/<module>/*.cpp) are compiled in by default so the Linux build
    # can run TF_DECOMP_VERIFY and swap-on/off replays. -D TF_LINUX_DECOMP=OFF
    # builds the unswapped runtime.
    option(TF_LINUX_DECOMP "Compile the decomp swap modules into the Linux runtime" ON)
    set(linux_decomp_sources "")
    if(TF_LINUX_DECOMP)
        file(GLOB linux_decomp_sources CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/decomp/*/*.cpp")
    endif()
    add_library(tf_linux_objects OBJECT ${sources} decomp/decomp.cpp ${linux_decomp_sources})
    target_compile_definitions(tf_linux_objects PUBLIC PSP_TRACE)
    if(TF_LINUX_VULKAN)
        add_dependencies(tf_linux_objects tf_shaders)
        target_include_directories(tf_linux_objects PRIVATE "${TF_VULKAN_INCLUDE_DIR}")
    else()
        target_compile_definitions(tf_linux_objects PRIVATE TF_LINUX_SOFTWARE)
    endif()
    target_include_directories(tf_linux_objects PUBLIC
        runtime runtime/core runtime/hle runtime/gpu runtime/ui runtime/audio runtime/mods)
    target_link_libraries(tf_linux_objects PUBLIC Threads::Threads PkgConfig::HOST_LIBS ${CMAKE_DL_LIBS})
    target_compile_options(tf_linux_objects PRIVATE -ffunction-sections -fdata-sections)
    add_executable(TagForceRecomp $<TARGET_OBJECTS:tf_linux_objects>)
    target_link_libraries(TagForceRecomp PRIVATE Threads::Threads PkgConfig::HOST_LIBS ${CMAKE_DL_LIBS})
    set_target_properties(TagForceRecomp PROPERTIES LINKER_LANGUAGE CXX)
    # Stage only versioned host tools and headers. Never copy generated modules.
    file(GLOB translator_inputs CONFIGURE_DEPENDS
        "${PROJECT_SOURCE_DIR}/tools/translator/*.py"
        "${PROJECT_SOURCE_DIR}/tools/translator/*.tsv")
    list(SORT translator_inputs)
    set(translator_hashes "")
    foreach(src IN LISTS translator_inputs)
        get_filename_component(name "${src}" NAME)
        configure_file("${src}" "${CMAKE_CURRENT_BINARY_DIR}/tools/translator/${name}" COPYONLY)
        file(SHA256 "${src}" digest)
        string(APPEND translator_hashes "${name}=${digest}\n")
    endforeach()
    # Resolve HLE imports before packaging, while the implementation files
    # are available. Table changes must invalidate previously translated C.
    file(GLOB_RECURSE nid_sources CONFIGURE_DEPENDS
        "${PROJECT_SOURCE_DIR}/runtime/*.cpp"
        "${PROJECT_SOURCE_DIR}/decomp/*.cpp"
        "${PROJECT_SOURCE_DIR}/decomp/*.h")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${nid_sources})
    set(nid_table "${CMAKE_CURRENT_BINARY_DIR}/tools/translator/nids_hle.tsv")
    execute_process(COMMAND "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/translator/gerar_nids.py" "${nid_table}"
        COMMAND_ERROR_IS_FATAL ANY)
    file(STRINGS "${nid_table}" sdk_entry REGEX "^7591C7DB.sceKernelSetCompiledSdkVersion$")
    if(NOT sdk_entry)
        message(FATAL_ERROR "Missing SDK version import in Linux HLE table")
    endif()
    file(SHA256 "${nid_table}" nid_digest)
    string(APPEND translator_hashes "nids_hle.tsv=${nid_digest}\n")
    string(SHA256 translator_version "${translator_hashes}")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/tools/translator_version.txt" "${translator_version}\n")
    configure_file(runtime/core/psp_rt.h "${CMAKE_CURRENT_BINARY_DIR}/include/psp_rt.h" COPYONLY)
    if(BUILD_TESTING)
        add_executable(tf_video_test tools/build/test_linux_video.cpp
            runtime/ui/display.cpp runtime/ui/input_generic.cpp runtime/ui/text_input.cpp
            runtime/ui/modbox.cpp runtime/ui/menu.cpp runtime/ui/dark_ui.cpp runtime/gpu/imgio.cpp
            runtime/gpu/gfx.cpp runtime/gpu/raster_pool.cpp runtime/hle/hle_font.cpp
            runtime/core/host.cpp runtime/core/platform_memory.cpp runtime/gpu/hdfont.cpp runtime/core/util.cpp)
        target_compile_definitions(tf_video_test PRIVATE PSP_TRACE TF_LINUX_SOFTWARE)
        target_include_directories(tf_video_test PRIVATE runtime runtime/core runtime/hle runtime/gpu runtime/ui runtime/audio runtime/mods)
        target_compile_options(tf_video_test PRIVATE -ffunction-sections -fdata-sections)
        target_link_options(tf_video_test PRIVATE -Wl,--gc-sections)
        target_link_libraries(tf_video_test PRIVATE Threads::Threads PkgConfig::HOST_LIBS ${CMAKE_DL_LIBS})
        add_test(NAME linux_video COMMAND tf_video_test)
        add_test(NAME linux_sdl_probe COMMAND TagForceRecomp --test-video)
        set_tests_properties(linux_sdl_probe PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
        add_test(NAME linux_cli COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/build/test_linux_cli.py" "$<TARGET_FILE:TagForceRecomp>")
    endif()
    return()
endif()

if(NOT TF_BUILD_WINDOWS_RUNTIME)
    message(STATUS "Portable tooling configuration (no runtime executable)")
    return()
endif()

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Windows")
    message(FATAL_ERROR
        "The runtime currently targets Windows. Use windows-ucrt, a Windows "
        "cross toolchain, or host-checks for portable tooling tests.")
endif()

enable_language(CXX RC)
if(NOT MINGW OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    message(FATAL_ERROR "The existing Windows runtime requires MinGW GCC.")
endif()

find_program(TF_GLSLC NAMES glslc glslc.exe REQUIRED)
find_path(TF_FFMPEG_INCLUDE_DIR NAMES libavcodec/avcodec.h REQUIRED)
find_path(TF_VULKAN_INCLUDE_DIR NAMES vulkan/vulkan.h REQUIRED)

# Keep the existing source-relative shader header location for compatibility.
# The generator already checks freshness and writes the result atomically.
set(TF_SHADER_HEADER "${PROJECT_SOURCE_DIR}/gen/gpu_spv.h")
add_custom_target(tf_shaders
    COMMAND "${CMAKE_COMMAND}" -E env "GLSLC=${TF_GLSLC}"
        "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/build/spv2h.py"
    BYPRODUCTS "${TF_SHADER_HEADER}"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    VERBATIM)

# Use the same translation units as tools/build.sh.
file(GLOB TF_RUNTIME_SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/runtime/*/*.cpp")
file(GLOB TF_DECOMP_SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/decomp/*/*.cpp")
list(APPEND TF_RUNTIME_SOURCES "${PROJECT_SOURCE_DIR}/decomp/decomp.cpp")

# Resource compiler needs absolute paths when invoked from an out-of-tree build.
set(TF_MANIFEST "${PROJECT_SOURCE_DIR}/runtime/app.manifest")
set(TF_CONTROLLER_IMAGE "${PROJECT_SOURCE_DIR}/assets/ui/xbox-controller.png")
set(TF_RESOURCE_DEPS "${TF_MANIFEST}" "${TF_CONTROLLER_IMAGE}")
set(TF_ICON_ENTRY "")
if(EXISTS "${PROJECT_SOURCE_DIR}/runtime/app.ico")
    set(TF_ICON_ENTRY "1 ICON \"${PROJECT_SOURCE_DIR}/runtime/app.ico\"")
    list(APPEND TF_RESOURCE_DEPS "${PROJECT_SOURCE_DIR}/runtime/app.ico")
endif()
set(TF_RESOURCE_FILE "${CMAKE_CURRENT_BINARY_DIR}/app.rc")
file(CONFIGURE OUTPUT "${TF_RESOURCE_FILE}" CONTENT [=[
1 24 "@TF_MANIFEST@"
@TF_ICON_ENTRY@
201 RCDATA "@TF_CONTROLLER_IMAGE@"
]=] @ONLY)
set_source_files_properties("${TF_RESOURCE_FILE}" PROPERTIES
    OBJECT_DEPENDS "${TF_RESOURCE_DEPS}")

# Match the version selected by the legacy build, with an explicit override.
set(TF_APP_VERSION "" CACHE STRING "Application version (empty uses CHANGELOG)")
if(TF_APP_VERSION STREQUAL "")
    file(STRINGS "${PROJECT_SOURCE_DIR}/CHANGELOG.md" TF_VERSION_LINE
        REGEX "^## \\[([0-9]+\\.)+[0-9]+\\]" LIMIT_COUNT 1)
    if(TF_VERSION_LINE)
        string(REGEX REPLACE "^## \\[([^]]+)\\].*" "\\1"
            TF_APP_VERSION "${TF_VERSION_LINE}")
    else()
        set(TF_APP_VERSION "0.0.0")
    endif()
endif()

add_executable(TagForceRecomp WIN32
    ${TF_RUNTIME_SOURCES} ${TF_DECOMP_SOURCES} "${TF_RESOURCE_FILE}")
add_dependencies(TagForceRecomp tf_shaders)
set_target_properties(TagForceRecomp PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO)
target_compile_definitions(TagForceRecomp PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:PSP_TRACE>
    $<$<COMPILE_LANGUAGE:CXX>:TF_GAME_ID="ULES-00600">
    $<$<COMPILE_LANGUAGE:CXX>:TF_APP_VERSION="${TF_APP_VERSION}">)
target_compile_options(TagForceRecomp PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:-Wall>
    $<$<COMPILE_LANGUAGE:CXX>:-Wno-misleading-indentation>)
target_include_directories(TagForceRecomp PRIVATE
    runtime runtime/core runtime/hle runtime/gpu runtime/ui runtime/audio runtime/mods
    "${TF_FFMPEG_INCLUDE_DIR}" "${TF_VULKAN_INCLUDE_DIR}")
target_link_options(TagForceRecomp PRIVATE -static)
target_link_libraries(TagForceRecomp PRIVATE
    winhttp dwmapi gdi32 user32 comdlg32 shell32 winmm dinput8 dxguid
    synchronization d3d11 dxgi d3dcompiler ole32 oleaut32 uuid windowscodecs gdiplus)
