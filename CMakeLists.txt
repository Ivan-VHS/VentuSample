cmake_minimum_required(VERSION 3.21)
project(VentuSample VERSION 0.2.0 LANGUAGES C CXX)

option(VENTU_BUILD_DESKTOP "Build the native Qt desktop workstation when Qt 6 is available" ON)
option(VENTU_BUILD_TESTS "Build deterministic generator tests" ON)
option(VENTU_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer on GCC/Clang" OFF)
set(REAPER_SOURCE_DIR "" CACHE PATH "Optional local Reaper source tree for native expression integration")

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
    src/compat/pytyliki-dsp/audio_dsp.c
    src/compat/pytyliki-dsp/audio_dsp.h
    src/compat/pytyliki-dsp/audio_genre.c
    src/compat/pytyliki-dsp/audio_genre.h
    src/compat/pytyliki-dsp/audio_loudness.c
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

# Pytyliki's bounded C11 analysis ABI now lives under VentuSample as a
# compatibility module; the native Ventu analysis APIs remain authoritative.
add_library(ventusample_legacy_analysis_compat STATIC
    src/native_dsp/compat/pytyliki/audio_dsp.c
    src/native_dsp/compat/pytyliki/audio_dsp.h
    src/native_dsp/compat/pytyliki/audio_genre.c
    src/native_dsp/compat/pytyliki/audio_genre.h
    src/native_dsp/compat/pytyliki/audio_loudness.c
)
target_include_directories(ventusample_legacy_analysis_compat PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/native_dsp/compat/pytyliki)
set_target_properties(ventusample_legacy_analysis_compat PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
if(UNIX)
    target_link_libraries(ventusample_legacy_analysis_compat PUBLIC m)
endif()
if(MSVC)
    target_compile_options(ventusample_legacy_analysis_compat PRIVATE /W4)
else()
    target_compile_options(ventusample_legacy_analysis_compat PRIVATE -Wall -Wextra -Wpedantic)
endif()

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

# Optional Reaper audio-stream bridge; a trusted OS audio adapter still owns the device.
if(TARGET reaper_platform_runtime)
    add_library(ventusample_reaper_audio_bridge STATIC
        src/reaper_platform_audio_bridge.cpp
        src/reaper_platform_audio_bridge.hpp
    )
    target_include_directories(ventusample_reaper_audio_bridge PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(ventusample_reaper_audio_bridge PUBLIC reaper_platform_runtime)
    target_compile_features(ventusample_reaper_audio_bridge PUBLIC cxx_std_20)
    if(MSVC)
        target_compile_options(ventusample_reaper_audio_bridge PRIVATE /W4 /permissive- /EHsc)
    else()
        target_compile_options(ventusample_reaper_audio_bridge PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endif()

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

add_library(ventusample_audio_archive_evidence STATIC
    src/audio_archive_evidence.cpp
    src/audio_archive_evidence.hpp
)
target_include_directories(ventusample_audio_archive_evidence PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_audio_archive_evidence PUBLIC cxx_std_20)
target_include_directories(ventusample_audio_evidence PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_audio_evidence PUBLIC cxx_std_20)

add_library(ventusample_spatial_audio STATIC
    src/spatial_audio.cpp
    src/spatial_audio.hpp
)
target_include_directories(ventusample_spatial_audio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_spatial_audio PUBLIC cxx_std_20)

foreach(target ventusample_occasion_planner ventusample_atomic_quantum ventusample_careguard ventusample_audio_telemetry ventusample_stochastic_router ventusample_audio_evidence ventusample_spatial_audio)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /EHsc)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endforeach()

add_library(ventusample_signal_analysis STATIC
    src/analysis/signal_analysis_v1.c
    src/analysis/signal_analysis_v1.h
    src/analysis/genre_profile_v1.c
    src/analysis/genre_profile_v1.h
)
target_include_directories(ventusample_signal_analysis PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
set_target_properties(ventusample_signal_analysis PROPERTIES
    C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF
)
if(UNIX)
    target_link_libraries(ventusample_signal_analysis PUBLIC m)
endif()
if(MSVC)
    target_compile_options(ventusample_signal_analysis PRIVATE /W4)
else()
    target_compile_options(ventusample_signal_analysis PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(ventusample_core STATIC
    src/generator.cpp
    src/arrangement_project.cpp
    src/arrangement_project.hpp
    src/midi_export.cpp
    src/midi_export.hpp
    src/reaper_expression.cpp
    src/midi_export.cpp
    src/audio_loudness.cpp
    src/audio_loudness.hpp
    src/audio_suite.cpp
    src/sample_workbench.cpp
    src/sample_workbench.hpp
    src/creative_session.cpp
    src/composition_rework.cpp
    src/composition_rework.hpp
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
    src/audio_script.cpp
    src/audio_script.hpp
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
    src/sound_completion.cpp
    src/sound_completion.hpp
    src/runtime_transaction.cpp
    src/clife.cpp
    src/clife.hpp
    src/runtime_transaction.hpp
    src/octa8.hpp
    src/verse_product_catalog.cpp
    src/verse_product_catalog.hpp
    .veelsevul/runtime/appguard.c
    .veelsevul/runtime/appguard.h
)
target_include_directories(ventusample_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_include_directories(ventusample_core PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/.veelsevul/runtime)
target_link_libraries(ventusample_core PUBLIC ventusample_musical_time ventusample_pytyliki_dsp ventusample_stochastic_router ventusample_audio_evidence ventusample_signal_analysis ventusample_budget_planner ventusample_atomic_quantum ventusample_careguard)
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
            src/audio_script_dialog.cpp
            src/audio_script_dialog.hpp
            src/main.cpp
            src/mainwindow.cpp
            src/mainwindow.hpp
            src/creative_pack_dialog.cpp
            src/creative_pack_dialog.hpp
            src/preset_store.cpp
            src/preset_store.hpp
            src/arrangement_store.cpp
            src/arrangement_store.hpp
            src/ui_motion.cpp
            src/ui_motion.hpp
            src/ui_ux.cpp
            src/ui_ux.hpp
            src/quantum_audio_lab.cpp
            src/quantum_audio_lab.hpp
            src/budget_planner_dialog.cpp
            src/budget_planner_dialog.hpp
            src/cineforge_dialog.cpp
            src/cineforge_dialog.hpp
            src/stochastic_dialog.cpp
            src/stochastic_dialog.hpp
            src/audio_suite_dialog.cpp
            src/audio_suite_dialog.hpp
            src/sample_workbench_dialog.cpp
            src/sample_workbench_dialog.hpp
        )
        target_link_libraries(VentuSample PRIVATE ventusample_core Qt6::Widgets)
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

            add_executable(ventusample_arrangement_store_tests
                tests/test_arrangement_store.cpp
                src/arrangement_store.cpp
                src/arrangement_store.hpp
            )
            target_link_libraries(ventusample_arrangement_store_tests PRIVATE
                ventusample_musical_time Qt6::Core
            )
            target_include_directories(ventusample_arrangement_store_tests PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/src
            )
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
    foreach(target ventusample_core ventusample_musical_time ventusample_stochastic_router ventusample_audio_evidence ventusample_signal_analysis ventusample_budget_planner ventusample_atomic_quantum ventusample_careguard)
        target_compile_options(${target} PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PUBLIC -fsanitize=address,undefined)
    endforeach()
endif()

if(VENTU_BUILD_TESTS)
    enable_testing()

    # Migrated Pytyliki C11 ABI: retained only as a compatibility surface.
    add_executable(ventusample_legacy_audio_dsp_tests tests/compat/pytyliki_analysis/test_audio_dsp.c)
    target_link_libraries(ventusample_legacy_audio_dsp_tests PRIVATE ventusample_legacy_analysis_compat)
    add_test(NAME ventusample-legacy-audio-analysis-v1 COMMAND ventusample_legacy_audio_dsp_tests)

    add_executable(ventusample_legacy_audio_genre_tests tests/compat/pytyliki_analysis/test_audio_genre.c)
    target_link_libraries(ventusample_legacy_audio_genre_tests PRIVATE ventusample_legacy_analysis_compat)
    add_test(NAME ventusample-legacy-audio-genre-v1 COMMAND ventusample_legacy_audio_genre_tests)

    add_executable(ventusample_legacy_audio_loudness_tests tests/compat/pytyliki_analysis/test_audio_loudness.c)
    target_link_libraries(ventusample_legacy_audio_loudness_tests PRIVATE ventusample_legacy_analysis_compat)
    add_test(NAME ventusample-legacy-audio-loudness-v1 COMMAND ventusample_legacy_audio_loudness_tests)

    add_executable(ventusample_legacy_genreflow_boundary_tests tests/compat/pytyliki_analysis/test_genreflow_boundary.c)
    target_link_libraries(ventusample_legacy_genreflow_boundary_tests PRIVATE ventusample_legacy_analysis_compat)
    add_test(NAME ventusample-legacy-genreflow-pcm-boundary COMMAND ventusample_legacy_genreflow_boundary_tests)

    add_executable(ventusample_legacy_audio_analysis_example examples/compat/pytyliki_audio_analysis.c)
    target_link_libraries(ventusample_legacy_audio_analysis_example PRIVATE ventusample_legacy_analysis_compat)
    add_test(NAME ventusample-legacy-audio-analysis-example COMMAND ventusample_legacy_audio_analysis_example)
    add_executable(ventusample_musical_time_tests tests/test_musical_time.cpp)
    target_link_libraries(ventusample_musical_time_tests PRIVATE ventusample_musical_time)
    add_test(NAME ventusample-musical-time COMMAND ventusample_musical_time_tests)
    add_executable(ventusample_ui_material_tests tests/test_ui_materials.cpp)
    target_include_directories(ventusample_ui_material_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    add_test(NAME ventusample-ui-material-contract COMMAND ventusample_ui_material_tests)
    add_executable(ventusample_signal_analysis_tests tests/analysis/test_signal_analysis_v1.c)
    target_link_libraries(ventusample_signal_analysis_tests PRIVATE ventusample_signal_analysis)
    add_test(NAME ventusample-signal-analysis-v1 COMMAND ventusample_signal_analysis_tests)
    add_executable(ventusample_genre_profile_tests tests/analysis/test_genre_profile_v1.c)
    target_link_libraries(ventusample_genre_profile_tests PRIVATE ventusample_signal_analysis)
    add_test(NAME ventusample-genre-profile-v1 COMMAND ventusample_genre_profile_tests)
    add_executable(ventusample_signal_analysis_readonly_tests tests/analysis/test_signal_analysis_readonly_v1.c)
    target_link_libraries(ventusample_signal_analysis_readonly_tests PRIVATE ventusample_signal_analysis)
    add_test(NAME ventusample-signal-analysis-readonly-v1 COMMAND ventusample_signal_analysis_readonly_tests)
    add_executable(ventusample_audio_analysis_example examples/audio_analysis_v1.c)
    target_link_libraries(ventusample_audio_analysis_example PRIVATE ventusample_signal_analysis)
    add_test(NAME ventusample-audio-analysis-example-v1 COMMAND ventusample_audio_analysis_example)
    add_executable(ventusample_stereo_phase_tests tests/test_stereo_phase.cpp)
    target_link_libraries(ventusample_stereo_phase_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-stereo-phase-watch COMMAND ventusample_stereo_phase_tests)
    if(VENTU_BUILD_DESKTOP AND Qt6Widgets_FOUND)
        add_test(NAME ventusample-preset-store COMMAND ventusample_preset_tests)
        set_tests_properties(ventusample-preset-store PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME ventusample-arrangement-store COMMAND ventusample_arrangement_store_tests)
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
    add_executable(ventusample_pytyliki_audio_analysis_tests tests/compat/test_audio_dsp.c)
    target_link_libraries(ventusample_pytyliki_audio_analysis_tests PRIVATE ventusample_pytyliki_dsp)
    add_test(NAME ventusample-pytyliki-audio-analysis-v1 COMMAND ventusample_pytyliki_audio_analysis_tests)
    add_executable(ventusample_pytyliki_audio_genre_tests tests/compat/test_audio_genre.c)
    target_link_libraries(ventusample_pytyliki_audio_genre_tests PRIVATE ventusample_pytyliki_dsp)
    add_test(NAME ventusample-pytyliki-audio-genre-v1 COMMAND ventusample_pytyliki_audio_genre_tests)
    add_executable(ventusample_pytyliki_audio_loudness_tests tests/compat/test_audio_loudness.c)
    target_link_libraries(ventusample_pytyliki_audio_loudness_tests PRIVATE ventusample_pytyliki_dsp)
    add_test(NAME ventusample-pytyliki-audio-loudness-v1 COMMAND ventusample_pytyliki_audio_loudness_tests)
    add_executable(ventusample_genreflow_audio_boundary_tests tests/compat/test_genreflow_audio_boundary.c)
    target_link_libraries(ventusample_genreflow_audio_boundary_tests PRIVATE ventusample_pytyliki_dsp)
    add_test(NAME ventusample-genreflow-audio-boundary COMMAND ventusample_genreflow_audio_boundary_tests)
    add_executable(ventusample_pytyliki_audio_analysis_example examples/compat/05_audio_analysis.c)
    target_link_libraries(ventusample_pytyliki_audio_analysis_example PRIVATE ventusample_pytyliki_dsp)
    add_test(NAME ventusample-pytyliki-audio-analysis-example COMMAND ventusample_pytyliki_audio_analysis_example)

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
    add_executable(ventusample_sample_workbench_tests tests/test_sample_workbench.cpp)
    target_link_libraries(ventusample_sample_workbench_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-sample-workbench COMMAND ventusample_sample_workbench_tests)

    add_executable(ventusample_audio_evidence_tests tests/test_audio_evidence.cpp)
    target_link_libraries(ventusample_audio_evidence_tests PRIVATE ventusample_audio_evidence)
    add_test(NAME ventusample-audio-evidence-v1 COMMAND ventusample_audio_evidence_tests)

    add_executable(ventusample_spatial_audio_tests tests/test_spatial_audio.cpp)
    target_link_libraries(ventusample_spatial_audio_tests PRIVATE ventusample_spatial_audio)
    add_test(NAME ventusample-spatial-audio-v1 COMMAND ventusample_spatial_audio_tests)

    add_executable(ventusample_creative_session_tests tests/test_creative_session.cpp)
    target_link_libraries(ventusample_creative_session_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-creative-session COMMAND ventusample_creative_session_tests)

    add_executable(ventusample_composition_rework_tests tests/test_composition_rework.cpp)
    target_link_libraries(ventusample_composition_rework_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-composition-rework-v1 COMMAND ventusample_composition_rework_tests)

    add_executable(ventusample_tests tests/test_generator.cpp)
    target_link_libraries(ventusample_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-generator COMMAND ventusample_tests)
    add_executable(ventusample_music_reference_tests tests/test_music_reference.cpp)
    target_link_libraries(ventusample_music_reference_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-music-reference-dna COMMAND ventusample_music_reference_tests)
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
        add_test(NAME ventusample-pack-audit COMMAND ${Python3_EXECUTABLE} -m unittest tests.test_ventusample_pack_audit -v)
        add_test(NAME ventusample-media-preservation COMMAND ${Python3_EXECUTABLE} -m unittest tests.test_media_preservation -v)
        add_test(NAME ventusample-lco-sonification COMMAND ${Python3_EXECUTABLE} -m unittest tests.test_lco_sonify -v)
        set_tests_properties(
            ventusample-manifest-fixture
            ventusample-pack-audit
            ventusample-media-preservation
            ventusample-lco-sonification
            PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        )
        set_tests_properties(ventusample-manifest-fixture PROPERTIES DEPENDS ventusample-generator)
    endif()
endif()


if(VENTU_BUILD_TESTS)
    add_executable(ventusample_careguard_tests tests/test_careguard.cpp)
    target_link_libraries(ventusample_careguard_tests PRIVATE ventusample_careguard)
    add_test(NAME ventusample-careguard-v1 COMMAND ventusample_careguard_tests)
    add_executable(ventusample_clife_tests tests/test_clife.cpp src/clife.cpp)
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

    add_executable(ventusample_sound_completion_tests tests/test_sound_completion.cpp)
    target_link_libraries(ventusample_sound_completion_tests PRIVATE ventusample_core)
    add_test(NAME ventusample-sound-completion COMMAND ventusample_sound_completion_tests)
endif()

# Deterministic sample-pack manifest, integrity and rights metadata.
add_library(ventusample_pack_manifest STATIC
    src/pack_manifest.cpp
    src/pack_manifest.hpp
)
target_include_directories(ventusample_pack_manifest PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_pack_manifest PUBLIC cxx_std_20)
if(MSVC)
    target_compile_options(ventusample_pack_manifest PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(ventusample_pack_manifest PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(VENTU_BUILD_TESTS)
    add_executable(ventusample_pack_manifest_tests tests/test_pack_manifest.cpp)
    target_link_libraries(ventusample_pack_manifest_tests PRIVATE ventusample_pack_manifest)
    add_test(NAME ventusample-pack-manifest-contracts COMMAND ventusample_pack_manifest_tests)
endif()

# Safe, metadata-only RIFF/WAVE probe for pack validation and sample inspection.
add_library(ventusample_wav_probe STATIC
    src/wav_probe.cpp
    src/wav_probe.hpp
)
target_include_directories(ventusample_wav_probe PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_wav_probe PUBLIC cxx_std_20)
if(MSVC)
    target_compile_options(ventusample_wav_probe PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(ventusample_wav_probe PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(VENTU_BUILD_TESTS)
    add_executable(ventusample_wav_probe_tests tests/test_wav_probe.cpp)
    target_link_libraries(ventusample_wav_probe_tests PRIVATE ventusample_wav_probe)
    add_test(NAME ventusample-wav-probe-contracts COMMAND ventusample_wav_probe_tests)
endif()

if(VENTU_BUILD_TESTS)
    add_executable(ventusample_framework_scale3_tests tests/test_framework_scale3.cpp)
    target_include_directories(ventusample_framework_scale3_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(MSVC)
        target_compile_options(ventusample_framework_scale3_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(ventusample_framework_scale3_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
    add_test(NAME ventusample-framework-scale3 COMMAND ventusample_framework_scale3_tests)
endif()

# Trill Drill Will: deterministic phrase maps and arrangement sections.
# This target is independent from the audio callback and does not render PCM.
add_library(ventusample_trill_drill_will STATIC
    src/trill_drill_will.cpp
    src/trill_drill_will.hpp
)
target_include_directories(ventusample_trill_drill_will PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(ventusample_trill_drill_will PUBLIC cxx_std_20)
if(MSVC)
    target_compile_options(ventusample_trill_drill_will PRIVATE /W4 /permissive-)
else()
    target_compile_options(ventusample_trill_drill_will PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(VENTU_BUILD_TESTS)
    add_executable(ventusample_trill_drill_will_tests
        tests/test_trill_drill_will.cpp)
    target_link_libraries(ventusample_trill_drill_will_tests PRIVATE
        ventusample_trill_drill_will)
    add_test(NAME ventusample-trill-drill-will-v1
        COMMAND ventusample_trill_drill_will_tests)
endif()

