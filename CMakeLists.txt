cmake_minimum_required(VERSION 3.28)

# Versão a partir de git describe (tag vX.Y.Z + commits). Fallback 0.9.4.
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/CueDeckGitVersion.cmake")

project(CueDeck VERSION ${CUEDECK_VERSION_BASE} LANGUAGES C CXX)

# Artefactos legíveis por scripts (MSI / GitHub Release) sem re-parse do CMakeLists.
file(WRITE "${CMAKE_BINARY_DIR}/cuedeck_version_base.txt" "${CUEDECK_VERSION_BASE}\n")
file(WRITE "${CMAKE_BINARY_DIR}/cuedeck_version_full.txt" "${CUEDECK_VERSION_FULL}\n")
file(WRITE "${CMAKE_BINARY_DIR}/cuedeck_git_describe.txt" "${CUEDECK_GIT_DESCRIBE}\n")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Encoding (MSVC): evitar mojibake em acentos pt-PT.
# Microsoft Learn: /utf-8 = /source-charset:utf-8 /execution-charset:utf-8
# (+ /validate-charset). Fontes UTF-8 sem BOM; literais UI com u8"…" + cuedeck::u8s.
# Ver scripts/Test-CueDeckEncoding.ps1 (CI / pré-release).
# ---------------------------------------------------------------------------
if(MSVC)
  add_compile_options(/utf-8)
endif()

option(CUEDECK_BUILD_TESTS "Build CueDeck unit/integration tests" ON)
option(CUEDECK_ENCODING_CHECK "Correr Test-CueDeckEncoding.ps1 antes de compilar CueDeck" ON)
option(CUEDECK_FETCH_JUCE "Fetch JUCE via FetchContent" ON)
option(CUEDECK_WITH_VST3 "Enable VST3 host (JUCE embedded VST3 SDK)" ON)

set(CUEDECK_JUCE_GIT_TAG "9.0.5" CACHE STRING "Pinned JUCE git tag")
set(CUEDECK_JUCE_GIT_COMMIT "d60b7a78030661574a615b586d9325ba7a7fa7dd" CACHE STRING "Pinned JUCE commit")

include(FetchContent)

if(CUEDECK_FETCH_JUCE)
  FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG ${CUEDECK_JUCE_GIT_TAG}
    GIT_SHALLOW TRUE
  )
  FetchContent_MakeAvailable(JUCE)
endif()

# libebur128 (MIT) — EBU R128 / ITU-R BS.1770 offline (Analisar áudio).
# Compilamos só ebur128.c (evita cmake_minimum_required antigo do upstream).
FetchContent_Declare(
  libebur128
  GIT_REPOSITORY https://github.com/jiixyj/libebur128.git
  GIT_TAG v1.2.6
  GIT_SHALLOW TRUE
)
# CMP0169: Preferimos Populate + add_library próprio (CMake upstream da lib é antigo).
if(POLICY CMP0169)
  cmake_policy(SET CMP0169 OLD)
endif()
FetchContent_GetProperties(libebur128)
if(NOT libebur128_POPULATED)
  FetchContent_Populate(libebur128)
endif()
if(NOT TARGET ebur128)
  add_library(ebur128 STATIC "${libebur128_SOURCE_DIR}/ebur128/ebur128.c")
  target_include_directories(ebur128
    PUBLIC "${libebur128_SOURCE_DIR}/ebur128"
    PRIVATE "${libebur128_SOURCE_DIR}/ebur128/queue")
  # Sem queue.h do sistema em MSVC — usar cópia interna da lib.
  target_compile_definitions(ebur128 PRIVATE ENABLE_INTERNAL_QUEUE_H _USE_MATH_DEFINES)
  set_target_properties(ebur128 PROPERTIES
    C_STANDARD 99
    POSITION_INDEPENDENT_CODE ON)
endif()

juce_add_gui_app(CueDeck
  VERSION ${PROJECT_VERSION}
  PRODUCT_NAME "CueDeck"
  COMPANY_NAME "CueDeck"
  BUNDLE_ID com.cuedeck.app
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/docs/CueDeck_Logo_Pads/PNG/CueDeck_Simbolo_512.png"
  NEEDS_WEB_BROWSER FALSE
  NEEDS_CURL TRUE
)

juce_add_binary_data(CueDeckBrand
  NAMESPACE cuedeck_brand
  HEADER_NAME BrandData.h
  SOURCES
    docs/CueDeck_Logo_Pads/PNG/CueDeck_Simbolo_256.png
)

juce_add_binary_data(CueDeckLocales
  NAMESPACE cuedeck_locales
  HEADER_NAME LocalesData.h
  SOURCES
    locales/pt-PT.json
    locales/en-US.json
    locales/es-ES.json
    locales/fr-FR.json
    locales/de-DE.json
)

juce_add_binary_data(CueDeckTestTones
  NAMESPACE cuedeck_testtones
  HEADER_NAME TestTonesData.h
  SOURCES
    assets/test_tones/soundcheck_enUS_l.wav
    assets/test_tones/soundcheck_enUS_r.wav
)

juce_add_binary_data(CueDeckRemoteUi
  NAMESPACE cuedeck_remote_ui
  HEADER_NAME RemoteUiData.h
  SOURCES
    src/remote/web/index.html
    src/remote/web/remote.css
    src/remote/web/remote.js
    src/remote/web/production.html
    src/remote/web/production.css
    src/remote/web/production.js
)

juce_generate_juce_header(CueDeck)

# Evitar backslashes no macro C++ (escape sequences no MSVC).
string(REPLACE "\\" "/" CUEDECK_SOURCE_DIR_POSIX "${CMAKE_SOURCE_DIR}")

target_sources(CueDeck PRIVATE
  src/app/Main.cpp
  src/app/CrashDump.cpp
  src/app/CrashDump.h
  src/app/AppPaths.cpp
  src/app/AppPaths.h
  src/app/AppSession.cpp
  src/app/AppSession.h
  src/app/AppView.h
  src/app/PreflightService.cpp
  src/app/PreflightService.h
  src/app/SessionLock.cpp
  src/app/SessionLock.h
  src/app/UpdateService.cpp
  src/app/UpdateService.h
  src/app/Localization.cpp
  src/app/Localization.h
  src/app/Utf8.h
  src/ui/MainComponent.cpp
  src/ui/MainComponent.h
  src/ui/LookAndFeelTokens.h
  src/ui/TopBar.cpp
  src/ui/TopBar.h
  src/ui/SideNav.cpp
  src/ui/SideNav.h
  src/ui/TransportBar.cpp
  src/ui/TransportBar.h
  src/ui/views/CuesView.cpp
  src/ui/views/CuesView.h
  src/ui/views/CueInspector.cpp
  src/ui/views/CueInspector.h
  src/ui/views/CueLibraryPanel.cpp
  src/ui/views/CueLibraryPanel.h
  src/ui/views/LibraryView.cpp
  src/ui/views/LibraryView.h
  src/ui/views/PadsView.cpp
  src/ui/views/PadsView.h
  src/ui/views/MixerView.cpp
  src/ui/views/MixerView.h
  src/ui/views/FxRackPanel.cpp
  src/ui/views/FxRackPanel.h
  src/ui/views/RoutingView.cpp
  src/ui/views/RoutingView.h
  src/ui/views/SettingsView.cpp
  src/ui/views/SettingsView.h
  src/ui/views/AudioEditWindow.cpp
  src/ui/views/AudioEditWindow.h
  src/ui/views/WaveformRegionWindow.cpp
  src/ui/views/WaveformRegionWindow.h
  src/ui/views/StartupWelcomePanel.cpp
  src/ui/views/StartupWelcomePanel.h
  src/persistence/ProjectStore.cpp
  src/persistence/ProjectStore.h
  src/persistence/ProjectUndoStack.cpp
  src/persistence/ProjectUndoStack.h
  src/persistence/ProjectPackage.cpp
  src/persistence/ProjectPackage.h
  src/persistence/AppPreferences.cpp
  src/persistence/AppPreferences.h
  src/persistence/ProjectVersionHistory.cpp
  src/persistence/ProjectVersionHistory.h
  src/persistence/UiWindowStateStore.cpp
  src/persistence/UiWindowStateStore.h
  src/persistence/RecentProjectsStore.cpp
  src/persistence/RecentProjectsStore.h
  src/diagnostics/DiagnosticExport.cpp
  src/diagnostics/DiagnosticExport.h
  src/diagnostics/DebugTrace.cpp
  src/diagnostics/DebugTrace.h
  src/ui/DebugTraceWindow.cpp
  src/ui/DebugTraceWindow.h
  src/ui/UpdateProgressDialog.cpp
  src/ui/UpdateProgressDialog.h
  src/audio/AudioEngine.cpp
  src/audio/AudioEngine.h
  src/audio/DeviceSlotEndpoint.cpp
  src/audio/DeviceSlotEndpoint.h
  src/audio/AsrcOccupancyController.cpp
  src/audio/AsrcOccupancyController.h
  src/audio/AsrcLinearResampler.cpp
  src/audio/AsrcLinearResampler.h
  src/audio/MasterRecorder.cpp
  src/audio/MasterRecorder.h
  src/audio/OfflineRenderer.cpp
  src/audio/OfflineRenderer.h
  src/audio/AudioEditModel.cpp
  src/audio/AudioEditModel.h
  src/audio/AudioEditCache.cpp
  src/audio/AudioEditCache.h
  src/audio/AudioPrefetchService.cpp
  src/audio/AudioPrefetchService.h
  src/audio/LoudnessEstimate.cpp
  src/audio/LoudnessEstimate.h
  src/audio/LiveLoudnessMeter.cpp
  src/audio/LiveLoudnessMeter.h
  src/audio/TestToneGenerator.cpp
  src/audio/TestToneGenerator.h
  src/audio/PluginChain.cpp
  src/audio/PluginChain.h
  src/devices/DeviceEndpointRegistry.cpp
  src/devices/DeviceEndpointRegistry.h
  src/cues/CueScheduler.cpp
  src/cues/CueScheduler.h
  src/cues/PadBank.cpp
  src/cues/PadBank.h
  src/control/CommandDispatcher.cpp
  src/control/CommandDispatcher.h
  src/control/GoCrossfade.h
  src/control/GoDebounce.h
  src/control/ActionCatalog.cpp
  src/control/ActionCatalog.h
  src/control/KeyBindingStore.cpp
  src/control/KeyBindingStore.h
  src/ui/views/ShortcutsSettingsPanel.cpp
  src/ui/views/ShortcutsSettingsPanel.h
  src/control/TimecodeClock.cpp
  src/control/TimecodeClock.h
  src/control/MidiCommandRouter.cpp
  src/control/MidiCommandRouter.h
  src/control/MidiClockReceiver.cpp
  src/control/MidiClockReceiver.h
  src/control/MidiClockTransmitter.cpp
  src/control/MidiClockTransmitter.h
  src/control/MtcQuarterFrameDecoder.cpp
  src/control/MtcQuarterFrameDecoder.h
  src/control/MscCommandDecoder.cpp
  src/control/MscCommandDecoder.h
  src/control/MmcCommandDecoder.cpp
  src/control/MmcCommandDecoder.h
  src/control/MidiLoopGuard.cpp
  src/control/MidiLoopGuard.h
  src/platform/WindowsSleepGuard.cpp
  src/platform/WindowsSleepGuard.h
  src/control/PrimaryClockLossPolicy.h
  src/control/MidiSendParser.h
  src/media/MediaLibrary.cpp
  src/media/MediaLibrary.h
  src/media/MediaImporter.cpp
  src/media/MediaImporter.h
  src/media/PathSafety.cpp
  src/media/PathSafety.h
  src/media/MediaRelinker.cpp
  src/media/MediaRelinker.h
  src/sync/LtcRoundTrip.cpp
  src/sync/LtcRoundTrip.h
  src/plugins/PluginHostProbe.cpp
  src/plugins/PluginHostProbe.h
  src/plugins/DemoGainProcessor.cpp
  src/plugins/DemoGainProcessor.h
  src/plugins/BuiltinEffects.cpp
  src/plugins/BuiltinEffects.h
  # Frequalizer (BSD-3) — EQ drop-in com DSP + editor originais.
  third_party/Frequalizer/Source/FrequalizerProcessor.cpp
  third_party/Frequalizer/Source/FrequalizerProcessor.h
  third_party/Frequalizer/Source/FrequalizerEditor.cpp
  third_party/Frequalizer/Source/FrequalizerEditor.h
  third_party/Frequalizer/Source/Analyser.h
  third_party/Frequalizer/Source/SocialButtons.h
  src/plugins/vendor/FrequalizerHostDefs.h
  src/plugins/PluginHostController.cpp
  src/plugins/PluginHostController.h
  src/plugins/Vst3Processor.cpp
  src/plugins/Vst3Processor.h
  src/plugins/PluginCatalog.cpp
  src/plugins/PluginCatalog.h
  src/remote/RemoteHttpServer.cpp
  src/remote/RemoteHttpServer.h
  src/remote/RemoteControlApi.cpp
  src/remote/RemoteControlApi.h
  src/remote/RemoteFailoverSession.cpp
  src/remote/RemoteFailoverSession.h
  src/remote/RemoteFailoverTransport.cpp
  src/remote/RemoteFailoverTransport.h
  src/remote/QrCode.cpp
  src/remote/QrCode.h
  third_party/qrcodegen/qrcodegen.cpp
  third_party/qrcodegen/qrcodegen.hpp
)

# Medidores ff_meters (BSD-3) — Foleys Finest Audio (disponível para OSS futuros).
juce_add_module("${CMAKE_CURRENT_SOURCE_DIR}/third_party/ff_meters")

# Assets do Frequalizer (BSD-3) para o editor original.
juce_add_binary_data(CueDeckFrequalizerData NAMESPACE FFAudioData SOURCES
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/Frequalizer/Resources/FB-logo.png"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/Frequalizer/Resources/FF-text.png"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/Frequalizer/Resources/GitHub-logo.png"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/Frequalizer/Resources/In-logo.png"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/Frequalizer/Resources/Logo-FF.png"
)

target_include_directories(CueDeck PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
  ${CMAKE_CURRENT_SOURCE_DIR}/src/plugins/vendor
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/Frequalizer/Source
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/qrcodegen
  ${CMAKE_CURRENT_SOURCE_DIR}/third_party/ff_meters
)

# Force-include das macros JucePlugin_* nos fontes Frequalizer.
if(MSVC)
  set_source_files_properties(
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/Frequalizer/Source/FrequalizerProcessor.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/Frequalizer/Source/FrequalizerEditor.cpp"
    PROPERTIES COMPILE_OPTIONS "/FI\"${CMAKE_CURRENT_SOURCE_DIR}/src/plugins/vendor/FrequalizerHostDefs.h\""
  )
endif()

target_compile_definitions(CueDeck PRIVATE
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=1
  JUCE_ASIO=0
  JUCE_WASAPI=1
  JUCE_DIRECTSOUND=1
  JUCE_USE_FLAC=1
  JUCE_USE_OGGVORBIS=1
  JUCE_USE_MP3AUDIOFORMAT=1
  JUCE_PLUGINHOST_VST3=$<IF:$<BOOL:${CUEDECK_WITH_VST3}>,1,0>
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_MODAL_LOOPS_PERMITTED=1
  JUCE_DISPLAY_SPLASH_SCREEN=0
  JUCE_REPORT_APP_USAGE=0
  JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:CueDeck,JUCE_PRODUCT_NAME>"
  # Display SemVer completo (ex. 0.9.0+3). File/MSI usam PROJECT_VERSION (base).
  JUCE_APPLICATION_VERSION_STRING="${CUEDECK_VERSION_FULL}"
  CUEDECK_SOURCE_DIR="${CUEDECK_SOURCE_DIR_POSIX}"
  CUEDECK_WITH_VST3=$<IF:$<BOOL:${CUEDECK_WITH_VST3}>,1,0>
)

target_link_libraries(CueDeck PRIVATE
  CueDeckBrand
  CueDeckLocales
  CueDeckTestTones
  CueDeckRemoteUi
  CueDeckFrequalizerData
  ff_meters
  ebur128
  juce::juce_opengl
  juce::juce_gui_extra
  juce::juce_audio_utils
  juce::juce_audio_processors
  juce::juce_audio_formats
  juce::juce_audio_devices
  juce::juce_audio_basics
  juce::juce_dsp
  juce::juce_core
  juce::juce_data_structures
  juce::juce_events
  juce::juce_graphics
  juce::juce_gui_basics
)

# Headers públicos do libebur128 (FetchContent).
if(TARGET ebur128)
  target_include_directories(CueDeck PRIVATE
    "${libebur128_SOURCE_DIR}/ebur128")
endif()

# ZL Audio (AGPLv3): VST3 oficiais empacotados junto do EXE (DSP + editor originais).
# Binários: third_party/zl_bundled. Fonte AGPL: repositórios GitHub ZL-Audio (mesmas versões).
set(CUEDECK_ZL_BUNDLED_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/zl_bundled")
set(CUEDECK_ZL_PLUGIN_BUNDLES
  "ZL Equalizer 2.vst3"
  "ZL Compressor.vst3"
  "ZL Limiter.vst3"
)
foreach(_zl_bundle IN LISTS CUEDECK_ZL_PLUGIN_BUNDLES)
  if(NOT EXISTS "${CUEDECK_ZL_BUNDLED_DIR}/${_zl_bundle}")
    message(FATAL_ERROR
      "ZL bundle em falta (tem de estar no repositório): ${CUEDECK_ZL_BUNDLED_DIR}/${_zl_bundle}")
  endif()
endforeach()
add_custom_command(TARGET CueDeck POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:CueDeck>/plugins"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CUEDECK_ZL_BUNDLED_DIR}/ZL Equalizer 2.vst3"
    "$<TARGET_FILE_DIR:CueDeck>/plugins/ZL Equalizer 2.vst3"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CUEDECK_ZL_BUNDLED_DIR}/ZL Compressor.vst3"
    "$<TARGET_FILE_DIR:CueDeck>/plugins/ZL Compressor.vst3"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CUEDECK_ZL_BUNDLED_DIR}/ZL Limiter.vst3"
    "$<TARGET_FILE_DIR:CueDeck>/plugins/ZL Limiter.vst3"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/docs/CueDeck_Logo_Pads/ICO/CueDeck.ico"
    "$<TARGET_FILE_DIR:CueDeck>/CueDeck.ico"
  COMMENT "A copiar VST3 ZL Audio e CueDeck.ico para a pasta do EXE"
)

# Verificação de mojibake / BOM (PowerShell) antes do alvo principal.
if(CUEDECK_ENCODING_CHECK AND WIN32)
  add_custom_target(cuedeck_encoding_check
    COMMAND powershell -NoProfile -ExecutionPolicy Bypass
            -File "${CMAKE_SOURCE_DIR}/scripts/Test-CueDeckEncoding.ps1"
            -RepoRoot "${CMAKE_SOURCE_DIR}"
            -Quiet
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    COMMENT "Test-CueDeckEncoding: UTF-8 / mojibake"
    VERBATIM)
  add_dependencies(CueDeck cuedeck_encoding_check)
endif()

if(MSVC)
  # /utf-8 já aplicado globalmente acima; opções extra do EXE.
  target_compile_options(CueDeck PRIVATE /W4 /permissive- /Zc:__cplusplus)

  # Manifesto Win10/11 + DPI (substitui o manifesto por omissão do linker quando possível).
  set(CUEDECK_WIN_MANIFEST "${CMAKE_CURRENT_SOURCE_DIR}/packaging/windows/CueDeck.manifest")
  target_sources(CueDeck PRIVATE "${CUEDECK_WIN_MANIFEST}")
  set_source_files_properties("${CUEDECK_WIN_MANIFEST}" PROPERTIES VS_TOOL_OVERRIDE "Manifest")
  set_property(TARGET CueDeck PROPERTY VS_DPI_AWARE "PerMonitor")

  # PDB em Release para simbolicar mini-dumps de campo.
  target_compile_options(CueDeck PRIVATE $<$<CONFIG:Release>:/Zi>)
  target_link_options(CueDeck PRIVATE
    $<$<CONFIG:Release>:/DEBUG>
    $<$<CONFIG:Release>:/OPT:REF>
    $<$<CONFIG:Release>:/OPT:ICF>
    "/MANIFEST:EMBED"
    "/MANIFESTINPUT:${CUEDECK_WIN_MANIFEST}"
  )
endif()

enable_testing()

if(CUEDECK_BUILD_TESTS)
  add_executable(cuedeck_smoke_test tests/unit/smoke_main.cpp)
  add_test(NAME smoke_exit_code COMMAND cuedeck_smoke_test)

  add_executable(cuedeck_ltc_test
    tests/unit/ltc_roundtrip_test.cpp
    src/sync/LtcRoundTrip.cpp
  )
  target_include_directories(cuedeck_ltc_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  add_test(NAME ltc_roundtrip COMMAND cuedeck_ltc_test)

  add_executable(cuedeck_ltc_rates_test
    tests/unit/ltc_rates_test.cpp
    src/sync/LtcRoundTrip.cpp
  )
  target_include_directories(cuedeck_ltc_rates_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  add_test(NAME ltc_rates COMMAND cuedeck_ltc_rates_test)

  juce_add_console_app(cuedeck_midi_router_test PRODUCT_NAME "cuedeck_midi_router_test")
  target_sources(cuedeck_midi_router_test PRIVATE
    tests/unit/midi_router_test.cpp
    src/control/MidiCommandRouter.cpp
    src/persistence/ProjectStore.cpp
    src/persistence/UiWindowStateStore.cpp
    src/app/AppPaths.cpp
    src/audio/AudioEditModel.cpp
  )
  target_include_directories(cuedeck_midi_router_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_midi_router_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_midi_router_test PRIVATE
    juce::juce_audio_basics
    juce::juce_core
    juce::juce_events
    juce::juce_graphics
  )
  add_test(NAME midi_router COMMAND cuedeck_midi_router_test)

  juce_add_console_app(cuedeck_midi_clock_test PRODUCT_NAME "cuedeck_midi_clock_test")
  target_sources(cuedeck_midi_clock_test PRIVATE
    tests/unit/midi_clock_test.cpp
    src/control/MidiClockReceiver.cpp
  )
  target_include_directories(cuedeck_midi_clock_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_midi_clock_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_midi_clock_test PRIVATE
    juce::juce_audio_basics
    juce::juce_core
    juce::juce_events
  )
  add_test(NAME midi_clock COMMAND cuedeck_midi_clock_test)

  juce_add_console_app(cuedeck_midi_clock_out_test PRODUCT_NAME "cuedeck_midi_clock_out_test")
  target_sources(cuedeck_midi_clock_out_test PRIVATE
    tests/unit/midi_clock_out_test.cpp
    src/control/MidiClockTransmitter.cpp
  )
  target_include_directories(cuedeck_midi_clock_out_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_midi_clock_out_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_midi_clock_out_test PRIVATE
    juce::juce_audio_basics
    juce::juce_core
    juce::juce_events
  )
  add_test(NAME midi_clock_out COMMAND cuedeck_midi_clock_out_test)

  juce_add_console_app(cuedeck_mtc_test PRODUCT_NAME "cuedeck_mtc_test")
  target_sources(cuedeck_mtc_test PRIVATE
    tests/unit/mtc_quarter_frame_test.cpp
    src/control/MtcQuarterFrameDecoder.cpp
  )
  target_include_directories(cuedeck_mtc_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_mtc_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_mtc_test PRIVATE
    juce::juce_audio_basics
    juce::juce_core
    juce::juce_events
  )
  add_test(NAME mtc_quarter_frame COMMAND cuedeck_mtc_test)

  add_executable(cuedeck_midi_loop_guard_test
    tests/unit/midi_loop_guard_test.cpp
    src/control/MidiLoopGuard.cpp
  )
  target_include_directories(cuedeck_midi_loop_guard_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(cuedeck_midi_loop_guard_test PRIVATE
    juce::juce_audio_basics
    juce::juce_core
  )
  add_test(NAME midi_loop_guard COMMAND cuedeck_midi_loop_guard_test)

  juce_add_console_app(cuedeck_scheduler_test PRODUCT_NAME "cuedeck_scheduler_test")
  target_sources(cuedeck_scheduler_test PRIVATE
    tests/unit/scheduler_test.cpp
    src/cues/CueScheduler.cpp
    src/persistence/ProjectStore.cpp
    src/persistence/UiWindowStateStore.cpp
    src/app/AppPaths.cpp
    src/audio/AudioEditModel.cpp
  )
  target_include_directories(cuedeck_scheduler_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_scheduler_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_scheduler_test PRIVATE
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
  )
  add_test(NAME scheduler_go COMMAND cuedeck_scheduler_test)

  juce_add_console_app(cuedeck_scheduler_standby_test PRODUCT_NAME "cuedeck_scheduler_standby_test")
  target_sources(cuedeck_scheduler_standby_test PRIVATE
    tests/unit/scheduler_standby_test.cpp
    src/cues/CueScheduler.cpp
    src/persistence/ProjectStore.cpp
    src/persistence/UiWindowStateStore.cpp
    src/app/AppPaths.cpp
    src/audio/AudioEditModel.cpp
  )
  target_include_directories(cuedeck_scheduler_standby_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_scheduler_standby_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_scheduler_standby_test PRIVATE
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
  )
  add_test(NAME scheduler_standby COMMAND cuedeck_scheduler_standby_test)

  juce_add_console_app(cuedeck_scheduler_group_test PRODUCT_NAME "cuedeck_scheduler_group_test")
  target_sources(cuedeck_scheduler_group_test PRIVATE
    tests/unit/scheduler_group_test.cpp
    src/cues/CueScheduler.cpp
    src/persistence/ProjectStore.cpp
    src/persistence/UiWindowStateStore.cpp
    src/app/AppPaths.cpp
    src/audio/AudioEditModel.cpp
  )
  target_include_directories(cuedeck_scheduler_group_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_scheduler_group_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_scheduler_group_test PRIVATE
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
  )
  add_test(NAME scheduler_group COMMAND cuedeck_scheduler_group_test)

  juce_add_console_app(cuedeck_scheduler_wait_test PRODUCT_NAME "cuedeck_scheduler_wait_test")
  target_sources(cuedeck_scheduler_wait_test PRIVATE
    tests/unit/scheduler_wait_test.cpp
    src/cues/CueScheduler.cpp
    src/persistence/ProjectStore.cpp
    src/persistence/UiWindowStateStore.cpp
    src/app/AppPaths.cpp
    src/audio/AudioEditModel.cpp
  )
  target_include_directories(cuedeck_scheduler_wait_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_scheduler_wait_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_scheduler_wait_test PRIVATE
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
  )
  add_test(NAME scheduler_wait COMMAND cuedeck_scheduler_wait_test)

  juce_add_console_app(cuedeck_scheduler_playlist_test PRODUCT_NAME "cuedeck_scheduler_playlist_test")
  target_sources(cuedeck_scheduler_playlist_test PRIVATE
    tests/unit/scheduler_playlist_test.cpp
    src/cues/CueScheduler.cpp
    src/persistence/ProjectStore.cpp
    src/persistence/UiWindowStateStore.cpp
    src/app/AppPaths.cpp
    src/audio/AudioEditModel.cpp
  )
  target_include_directories(cuedeck_scheduler_playlist_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_scheduler_playlist_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_scheduler_playlist_test PRIVATE
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
  )
  add_test(NAME scheduler_playlist COMMAND cuedeck_scheduler_playlist_test)

  add_executable(cuedeck_devices_test
    tests/unit/devices_test.cpp
    src/devices/DeviceEndpointRegistry.cpp
  )
  target_include_directories(cuedeck_devices_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  add_test(NAME devices_no_silent_fallback COMMAND cuedeck_devices_test)

  add_executable(cuedeck_vst_probe_test
    tests/unit/vst_probe_test.cpp
    src/plugins/PluginHostProbe.cpp
  )
  target_include_directories(cuedeck_vst_probe_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_vst_probe_test PRIVATE CUEDECK_WITH_VST3=0 JUCE_PLUGINHOST_VST3=0)
  add_test(NAME vst3_probe_honest COMMAND cuedeck_vst_probe_test)

  juce_add_console_app(cuedeck_plugin_chain_test PRODUCT_NAME "cuedeck_plugin_chain_test")
  target_sources(cuedeck_plugin_chain_test PRIVATE
    tests/unit/plugin_chain_bypass_test.cpp
    src/audio/PluginChain.cpp
    src/plugins/Vst3Processor.cpp
    src/plugins/BuiltinEffects.cpp
    src/diagnostics/DebugTrace.cpp
    src/app/AppPaths.cpp
    third_party/Frequalizer/Source/FrequalizerProcessor.cpp
    third_party/Frequalizer/Source/FrequalizerEditor.cpp
  )
  target_include_directories(cuedeck_plugin_chain_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/Frequalizer/Source
  )
  target_compile_definitions(cuedeck_plugin_chain_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_PLUGINHOST_VST3=0
    CUEDECK_WITH_VST3=0
  )
  target_link_libraries(cuedeck_plugin_chain_test PRIVATE
    juce::juce_audio_processors
    juce::juce_audio_basics
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_opengl
    juce::juce_core
    juce::juce_events
    juce::juce_data_structures
    juce::juce_graphics
    juce::juce_gui_basics
    CueDeckFrequalizerData
  )
  add_test(NAME plugin_chain_bypass COMMAND cuedeck_plugin_chain_test)
  if(MSVC)
    target_compile_options(cuedeck_plugin_chain_test PRIVATE /utf-8)
  endif()

  add_executable(cuedeck_fade_test tests/unit/fade_stop_test.cpp)
  add_test(NAME fade_stop_math COMMAND cuedeck_fade_test)

  add_executable(cuedeck_voice_pool_test tests/unit/voice_pool_limit_test.cpp)
  add_test(NAME voice_pool_limit COMMAND cuedeck_voice_pool_test)

  add_executable(cuedeck_asrc_occupancy_test
    tests/unit/asrc_occupancy_test.cpp
    src/audio/AsrcOccupancyController.cpp
  )
  target_include_directories(cuedeck_asrc_occupancy_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  add_test(NAME asrc_occupancy COMMAND cuedeck_asrc_occupancy_test)

  add_executable(cuedeck_asrc_linear_test
    tests/unit/asrc_linear_test.cpp
    src/audio/AsrcLinearResampler.cpp
  )
  target_include_directories(cuedeck_asrc_linear_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  add_test(NAME asrc_linear COMMAND cuedeck_asrc_linear_test)

  juce_add_console_app(cuedeck_clock_loss_test PRODUCT_NAME "cuedeck_clock_loss_test")
  target_sources(cuedeck_clock_loss_test PRIVATE tests/unit/primary_clock_loss_test.cpp)
  target_include_directories(cuedeck_clock_loss_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_clock_loss_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_clock_loss_test PRIVATE
    juce::juce_core
  )
  add_test(NAME primary_clock_loss COMMAND cuedeck_clock_loss_test)

  juce_add_console_app(cuedeck_msc_test PRODUCT_NAME "cuedeck_msc_test")
  target_sources(cuedeck_msc_test PRIVATE
    tests/unit/msc_decoder_test.cpp
    src/control/MscCommandDecoder.cpp
  )
  target_include_directories(cuedeck_msc_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_msc_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_msc_test PRIVATE
    juce::juce_audio_basics
    juce::juce_core
  )
  add_test(NAME msc_decoder COMMAND cuedeck_msc_test)

  juce_add_console_app(cuedeck_mmc_test PRODUCT_NAME "cuedeck_mmc_test")
  target_sources(cuedeck_mmc_test PRIVATE
    tests/unit/mmc_decoder_test.cpp
    src/control/MmcCommandDecoder.cpp
  )
  target_include_directories(cuedeck_mmc_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_mmc_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_mmc_test PRIVATE
    juce::juce_audio_basics
    juce::juce_core
  )
  add_test(NAME mmc_decoder COMMAND cuedeck_mmc_test)

  juce_add_console_app(cuedeck_recent_test PRODUCT_NAME "cuedeck_recent_test")
  target_sources(cuedeck_recent_test PRIVATE
    tests/unit/recent_projects_test.cpp
    src/persistence/RecentProjectsStore.cpp
    src/app/AppPaths.cpp
  )
  target_include_directories(cuedeck_recent_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_recent_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_recent_test PRIVATE
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
  )
  add_test(NAME recent_projects COMMAND cuedeck_recent_test)

  juce_add_console_app(cuedeck_diag_test PRODUCT_NAME "cuedeck_diag_test")
  target_sources(cuedeck_diag_test PRIVATE
    tests/unit/diagnostic_export_test.cpp
    src/diagnostics/DiagnosticExport.cpp
  )
  target_include_directories(cuedeck_diag_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_diag_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_diag_test PRIVATE
    juce::juce_core
  )
  add_test(NAME diagnostic_export COMMAND cuedeck_diag_test)



  add_executable(cuedeck_path_safety_test
    tests/unit/path_safety_test.cpp
    src/media/PathSafety.cpp
  )
  target_include_directories(cuedeck_path_safety_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(cuedeck_path_safety_test PRIVATE juce::juce_core)
  add_test(NAME path_safety COMMAND cuedeck_path_safety_test)

  juce_add_console_app(cuedeck_keybindings_test PRODUCT_NAME "cuedeck_keybindings_test")
  target_sources(cuedeck_keybindings_test PRIVATE
    tests/unit/keybindings_test.cpp
    src/control/ActionCatalog.cpp
    src/control/KeyBindingStore.cpp
    src/app/AppPaths.cpp
  )
  target_include_directories(cuedeck_keybindings_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_keybindings_test PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_keybindings_test PRIVATE
    juce::juce_gui_basics
    juce::juce_core
  )
  add_test(NAME keybindings COMMAND cuedeck_keybindings_test)
  if(MSVC)
    target_compile_options(cuedeck_keybindings_test PRIVATE /utf-8)
  endif()

  add_executable(cuedeck_go_crossfade_test tests/unit/go_crossfade_test.cpp)
  target_include_directories(cuedeck_go_crossfade_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  add_test(NAME go_crossfade COMMAND cuedeck_go_crossfade_test)
  if(MSVC)
    target_compile_options(cuedeck_go_crossfade_test PRIVATE /utf-8)
  endif()

  add_executable(cuedeck_project_undo_stack_test
    tests/unit/project_undo_stack_test.cpp
    src/persistence/ProjectUndoStack.cpp
    src/audio/AudioEditModel.cpp
  )
  target_include_directories(cuedeck_project_undo_stack_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(cuedeck_project_undo_stack_test PRIVATE juce::juce_core)
  add_test(NAME project_undo_stack COMMAND cuedeck_project_undo_stack_test)
  if(MSVC)
    target_compile_options(cuedeck_project_undo_stack_test PRIVATE /utf-8)
  endif()

  add_executable(cuedeck_live_loudness_meter_test
    tests/unit/live_loudness_meter_test.cpp
    src/audio/LiveLoudnessMeter.cpp
  )
  target_include_directories(cuedeck_live_loudness_meter_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(cuedeck_live_loudness_meter_test PRIVATE juce::juce_audio_basics juce::juce_core)
  add_test(NAME live_loudness_meter COMMAND cuedeck_live_loudness_meter_test)
  if(MSVC)
    target_compile_options(cuedeck_live_loudness_meter_test PRIVATE /utf-8)
  endif()

  add_executable(cuedeck_show_counters_test tests/unit/show_counters_test.cpp)
  target_include_directories(cuedeck_show_counters_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(cuedeck_show_counters_test PRIVATE juce::juce_core)
  add_test(NAME show_counters COMMAND cuedeck_show_counters_test)
  if(MSVC)
    target_compile_options(cuedeck_show_counters_test PRIVATE /utf-8)
  endif()

  juce_add_console_app(cuedeck_audio_prefetch_test PRODUCT_NAME "cuedeck_audio_prefetch_test")
  target_sources(cuedeck_audio_prefetch_test PRIVATE
    tests/unit/audio_prefetch_test.cpp
    src/audio/AudioPrefetchService.cpp
    src/audio/AudioEditModel.cpp
    src/media/MediaLibrary.cpp
    src/media/PathSafety.cpp
    src/app/AppPaths.cpp
  )
  target_include_directories(cuedeck_audio_prefetch_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_audio_prefetch_test PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    CUEDECK_SOURCE_DIR="${CUEDECK_SOURCE_DIR_POSIX}"
  )
  target_link_libraries(cuedeck_audio_prefetch_test PRIVATE
    juce::juce_audio_formats
    juce::juce_audio_basics
    juce::juce_core
  )
  add_test(NAME audio_prefetch COMMAND cuedeck_audio_prefetch_test)
  if(MSVC)
    target_compile_options(cuedeck_audio_prefetch_test PRIVATE /utf-8)
  endif()

  # Contrato IN/OUT + TimeFormat (décimos) — evita regressão «toca até ao EOF».
  add_executable(cuedeck_play_region_limits_test tests/unit/play_region_limits_test.cpp)
  target_include_directories(cuedeck_play_region_limits_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(cuedeck_play_region_limits_test PRIVATE juce::juce_core)
  add_test(NAME play_region_limits COMMAND cuedeck_play_region_limits_test)
  if(MSVC)
    target_compile_options(cuedeck_play_region_limits_test PRIVATE /utf-8)
  endif()

  # Entrada TIME: atraso 0 ≡ Continue (política do dispatcher).
  add_executable(cuedeck_cue_entry_time_test tests/unit/cue_entry_time_test.cpp)
  target_include_directories(cuedeck_cue_entry_time_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(cuedeck_cue_entry_time_test PRIVATE juce::juce_core)
  add_test(NAME cue_entry_time COMMAND cuedeck_cue_entry_time_test)
  if(MSVC)
    target_compile_options(cuedeck_cue_entry_time_test PRIVATE /utf-8)
  endif()

  juce_add_console_app(cuedeck_scheduler_eligible_test PRODUCT_NAME "cuedeck_scheduler_eligible_test")
  target_sources(cuedeck_scheduler_eligible_test PRIVATE
    tests/unit/scheduler_eligible_test.cpp
    src/cues/CueScheduler.cpp
  )
  target_include_directories(cuedeck_scheduler_eligible_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_scheduler_eligible_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_scheduler_eligible_test PRIVATE
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
  )
  add_test(NAME scheduler_eligible COMMAND cuedeck_scheduler_eligible_test)
  if(MSVC)
    target_compile_options(cuedeck_scheduler_eligible_test PRIVATE /utf-8)
  endif()

  add_executable(cuedeck_audio_edit_ops_test
    tests/unit/audio_edit_ops_test.cpp
    src/audio/AudioEditModel.cpp
  )
  target_include_directories(cuedeck_audio_edit_ops_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(cuedeck_audio_edit_ops_test PRIVATE juce::juce_core)
  add_test(NAME audio_edit_ops COMMAND cuedeck_audio_edit_ops_test)
  if(MSVC)
    target_compile_options(cuedeck_audio_edit_ops_test PRIVATE /utf-8)
  endif()

  add_executable(cuedeck_failover_event_test
    tests/unit/failover_event_test.cpp
    src/remote/RemoteFailoverSession.cpp
  )
  target_include_directories(cuedeck_failover_event_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(cuedeck_failover_event_test PRIVATE
    juce::juce_core
    juce::juce_data_structures
  )
  add_test(NAME failover_event COMMAND cuedeck_failover_event_test)
  if(MSVC)
    target_compile_options(cuedeck_failover_event_test PRIVATE /utf-8)
  endif()

  juce_add_console_app(cuedeck_relink_test PRODUCT_NAME "cuedeck_relink_test")
  target_sources(cuedeck_relink_test PRIVATE
    tests/unit/media_relinker_test.cpp
    src/media/MediaRelinker.cpp
    src/media/PathSafety.cpp
    src/media/MediaLibrary.cpp
    src/persistence/ProjectStore.cpp
    src/persistence/UiWindowStateStore.cpp
    src/app/AppPaths.cpp
    src/audio/AudioEditModel.cpp
  )
  target_include_directories(cuedeck_relink_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_relink_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    CUEDECK_SOURCE_DIR="${CUEDECK_SOURCE_DIR_POSIX}"
  )
  target_link_libraries(cuedeck_relink_test PRIVATE
    juce::juce_audio_formats
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
  )
  add_test(NAME media_relinker COMMAND cuedeck_relink_test)

  juce_add_console_app(cuedeck_midi_send_test PRODUCT_NAME "cuedeck_midi_send_test")
  target_sources(cuedeck_midi_send_test PRIVATE tests/unit/midi_send_cue_test.cpp)
  target_include_directories(cuedeck_midi_send_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_midi_send_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_midi_send_test PRIVATE
    juce::juce_audio_basics
    juce::juce_core
  )
  add_test(NAME midi_send_cue COMMAND cuedeck_midi_send_test)

  juce_add_console_app(cuedeck_timecode_cue_test PRODUCT_NAME "cuedeck_timecode_cue_test")
  target_sources(cuedeck_timecode_cue_test PRIVATE tests/unit/timecode_cue_test.cpp)
  target_include_directories(cuedeck_timecode_cue_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_timecode_cue_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_timecode_cue_test PRIVATE juce::juce_core)
  add_test(NAME timecode_cue COMMAND cuedeck_timecode_cue_test)

  add_executable(cuedeck_timecode_clock_test
    tests/unit/timecode_clock_test.cpp
    src/control/TimecodeClock.cpp
    src/sync/LtcRoundTrip.cpp
  )
  target_include_directories(cuedeck_timecode_clock_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  add_test(NAME timecode_clock COMMAND cuedeck_timecode_clock_test)

  juce_add_console_app(cuedeck_snapshot_test PRODUCT_NAME "cuedeck_snapshot_test")
  target_sources(cuedeck_snapshot_test PRIVATE
    tests/unit/snapshot_recall_test.cpp
    src/persistence/ProjectStore.cpp
    src/persistence/UiWindowStateStore.cpp
    src/app/AppPaths.cpp
    src/audio/AudioEditModel.cpp
  )
  target_include_directories(cuedeck_snapshot_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_snapshot_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_snapshot_test PRIVATE
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
  )
  add_test(NAME snapshot_recall COMMAND cuedeck_snapshot_test)

  juce_add_console_app(cuedeck_qr_code_test PRODUCT_NAME "cuedeck_qr_code_test")
  target_sources(cuedeck_qr_code_test PRIVATE
    tests/unit/qr_code_test.cpp
    src/remote/QrCode.cpp
    third_party/qrcodegen/qrcodegen.cpp
  )
  target_include_directories(cuedeck_qr_code_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/qrcodegen
  )
  target_compile_definitions(cuedeck_qr_code_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_qr_code_test PRIVATE
    juce::juce_core
    juce::juce_events
    juce::juce_graphics
  )
  add_test(NAME qr_code COMMAND cuedeck_qr_code_test)
  if(MSVC)
    target_compile_options(cuedeck_qr_code_test PRIVATE /utf-8)
  endif()

  juce_add_console_app(cuedeck_ui_refresh_guard_test PRODUCT_NAME "cuedeck_ui_refresh_guard_test")
  target_sources(cuedeck_ui_refresh_guard_test PRIVATE
    tests/unit/ui_refresh_guard_test.cpp
  )
  target_include_directories(cuedeck_ui_refresh_guard_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
  )
  target_compile_definitions(cuedeck_ui_refresh_guard_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_ui_refresh_guard_test PRIVATE
    juce::juce_gui_basics
    juce::juce_events
    juce::juce_core
    juce::juce_graphics
    juce::juce_data_structures
  )
  add_test(NAME ui_refresh_guard COMMAND cuedeck_ui_refresh_guard_test)
  if(MSVC)
    target_compile_options(cuedeck_ui_refresh_guard_test PRIVATE /utf-8)
  endif()

  juce_add_console_app(cuedeck_remote_token_test PRODUCT_NAME "cuedeck_remote_token_test")
  target_sources(cuedeck_remote_token_test PRIVATE
    tests/unit/remote_token_test.cpp
    src/remote/RemoteControlApi.cpp
  )
  target_include_directories(cuedeck_remote_token_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
  )
  target_compile_definitions(cuedeck_remote_token_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_remote_token_test PRIVATE
    CueDeckRemoteUi
    juce::juce_core
    juce::juce_events
    juce::juce_data_structures
  )
  add_test(NAME remote_token COMMAND cuedeck_remote_token_test)
  if(MSVC)
    target_compile_options(cuedeck_remote_token_test PRIVATE /utf-8)
  endif()

  juce_add_console_app(cuedeck_project_test PRODUCT_NAME "cuedeck_project_test")
  target_sources(cuedeck_project_test PRIVATE
    tests/unit/project_roundtrip_test.cpp
    src/persistence/ProjectStore.cpp
    src/persistence/UiWindowStateStore.cpp
    src/app/AppPaths.cpp
    src/audio/AudioEditModel.cpp
  )
  target_include_directories(cuedeck_project_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_project_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
  )
  target_link_libraries(cuedeck_project_test PRIVATE
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
  )
  add_test(NAME project_roundtrip COMMAND cuedeck_project_test)

  juce_add_console_app(cuedeck_audio_offline_test PRODUCT_NAME "cuedeck_audio_offline_test")
  target_sources(cuedeck_audio_offline_test PRIVATE
    tests/audio/offline_render_test.cpp
    src/audio/OfflineRenderer.cpp
  )
  target_include_directories(cuedeck_audio_offline_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_compile_definitions(cuedeck_audio_offline_test PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    CUEDECK_SOURCE_DIR="${CUEDECK_SOURCE_DIR_POSIX}"
  )
  target_link_libraries(cuedeck_audio_offline_test PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_formats
    juce::juce_core
    juce::juce_events
    juce::juce_data_structures
  )
  add_test(NAME offline_render COMMAND cuedeck_audio_offline_test)

  add_test(NAME app_smoke COMMAND $<TARGET_FILE:CueDeck> --smoke)
  juce_add_console_app(cuedeck_output_routing_test PRODUCT_NAME "cuedeck_output_routing_test")
  target_sources(cuedeck_output_routing_test PRIVATE
    tests/audio/output_routing_test.cpp
    tests/audio/vst3_output_chain_test.cpp
    tests/ui/cue_interaction_test.cpp
    tests/ui/pads_inspector_test.cpp
    tests/ui/main_component_test.cpp
    src/ui/SideNav.cpp
    src/ui/views/CuesView.cpp
    src/ui/views/CueInspector.cpp
    src/ui/views/WaveformRegionWindow.cpp
    src/ui/views/PadsView.cpp
    src/cues/PadBank.cpp
    src/audio/AudioEngine.cpp
    src/audio/LiveLoudnessMeter.cpp
    src/audio/TestToneGenerator.cpp
    src/audio/DeviceSlotEndpoint.cpp
    src/audio/PluginChain.cpp
    src/plugins/Vst3Processor.cpp
    src/plugins/BuiltinEffects.cpp
    src/diagnostics/DebugTrace.cpp
    src/app/AppPaths.cpp
    src/app/Localization.cpp
    src/media/MediaImporter.cpp
    src/audio/AsrcOccupancyController.cpp
    src/audio/AsrcLinearResampler.cpp
    src/audio/MasterRecorder.cpp
    src/audio/OfflineRenderer.cpp
    src/control/CommandDispatcher.cpp
    src/cues/CueScheduler.cpp
    src/persistence/ProjectStore.cpp
    src/persistence/UiWindowStateStore.cpp
    src/app/AppPaths.cpp
    src/audio/AudioEditModel.cpp
    src/media/MediaLibrary.cpp
    src/media/PathSafety.cpp
    src/sync/LtcRoundTrip.cpp
    third_party/Frequalizer/Source/FrequalizerProcessor.cpp
    third_party/Frequalizer/Source/FrequalizerEditor.cpp
  )
  target_include_directories(cuedeck_output_routing_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/Frequalizer/Source
  )
  target_compile_definitions(cuedeck_output_routing_test PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_ASIO=0
    JUCE_PLUGINHOST_VST3=$<IF:$<BOOL:${CUEDECK_WITH_VST3}>,1,0>
    CUEDECK_WITH_VST3=$<IF:$<BOOL:${CUEDECK_WITH_VST3}>,1,0>
    CUEDECK_SOURCE_DIR="${CUEDECK_SOURCE_DIR_POSIX}"
  )
  target_link_libraries(cuedeck_output_routing_test PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_opengl
    juce::juce_gui_extra
    CueDeckFrequalizerData
    CueDeckLocales
    CueDeckTestTones
  )
  add_test(NAME output_routing COMMAND cuedeck_output_routing_test)
  add_test(NAME cue_interaction COMMAND cuedeck_output_routing_test --ui)
  add_test(NAME pads_inspector COMMAND cuedeck_output_routing_test --pads)
  add_test(NAME main_component_check COMMAND cuedeck_output_routing_test --maincomp)
  add_test(NAME vst3_output_chain COMMAND cuedeck_output_routing_test --vst3)
  set_tests_properties(vst3_output_chain PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
  if(MSVC)
    target_compile_options(cuedeck_output_routing_test PRIVATE /utf-8)
  endif()
  set_tests_properties(app_smoke PROPERTIES TIMEOUT 180)

  # scheduler_test links JUCE String via ProjectStore — use console app instead if link fails
endif()
