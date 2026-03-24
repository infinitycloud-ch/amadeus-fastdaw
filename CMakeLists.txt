cmake_minimum_required(VERSION 3.22)
project(FastDAW VERSION 0.10.0)

# C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add JUCE subdirectory (assumes JUCE is in a 'JUCE' subfolder)
# If JUCE is not present, download it:
# git clone https://github.com/juce-framework/JUCE.git --branch 7.0.12 --depth 1
add_subdirectory(JUCE)

# Define our application
juce_add_gui_app(FastDAW
    PRODUCT_NAME "FastDAW"
    COMPANY_NAME "FastDAW"
    VERSION "0.10.0"
    BUNDLE_ID "com.fastdaw.dev.FastDAW"
    # File Association: Use custom Info.plist for .fdaw file handling
    PLIST_TO_MERGE "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Info.plist"
)

# Generate JuceHeader.h for compatibility
juce_generate_juce_header(FastDAW)

# SPRINT 28: Embed Resources (Fonts) directly into binary for reliability
juce_add_binary_data(FastDAWAssets
    SOURCES
        Resources/Fonts/Bravura.otf
)

# Source files (Sprint 10: Piano Roll Live)
target_sources(FastDAW PRIVATE
    # Main entry point
    Source/Main.cpp

    # UI (DUPONT2)
    Source/UI/MainWindow.h
    Source/UI/MainWindow.cpp
    Source/UI/Theme.h
    Source/UI/Theme.cpp
    Source/UI/ThemeManager.h
    Source/UI/ThemeManager.cpp

    # Sprint 9: Piano Roll Components
    Source/UI/PianoRollComponent.h
    Source/UI/PianoRollComponent.cpp
    Source/UI/PianoRollStaffRenderer.h
    Source/UI/PianoRollStaffRenderer.cpp
    Source/UI/PianoRollNotesRenderer.h
    Source/UI/PianoRollNotesRenderer.cpp

    # Sprint 5/6: Mixer Components (MixerView disabled Sprint 16, replaced by TrackGridView)
    # Source/UI/MixerView.h
    # Source/UI/MixerView.cpp
    Source/UI/TrackGridView.h
    Source/UI/TrackGridView.cpp
    Source/UI/TrackStrip.h
    Source/UI/TrackStrip.cpp
    Source/UI/FXSlot.h
    Source/UI/FXSlot.cpp
    Source/UI/PluginWindow.h
    Source/UI/PluginWindow.cpp
    Source/UI/PluginBrowser.h
    Source/UI/PluginBrowser.cpp
    Source/UI/VUMeterComponent.h
    Source/UI/VUMeterComponent.cpp

    # Sprint 11: Piano Roll Components
    Source/UI/PlayheadRenderer.h
    Source/UI/PlayheadRenderer.cpp
    Source/UI/TransportBar.h
    Source/UI/TransportBar.cpp

    # Sprint 12: Loop & Grid Components
    Source/UI/PianoRollRuler.h
    Source/UI/PianoRollRuler.cpp
    Source/UI/GridRenderer.h
    Source/UI/GridRenderer.cpp
    Source/UI/LoopControlsBar.h
    Source/UI/LoopControlsBar.cpp

    # Sprint 15: Loop Cells
    Source/UI/LoopCellView.h
    Source/UI/LoopCellView.cpp
    Source/UI/LoopCellsPanel.h
    Source/UI/LoopCellsPanel.cpp

    # Sprint 16: Track Panel + Mixer (TrackGridView already in Sprint 5/6)
    Source/UI/TrackPanel.h
    Source/UI/TrackPanel.cpp
    Source/UI/TrackMixerView.h
    Source/UI/TrackMixerView.cpp

    # Sprint 20: Theme System
    Source/UI/ThemeManager.h
    Source/UI/ThemeManager.cpp
    
    # Sprint 42: Audio Settings (Replaces raw AudioDeviceSelector)
    Source/UI/AudioSettingsPanel.h
    Source/UI/AudioSettingsPanel.cpp

    # Sprint 6: Sidebar Panels
    Source/UI/AudioDevicePanel.h
    Source/UI/AudioDevicePanel.cpp
    Source/UI/LoopPanel.h
    Source/UI/LoopPanel.cpp
    Source/UI/MasterSection.h
    Source/UI/MasterSection.cpp

    # Sprint 51: Large Tempo Display (Cyberpunk style)
    Source/UI/TempoCircle.h
    Source/UI/TempoCircle.cpp

    # Backend Audio Engine (DUPONT1 - Sprint 6+)
    Source/AudioEngine/AudioEngine.h
    Source/AudioEngine/AudioEngine.cpp
    Source/AudioEngine/AudioEngineListener.h  # B20
    Source/AudioEngine/Mixer.h
    Source/AudioEngine/Mixer.cpp
    Source/AudioEngine/TrackEngine.h
    Source/AudioEngine/TrackEngine.cpp
    Source/AudioEngine/MidiRouter.h
    Source/AudioEngine/MidiRouter.cpp
    Source/AudioEngine/MidiTimeline.h
    Source/AudioEngine/MidiTimeline.cpp
    Source/AudioEngine/FXChain.h
    Source/AudioEngine/FXChain.cpp
    Source/AudioEngine/MasterBus.h
    Source/AudioEngine/MasterBus.cpp
    Source/AudioEngine/MasterRecorder.h
    Source/AudioEngine/MasterRecorder.cpp
    Source/AudioEngine/PluginScanner.h
    Source/AudioEngine/PluginScanner.cpp
    Source/AudioEngine/LoopCellManager.h
    Source/AudioEngine/LoopCellManager.cpp

    # Sprint H: Scene Tags & Launch
    Source/AudioEngine/SceneManager.h
    Source/AudioEngine/SceneManager.cpp

    # Sprint Save: Project Save/Load/Templates
    Source/AudioEngine/ProjectManager.h
    Source/AudioEngine/ProjectManager.cpp

    # Sprint 17: Parallel Mixer Architecture
    Source/AudioEngine/MixerSumNode.h
    Source/AudioEngine/MixerSumNode.cpp
    Source/AudioEngine/MeteringProcessor.h
    Source/AudioEngine/MeteringProcessor.cpp

    # Sprint F-bis: Loop Database + Export MIDI
    Source/AudioEngine/LoopDatabase.h
    Source/AudioEngine/LoopDatabase.cpp

    # Sprint 23: GoldenGraph Volume Control
    Source/AudioEngine/GainProcessor.h
    Source/AudioEngine/GainProcessor.cpp

    # Sprint 18: Track Processing
    Source/AudioEngine/TrackProcessor.h
    Source/AudioEngine/TrackProcessor.cpp
    
    # Sprint 42: Audio Pitch Detection
    Source/AudioEngine/PitchDetector.h
    Source/AudioEngine/PitchDetector.cpp

    # Sprint 47: HostPlayHead for VST tempo sync
    Source/AudioEngine/HostPlayHead.h
    Source/AudioEngine/HostPlayHead.cpp

    # Sprint 50: Smart Export (AI-powered metadata generation)
    Source/AudioEngine/SmartExportService.h
    Source/AudioEngine/SmartExportService.cpp
    Source/UI/ExportDashboard.h
    Source/UI/ExportDashboard.cpp
    Source/UI/ExportsLibraryDashboard.h
    Source/UI/ExportsLibraryDashboard.cpp

    # Sprint 56: Mastering Dashboard (Ozone 11 integration)
    Source/UI/MasteringDashboard.h
    Source/UI/MasteringDashboard.cpp

    # Sprint 57: Unified Mastering Dashboard (Exports Library + Ozone combined)
    Source/UI/UnifiedMasteringDashboard.h
    Source/UI/UnifiedMasteringDashboard.cpp

    # Sprint 16: State Management
    Source/Core/StateManager.h
    Source/Core/StateManager.cpp

    # Sprint 17: Core Components
    Source/Core/ThreadSafeParams.h
    Source/Core/ThreadSafeParams.cpp

    # Legacy Sprint 1 files (kept for reference)
    Source/AudioEngine/AudioEngineCore.h
    Source/AudioEngine/AudioEngineCore.cpp
    Source/AudioEngine/Track.h
    Source/AudioEngine/Track.cpp
    Source/AudioEngine/SimpleOscillator.h
    Source/AudioEngine/SimpleOscillator.cpp
    Source/AudioEngine/Exporter.h
    Source/AudioEngine/Exporter.cpp
)

# Include directories
target_include_directories(FastDAW PRIVATE Source)

# Preprocessor definitions
target_compile_definitions(FastDAW PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_AU=1
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:FastDAW,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:FastDAW,JUCE_VERSION>"
)

# Link required JUCE modules
target_link_libraries(FastDAW PRIVATE
    FastDAWAssets   # Embedded fonts/images
    juce::juce_gui_basics
    juce::juce_gui_extra
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_processors
    juce::juce_audio_utils
)

if(APPLE)
    target_link_libraries(FastDAW PRIVATE
        "-framework CoreAudio"
        "-framework CoreMIDI"
        "-framework AudioToolbox"
        "-framework AudioUnit"
        "-framework CoreAudioKit"
        "-framework DiscRecording"
    )
endif()

# Compiler warnings
if(MSVC)
    target_compile_options(FastDAW PRIVATE /W4)
else()
    target_compile_options(FastDAW PRIVATE -Wall -Wextra -pedantic)
endif()

# NOTE: Backend test executable preserved in CMakeLists_backend.txt
# To build backend test: use CMakeLists_backend.txt configuration

#==============================================================================
# Sprint 16: LoopCells Tests Target
#==============================================================================

add_executable(FastDAW_LoopCellsTests
    # Test files
    Source/Tests/test_loop_cells.cpp
    Source/Tests/TestRunner.cpp

    # LoopCells backend (minimal dependencies)
    Source/AudioEngine/LoopCellManager.h
    Source/AudioEngine/LoopCellManager.cpp
    Source/AudioEngine/LoopCellTypes.h
)

target_include_directories(FastDAW_LoopCellsTests PRIVATE
    ${CMAKE_SOURCE_DIR}/Source
    ${CMAKE_SOURCE_DIR}/Source/Tests
    ${CMAKE_BINARY_DIR}/FastDAW_artefacts/JuceLibraryCode
)

target_compile_definitions(FastDAW_LoopCellsTests PRIVATE
    JUCE_STANDALONE_APPLICATION=1
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_link_libraries(FastDAW_LoopCellsTests PRIVATE
    juce::juce_core
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_graphics
    juce::juce_events
)

# Enable testing
enable_testing()
add_test(NAME LoopCellsTests COMMAND FastDAW_LoopCellsTests)
