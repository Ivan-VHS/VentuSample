cmake_minimum_required(VERSION 3.21)
project(VentuSample VERSION 0.2.0 LANGUAGES C CXX)

option(VENTU_BUILD_DESKTOP "Build the native Qt desktop workstation when Qt 6 is available" ON)
option(VENTU_BUILD_TESTS "Build deterministic generator tests" ON)
option(VENTU_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer on GCC/Clang" OFF)
set(REAPER_SOURCE_DIR "" CACHE PATH "Optional local Reaper source tree for native expression integration")
option(VENTU_BUILD_CSHARP_MUSIC_ENGINE "Build and bundle the local C# music generation engine when .NET 10 SDK is available" ON)

# The C# engine is an offline companion executable. Core C++/C11 remains buildable
# on machines without .NET; when available, publish a self-contained app beside
# the native build so the Qt workstation can launch it without a separate runtime.
if(VENTU_BUILD_CSHARP_MUSIC_ENGINE)
    find_program(VENTU_DOTNET_EXECUTABLE NAMES dotnet)
    if(VENTU_DOTNET_EXECUTABLE)
        if(WIN32)
            if(CMAKE_SYSTEM_PROCESSOR MATCHES "ARM64|aarch64")
                set(_VENTU_DOTNET_RID "win-arm64")
            else()
                set(_VENTU_DOTNET_RID "win-x64")
            endif()
        elseif(APPLE)
            if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
                set(_VENTU_DOTNET_RID "osx-arm64")
            else()
                set(_VENTU_DOTNET_RID "osx-x64")
            endif()
        else()
            if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
                set(_VENTU_DOTNET_RID "linux-arm64")
            else()
                set(_VENTU_DOTNET_RID "linux-x64")
            endif()
        endif()
        if(CMAKE_BUILD_TYPE)
            set(_VENTU_DOTNET_CONFIGURATION "${CMAKE_BUILD_TYPE}")
        else()
            set(_VENTU_DOTNET_CONFIGURATION "Release")
        endif()
        set(VENTU_MUSIC_ENGINE_OUTPUT_DIR "${CMAKE_BINARY_DIR}/music-engine")
        add_custom_target(ventusample_csharp_music_engine ALL
            COMMAND "${VENTU_DOTNET_EXECUTABLE}" publish
                "${CMAKE_CURRENT_SOURCE_DIR}/engines/Ventu.MusicEngine/Ventu.MusicEngine.csproj"
                --configuration "${_VENTU_DOTNET_CONFIGURATION}"
                --runtime "${_VENTU_DOTNET_RID}"
                --self-contained true
                --output "${VENTU_MUSIC_ENGINE_OUTPUT_DIR}"
                --ignore-failed-sources
                -p:PublishSingleFile=true
                -p:IncludeNativeLibrariesForSelfExtract=true
                -p:NuGetAudit=false
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            COMMENT "Publishing Ventu C# offline music engine (${_VENTU_DOTNET_RID})"
            VERBATIM
        )
        message(STATUS "Ventu C# music engine enabled: ${_VENTU_DOTNET_RID}")
    else()
        message(STATUS "Ventu C# music engine skipped: .NET 10 SDK not found")
    endif()
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(REAPER_SOURCE_DIR)
    if(NOT EXISTS "${REAPER_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "REAPER_SOURCE_DIR must point to a Reaper source checkout")
    endif()
    set(_VENTU_REAPER_BUILD_TESTS_WAS_DEFINED FALSE)
    if(DEFINED REAPER_BUILD_TESTS)
        set(_VENTU_REAPER_BUILD_TESTS_WAS_DEFINED TRUE)
        set(_VENTU_REAPER_BUILD_TESTS_PREVIOUS "${REAPER_BUILD_TESTS}")
    endif()
    set(REAPER_BUILD_TESTS OFF)
    add_subdirectory("${REAPER_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/_reaper" EXCLUDE_FROM_ALL)
    if(_VENTU_REAPER_BUILD_TESTS_WAS_DEFINED)
        set(REAPER_BUILD_TESTS "${_VENTU_REAPER_BUILD_TESTS_PREVIOUS}")
    else()
        unset(REAPER_BUILD_TESTS)
    endif()
endif()

add_library(ventusample_pytyliki_dsp STATIC
    src/compat/pytyliki-dsp/dsp.c
    src/compat/pytyliki-dsp/dsp.h
    src/compat/pytyliki-dsp/spectrum.c
    src/compat/pytyliki-dsp/spectrum.h
    src/compat/pytyliki-dsp/dsp_engine.c
    src/compat/pytyliki-dsp/dsp_engine.h
    src/compat/pytyliki-dsp/audio_errors.c
    src/compat/pytyliki-dsp/audio_errors.h
    src/compat/pytyliki-dsp/resample.c
    src/compat/pytyliki-dsp/resample.h
    src/compat/pytyliki-dsp/midi_file.c
    src/compat/pytyliki-dsp/midi_file.h
)
target_include_directories(ventusample_pytyliki_dsp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/compat/pytyliki-dsp)
set_target_properties(ventusample_pytyliki_dsp PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(UNIX)
    target_link_libraries(ventusample_pytyliki_dsp PUBLIC m)
endif()
if(MSVC)
    target_compile_options(ventusample_pytyliki_dsp PRIVATE /W4)
else()
    target_compile_options(ventusample_pytyliki_dsp PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_subdirectory(modules/budget-planner)

# Independent musical coordinate model; no DSP, UI or device dependency.
add_library(ventusample_musical_time STATIC
    src/musical_time.cpp
    src/musical_time.hpp
)
target_include_directories(ventusample_musical_time PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_musical_time PUBLIC cxx_std_20)

# Independent domain and runtime modules; none calls generator implementation symbols.
add_library(ventusample_occasion_planner STATIC
    src/occasion_planner.cpp
    src/occasion_planner.hpp
)
target_include_directories(ventusample_occasion_planner PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_occasion_planner PUBLIC cxx_std_20)

add_library(ventusample_atomic_quantum STATIC
    src/atomic_quantum.cpp
    src/atomic_quantum.hpp
)
target_include_directories(ventusample_atomic_quantum PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_atomic_quantum PUBLIC cxx_std_20)

add_library(ventusample_careguard STATIC
    src/careguard.cpp
    src/careguard.hpp
)
target_include_directories(ventusample_careguard PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_careguard PUBLIC cxx_std_20)

add_library(ventusample_audio_telemetry STATIC
    src/audio_telemetry.cpp
    src/audio_telemetry.hpp
)
target_include_directories(ventusample_audio_telemetry PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_audio_telemetry PUBLIC cxx_std_20)

add_library(ventusample_stochastic_router STATIC
    src/stochastic_router.cpp
    src/stochastic_router.hpp
    src/stochastic_routing.cpp
    src/stochastic_routing.hpp
)
target_include_directories(ventusample_stochastic_router PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_stochastic_router PUBLIC cxx_std_20)

add_library(ventusample_audio_evidence STATIC
    src/audio_evidence.cpp
    src/audio_evidence.hpp
)
target_include_directories(ventusample_audio_evidence PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_audio_evidence PUBLIC cxx_std_20)

foreach(target ventusample_musical_time ventusample_occasion_planner ventusample_atomic_quantum ventusample_careguard ventusample_audio_telemetry ventusample_stochastic_router ventusample_audio_evidence)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /EHsc)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endforeach()

add_library(ventusample_core STATIC
    src/generator.cpp
    src/reaper_expression.cpp
    src/cineforge.cpp
    src/audio_suite.cpp
    src/creative_session.cpp
    src/creative_session.hpp
    src/genre_contract.cpp
    src/project_quality.cpp
    src/genre_contract.hpp
    src/creative_identity_catalog.hpp
    src/generator.hpp
    src/plugin_manager.cpp
    src/plugin_manager.hpp
    src/builtin_plugins.cpp
    src/native_dsp/wav_processor.c
    src/native_dsp/ventu_audio.h
    src/native_dsp/block_engine.c
    src/native_dsp/ventu_block_engine.h
    src/quantum_audio.cpp
    src/gaming_audio_profile.cpp
    src/quantum_audio.hpp
    src/audio_diagnostics.cpp
    src/audio_loudness.cpp
    src/audio_loudness.hpp
    # Keep the compiler and executor in core so desktop and API tests link the real implementation.
    src/audio_script.cpp
    src/audio_script.hpp
    src/stereo_phase.cpp
    src/audio_diagnostics.hpp
    src/mastering.cpp
    src/mastering.hpp
    src/living_audio_enhancer.cpp
    src/living_audio_enhancer.hpp
    src/living_instrument_forge.cpp
    src/living_instrument_forge.hpp
    src/runtime_transaction.cpp
    src/runtime_transaction.hpp
    src/octa8.hpp
    src/verse_product_catalog.cpp
    src/verse_product_catalog.hpp
    .veelsevul/runtime/appguard.c
    .veelsevul/runtime/appguard.h
)
target_include_directories(ventusample_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_include_directories(ventusample_core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/.veelsevul/runtime)
target_link_libraries(ventusample_core PUBLIC ventusample_musical_time ventusample_pytyliki_dsp ventusample_stochastic_router ventusample_audio_evidence ventusample_budget_planner ventusample_atomic_quantum ventusample_careguard)
target_compile_features(ventusample_core PUBLIC cxx_std_20)
if(REAPER_SOURCE_DIR)
    target_link_libraries(ventusample_core PUBLIC reaper_ffi)
    target_compile_definitions(ventusample_core PUBLIC VENTU_HAS_REAPER=1)
    message(STATUS "VentuSample: Reaper native C17 expression bridge enabled")
else()
    message(STATUS "VentuSample: Reaper bridge disabled (set REAPER_SOURCE_DIR to enable)")
endif()
if(MSVC)
    target_compile_options(ventusample_core PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(ventusample_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(VENTU_BUILD_DESKTOP)
    find_package(Qt6 QUIET COMPONENTS Widgets)
    if(Qt6Widgets_FOUND)
        find_package(Qt6 QUIET COMPONENTS Multimedia)
        set(CMAKE_AUTOMOC ON)
        add_executable(VentuSample WIN32 MACOSX_BUNDLE
            src/main.cpp
            src/mainwindow.cpp
            src/mainwindow.hpp
            src/material_widgets.cpp
            src/material_widgets.hpp
            src/preset_store.cpp
            src/preset_store.hpp
            src/ui_motion.cpp
            src/ui_motion.hpp
            src/ui_ux.cpp
            src/ui_ux.hpp
            src/quantum_audio_lab.cpp
            src/quantum_audio_lab.hpp
            src/budget_planner_dialog.cpp
            src/budget_planner_dialog.hpp
            src/midi_export.cpp
            src/midi_export.hpp
            src/cineforge_dialog.cpp
            src/cineforge_dialog.hpp
            src/stochastic_dialog.cpp
            src/stochastic_dialog.hpp
            src/audio_suite_dialog.cpp
            src/audio_suite_dialog.hpp
        )
        target_link_libraries(VentuSample PRIVATE ventusample_core Qt6::Widgets)
        if(TARGET ventusample_csharp_music_engine)
            add_dependencies(VentuSample ventusample_csharp_music_engine)
        endif()
        if(Qt6Multimedia_FOUND)
            target_sources(VentuSample PRIVATE
                src/audio_player_dialog.cpp
                src/audio_player_dialog.hpp
            )
            target_link_libraries(VentuSample PRIVATE Qt6::Multimedia)
            target_compile_definitions(VentuSample PRIVATE VENTU_HAS_QT_MULTIMEDIA=1)
            message(STATUS "VentuSample: native audio player enabled (Qt Multimedia)")
        else()
            message(STATUS "VentuSample: Qt Multimedia not found; native audio player is omitted")
        endif()
        target_include_directories(VentuSample PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
        if(VENTU_BUILD_TESTS)
            add_executable(ventusample_preset_tests
                tests/test_preset_store.cpp
                src/preset_store.cpp
                src/preset_store.hpp
            )
            target_link_libraries(ventusample_preset_tests PRIVATE ventusample_core Qt6::Core)
            target_include_directories(ventusample_preset_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
            add_executable(ventusample_ui_motion_tests
                tests/test_ui_motion.cpp
                src/ui_motion.cpp
                src/ui_motion.hpp
            )
            target_link_libraries(ventusample_ui_motion_tests PRIVATE Qt6::Widgets)
            target_include_directories(ventusample_ui_motion_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
            add_executable(ventusample_ui_ux_tests
                tests/test_ui_ux_40026.cpp
                src/ui_ux.cpp
                src/ui_ux.hpp
            )
            target_link_libraries(ventusample_ui_ux_tests PRIVATE Qt6::Widgets)
            target_include_directories(ventusample_ui_ux_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
            add_executable(ventusample_material_widget_tests
                tests/test_material_widgets.cpp
                src/material_widgets.cpp
                src/material_widgets.hpp
            )
            target_link_libraries(ventusample_material_widget_tests PRIVATE Qt6::Widgets)
            target_include_directories(ventusample_material_widget_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
        endif()
        if(WIN32)
            target_compile_definitions(VentuSample PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00 WINVER=0x0A00)
        endif()
        set_target_properties(VentuSample PROPERTIES
            MACOSX_BUNDLE_BUNDLE_NAME "VentuSample"
            MACOSX_BUNDLE_GUI_IDENTIFIER "com.ivan-vhs.ventusample"
            OUTPUT_NAME "VentuSample"
        )
        message(STATUS "VentuSample desktop target enabled (Qt ${Qt6_VERSION})")
    else()
        message(WARNING "Qt 6 Widgets not found: the DSP core and tests will build; install Qt 6 Widgets to build the desktop application.")
    endif()
endif()

if(VENTU_ENABLE_SANITIZERS AND NOT MSVC)
    foreach(target ventusample_core ventusample_musical_time ventusample_stochastic_router ventusample_audio_evidence ventusample_budget_planner ventusample_atomic_quantum ventusample_careguard)
        target_compile_options(${target} PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PUBLIC -fsanitize=address,undefined)
    endforeach()
endif()

if(VENTU_BUILD_TESTS)
    enable_testing()
    add_executable(ventusample_musical_time_tests tests/test_musical_time.cpp)
    target_link_libraries(ventusample_musical_time_tests PRIVATE ventusample_musical_time)
    add_test(NAME ventusample-musical-time COMMAND ventusample_musical_time_tests)
    add_executable(ventusample_ui_material_tests tests/test_ui_materials.cpp)
    target_include_directories(ventusample_ui_material_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    add_test(NAME ventusample-ui-material-contract COMMAND ventusample_ui_material_tests)
    add_executable(ventusample_stereo_phase_tests tests/test_stereo_phase.cpp)
    target_link_libraries(ventusample_stereo_phase_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-stereo-phase-watch COMMAND ventusample_stereo_phase_tests)
    if(VENTU_BUILD_DESKTOP AND Qt6Widgets_FOUND)
        add_test(NAME ventusample-preset-store COMMAND ventusample_preset_tests)
        set_tests_properties(ventusample-preset-store PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME ventusample-ui-motion COMMAND ventusample_ui_motion_tests)
        add_test(NAME ventusample-ui-ux-40026 COMMAND ventusample_ui_ux_tests)
        add_test(NAME ventusample-material-widgets COMMAND ventusample_material_widget_tests)
        set_tests_properties(ventusample-material-widgets PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endif()
    add_executable(ventusample_pytyliki_wav_boundary_tests tests/compat/test_pytyliki_wav_boundaries.c)
    target_link_libraries(ventusample_pytyliki_wav_boundary_tests PRIVATE ventusample_pytyliki_dsp)
    add_test(NAME ventusample-pytyliki-wav-boundaries COMMAND ventusample_pytyliki_wav_boundary_tests)
    add_executable(ventusample_pytyliki_dsp_engine_tests tests/compat/test_pytyliki_dsp_engine.c)
    target_link_libraries(ventusample_pytyliki_dsp_engine_tests PRIVATE ventusample_pytyliki_dsp)
    add_test(NAME ventusample-pytyliki-dsp-engine COMMAND ventusample_pytyliki_dsp_engine_tests)

    # Direct contract tests for the in-core C11 audio primitives.
    add_executable(ventusample_native_wav_boundary_tests tests/test_wav_boundaries.c)
    target_include_directories(ventusample_native_wav_boundary_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/native_dsp)
    target_link_libraries(ventusample_native_wav_boundary_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-native-wav-boundaries COMMAND ventusample_native_wav_boundary_tests)

    add_executable(ventusample_native_dsp_engine_tests tests/test_dsp_engine.c)
    target_include_directories(ventusample_native_dsp_engine_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/native_dsp)
    target_link_libraries(ventusample_native_dsp_engine_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-native-dsp-engine COMMAND ventusample_native_dsp_engine_tests)
    add_executable(ventusample_audio_error_tests tests/compat/test_audio_errors.c)
    target_link_libraries(ventusample_audio_error_tests PRIVATE ventusample_pytyliki_dsp)
    add_test(NAME ventusample-audio-diagnostics COMMAND ventusample_audio_error_tests)
    add_executable(ventusample_resample_tests tests/compat/test_resample.c)
    target_link_libraries(ventusample_resample_tests PRIVATE ventusample_pytyliki_dsp)
    add_test(NAME ventusample-resample COMMAND ventusample_resample_tests)
    add_executable(ventusample_midi_file_tests tests/compat/test_midi_file.c)
    target_link_libraries(ventusample_midi_file_tests PRIVATE ventusample_pytyliki_dsp)
    add_test(NAME ventusample-midi-file COMMAND ventusample_midi_file_tests)
    add_executable(ventusample_spectrum_tests tests/compat/test_spectrum.c)
    target_link_libraries(ventusample_spectrum_tests PRIVATE ventusample_pytyliki_dsp)
    add_test(NAME ventusample-offline-spectrum COMMAND ventusample_spectrum_tests)
    add_executable(ventusample_audio_evidence_tests tests/test_audio_evidence.cpp)
    target_link_libraries(ventusample_audio_evidence_tests PRIVATE ventusample_audio_evidence)
    add_test(NAME ventusample-audio-evidence-v1 COMMAND ventusample_audio_evidence_tests)

    add_executable(ventusample_creative_session_tests tests/test_creative_session.cpp)
    target_link_libraries(ventusample_creative_session_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-creative-session COMMAND ventusample_creative_session_tests)

    add_executable(ventusample_tests tests/test_generator.cpp)
    target_link_libraries(ventusample_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-generator COMMAND ventusample_tests)
    add_executable(ventusample_genre_contract_tests tests/test_genre_contract.cpp)
    target_link_libraries(ventusample_genre_contract_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-genre-contract-v1 COMMAND ventusample_genre_contract_tests)
    add_executable(ventusample_project_quality_tests tests/test_project_quality.cpp)
    target_link_libraries(ventusample_project_quality_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-project-quality-v1 COMMAND ventusample_project_quality_tests)
    add_executable(ventusample_occasion_tests tests/test_occasion_planner.cpp)
    target_link_libraries(ventusample_occasion_tests PRIVATE ventusample_occasion_planner)
    add_test(NAME ventusample-occasion-planner COMMAND ventusample_occasion_tests)
    add_executable(ventusample_plugin_tests tests/test_plugins.cpp)
    target_link_libraries(ventusample_plugin_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-plugin-host COMMAND ventusample_plugin_tests)
    add_executable(ventusample_runtime_transaction_tests tests/test_runtime_transaction.cpp)
    target_link_libraries(ventusample_runtime_transaction_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-runtime-transaction COMMAND ventusample_runtime_transaction_tests)

    add_executable(ventusample_audio_telemetry_tests tests/test_audio_telemetry.cpp)
    target_link_libraries(ventusample_audio_telemetry_tests PRIVATE ventusample_audio_telemetry)
    add_test(NAME ventusample-audio-telemetry COMMAND ventusample_audio_telemetry_tests)
    add_executable(ventusample_octa8_tests tests/test_octa8.cpp)
    target_link_libraries(ventusample_octa8_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-octa8-types COMMAND ventusample_octa8_tests)
    add_executable(ventusample_stochastic_tests tests/test_stochastic_router.cpp)
    target_link_libraries(ventusample_stochastic_tests PRIVATE ventusample_stochastic_router)
    add_test(NAME ventusample-stochastic-routing COMMAND ventusample_stochastic_tests)
    add_executable(ventusample_realtime_queue_tests tests/test_realtime_spsc_queue.cpp)
    target_link_libraries(ventusample_realtime_queue_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-realtime-spsc-queue COMMAND ventusample_realtime_queue_tests)
    add_executable(ventusample_quantum_audio_tests tests/test_quantum_audio.cpp)
    target_link_libraries(ventusample_quantum_audio_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-quantum-audio COMMAND ventusample_quantum_audio_tests)
    add_executable(ventusample_quantum_audio_chain_tests tests/test_quantum_audio_chain.cpp)
    target_link_libraries(ventusample_quantum_audio_chain_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-quantum-audio-chain COMMAND ventusample_quantum_audio_chain_tests)
    add_executable(ventusample_audio_script_tests tests/test_audio_script.cpp)
    target_link_libraries(ventusample_audio_script_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-audio-script-v1 COMMAND ventusample_audio_script_tests)
    add_executable(ventusample_budget_tests tests/test_budget_planner.cpp)
    target_link_libraries(ventusample_budget_tests PRIVATE ventusample_budget_planner)
    add_test(NAME ventusample-budget-planner COMMAND ventusample_budget_tests)
    add_executable(ventusample_atomic_quantum_tests tests/test_atomic_quantum.cpp)
    target_link_libraries(ventusample_atomic_quantum_tests PRIVATE ventusample_atomic_quantum)
    add_test(NAME ventusample-atomic-quantum COMMAND ventusample_atomic_quantum_tests)
    add_executable(ventusample_reaper_expression_tests tests/test_reaper_expression.cpp)
    target_link_libraries(ventusample_reaper_expression_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-reaper-expression-bridge COMMAND ventusample_reaper_expression_tests)
    find_package(Python3 QUIET COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME ventusample-contract COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_project_contract.py)
        add_test(NAME ventusample-plugin-federation COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_plugin_federation.py)
        add_test(NAME ventusample-manifest-fixture COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_generated_fixture.py)
        add_test(NAME ventusample-pack-audit COMMAND ${CMAKE_COMMAND} -E env "PYTHONPATH=${CMAKE_CURRENT_SOURCE_DIR}" ${Python3_EXECUTABLE} -m unittest tests.test_ventusample_pack_audit -v)
        add_test(NAME ventusample-media-preservation COMMAND ${CMAKE_COMMAND} -E env "PYTHONPATH=${CMAKE_CURRENT_SOURCE_DIR}" ${Python3_EXECUTABLE} -m unittest tests.test_media_preservation -v)
        add_test(NAME ventusample-lco-sonification COMMAND ${CMAKE_COMMAND} -E env "PYTHONPATH=${CMAKE_CURRENT_SOURCE_DIR}" ${Python3_EXECUTABLE} -m unittest tests.test_lco_sonify -v)
        set_tests_properties(ventusample-manifest-fixture PROPERTIES DEPENDS ventusample-generator)
    endif()
endif()


if(VENTU_BUILD_TESTS)
    add_executable(ventusample_careguard_tests tests/test_careguard.cpp)
    target_link_libraries(ventusample_careguard_tests PRIVATE ventusample_careguard)
    add_test(NAME ventusample-careguard-v1 COMMAND ventusample_careguard_tests)
    add_executable(ventusample_clife_tests tests/test_clife.cpp)
    target_link_libraries(ventusample_clife_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-clife-checkpoint-recovery COMMAND ventusample_clife_tests)
endif()


if(VENTU_BUILD_TESTS)
    add_executable(ventusample_audio_diagnostics_tests tests/test_audio_diagnostics.cpp)
    target_link_libraries(ventusample_audio_diagnostics_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-audio-diagnostics-analysis COMMAND ventusample_audio_diagnostics_tests)

    add_executable(ventusample_mastering_tests tests/test_mastering.cpp)
    target_link_libraries(ventusample_mastering_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-mastering COMMAND ventusample_mastering_tests)
    add_executable(ventusample_living_audio_enhancer_tests tests/test_living_audio_enhancer.cpp)
    target_link_libraries(ventusample_living_audio_enhancer_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-living-audio-enhancer COMMAND ventusample_living_audio_enhancer_tests)
    add_executable(ventusample_living_instrument_forge_tests tests/test_living_instrument_forge.cpp)
    target_link_libraries(ventusample_living_instrument_forge_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-living-instrument-forge COMMAND ventusample_living_instrument_forge_tests)
    add_executable(ventusample_audio_loudness_tests tests/test_audio_loudness.cpp)
    target_link_libraries(ventusample_audio_loudness_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-audio-integrated-loudness COMMAND ventusample_audio_loudness_tests)
endif()
