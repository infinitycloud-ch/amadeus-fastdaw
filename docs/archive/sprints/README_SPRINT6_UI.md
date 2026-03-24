# FastDAW - Sprint 6 UI Assembly

## Version
0.6.0-sprint6

## Overview
Sprint 6 completes the UI assembly by integrating all components into a functional DAW interface with sidebars, mixer tracks, and master section.

## Architecture

### Three-Column Layout

```
┌─────────────────────────────────────────────────────────────┐
│                    FastDAW - Sprint 6                       │
├────────────┬────────────────────────────────┬───────────────┤
│            │                                │               │
│  Audio     │        MixerView               │    Master     │
│  Device    │  ┌────┬────┬────┬────┐        │   Section     │
│  Panel     │  │Trk1│Trk2│Trk3│Trk4│ ...    │               │
│            │  │    │    │    │    │        │   [VU Meter]  │
│ [Device▼]  │  │[VU]│[VU]│[VU]│[VU]│        │               │
│            │  │[Fd]│[Fd]│[Fd]│[Fd]│        │   [Volume]    │
│ 48kHz      │  │[M] │[M] │[M] │[M] │        │               │
│            │  │[S] │[S] │[S] │[S] │        │   0 dB        │
│ [TestTone] │  │[R] │[R] │[R] │[R] │        │               │
├────────────┤  │[FX]│[FX]│[FX]│[FX]│        └───────────────┘
│            │  │[FX]│[FX]│[FX]│[FX]│               200px
│  Loop      │  └────┴────┴────┴────┘
│  Panel     │         200px each
│            │
│ Measure: 1 │    <- Horizontal Scroll ->
│ Beat:    1 │
│ Time: 0:00 │
│            │
└────────────┘
   250px
```

## Components

### 1. AudioDevicePanel (Left Sidebar - Top)
**File:** `Source/UI/AudioDevicePanel.h/cpp`

Features:
- Audio device selector (ComboBox)
- Sample rate display: 48000 Hz (fixed)
- Test tone button (placeholder)

Callbacks:
- `onDeviceChanged(int deviceIndex)` - Triggered when device selection changes
- `onTestToneClicked()` - Triggered when test tone button clicked

### 2. LoopPanel (Left Sidebar - Bottom)
**File:** `Source/UI/LoopPanel.h/cpp`

Features:
- Measure counter (001, 002, ...)
- Beat counter (1-4 in 4/4 time)
- Time display (MM:SS.mmm format)
- Fake animation timer (10 Hz) for visual testing

Methods:
- `setMeasure(int measure)` - Update measure counter
- `setBeat(int beat)` - Update beat counter
- `setTime(double seconds)` - Update time display

### 3. MixerView (Center)
**File:** `Source/UI/MixerView.h/cpp`

Features:
- Horizontal rack layout (6 tracks default, max 12)
- Horizontal scrollbar when tracks exceed viewport
- Solo exclusivity (only one track solo at a time)
- **Sprint 6:** Track selection management

New Sprint 6 Methods:
- `handleTrackSelection(int trackIndex)` - Manage track selection exclusivity
- `getSelectedTrackIndex()` - Get currently selected track index

State:
- `selectedTrackIndex` - Currently selected track (-1 if none)

### 4. TrackView (200px width vertical columns)
**File:** `Source/UI/TrackView.h/cpp`

**Sprint 6 Additions:**

Visual Features:
- **ON-AIR label** - Visible when track is armed (red text)
- **Cyberpunk orange gradient highlight** - When selected or armed
  - Gradient opacity: 0.3f if armed+selected, 0.15f if only selected
  - Left edge accent (3px, 0.6f alpha) when armed
  - Border: 3px orange when selected, 2px default otherwise
- **Track selection** - Click anywhere on track to select

New Members:
- `bool selected` - Selection state
- `Label onAirLabel` - ON-AIR indicator label

New Methods:
- `bool isSelected()` - Check if track is selected
- `void setSelected(bool selected)` - Set selection state
- `void mouseDown(const MouseEvent& e)` - Handle track click for selection

New Callback:
- `std::function<void(int trackIndex)> onTrackSelected` - Selection callback

Button Changes:
- Arm button text changed from "Arm" to "R" (Record)

Layout (top to bottom):
1. Header (50px) - Track name + ON-AIR label (if armed)
2. Instrument selector (30px) - ComboBox
3. MIDI input selector (30px) - Ch 1-16
4. VU meter + Pan knob (150px)
5. Volume fader (200px) - Vertical slider
6. M/S/R buttons (50px) - Mute/Solo/Record
7. FX chain (4 slots x 45px = 180px)

### 5. FXSlot (Already implemented in Sprint 5)
**File:** `Source/UI/FXSlot.h/cpp`

Features (no changes in Sprint 6):
- Click: Open/close plugin window (toggle)
- Shift-click: Toggle bypass
- Right-click: Remove plugin
- Three visual states: Empty, Active, Bypassed

### 6. MasterSection (Right Sidebar)
**File:** `Source/UI/MasterSection.h/cpp`

Features:
- Master VU meter (reuses VUMeterComponent)
- Master volume fader (vertical, -60 to +6 dBFS)
- Volume label (dB display)
- Accent border (3px orange)
- Fake VU animation (33 FPS)

Methods:
- `float getVolume()` - Get linear volume (0-1)
- `float getVolumeDB()` - Get dBFS volume

Callback:
- `std::function<void(float volumeDB)> onVolumeChanged` - Volume change callback

Layout:
1. MASTER title (30px)
2. VU meter (150px)
3. Volume fader (remaining space)
4. Volume label (20px)

### 7. VUMeterComponent (Reused from Sprint 4/5)
**File:** `Source/UI/VUMeterComponent.h/cpp`

Features:
- Peak and RMS level bars
- Peak hold indicator (white line)
- Decay animation (30 Hz timer)
- Color gradient: Green → Yellow → Red
- dB scale markers (-60, -40, -20, -6, 0 dBFS)

### 8. MainWindow (Updated for Sprint 6)
**File:** `Source/UI/MainWindow.h/cpp`

Changes:
- Title updated to "FastDAW - Sprint 6 (UI Assembly)"
- Window size increased to 1600x900
- Three-column layout implementation

Layout:
1. Top bar (60px) - Title
2. Bottom bar (40px) - Plugin Browser + Theme Switcher buttons
3. Main area (three columns):
   - Left sidebar (250px): AudioDevicePanel + LoopPanel
   - Center (flexible): MixerView
   - Right sidebar (200px): MasterSection

## Theme System (Multi-theme)
**File:** `Source/UI/Theme.h/cpp`

Two themes available:
- **ThemeDark** - Cyberpunk neon (orange #ff6600, cyan #00ffff)
- **ThemeA4** - Classic warm (beige #f5f5dc, brass #b5a642)

Switch theme with "Switch Theme" button.

## Build Instructions

### Prerequisites
- CMake 3.22+
- C++17 compiler
- JUCE 8.0.4

### Build
```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### Run
```bash
./build/FastDAW_artefacts/Release/FastDAW.app/Contents/MacOS/FastDAW
```

## Features Summary

### Sprint 6 Features
- 6 functional tracks (horizontal rack layout)
- Track selection with cyberpunk highlight
- ON-AIR label when armed
- Animated VU meters (30 FPS)
- FX slots with open/close behavior
- Audio device panel with test tone
- Loop panel with measure/beat/time counter
- Master section with volume and metering
- Multi-theme support (ThemeDark / ThemeA4)

### Interactions
- **Track click** → Select track (orange highlight)
- **R button** → Arm recording (shows ON-AIR label)
- **M button** → Mute track
- **S button** → Solo track (exclusive)
- **FX slot click** → Open/close plugin window
- **FX slot shift-click** → Toggle bypass
- **FX slot right-click** → Remove plugin
- **Volume fader** → Adjust volume (-60 to +6 dB)
- **Pan knob** → Adjust stereo pan (-1.0 L to +1.0 R)
- **Plugin Browser button** → Open plugin selector window
- **Switch Theme button** → Toggle ThemeDark ↔ ThemeA4
- **Test Tone button** → Placeholder for future test signal

## File Organization

### New Files (Sprint 6)
```
Source/UI/
├── AudioDevicePanel.h
├── AudioDevicePanel.cpp
├── LoopPanel.h
├── LoopPanel.cpp
├── MasterSection.h
└── MasterSection.cpp
```

### Modified Files (Sprint 6)
```
Source/UI/
├── TrackView.h          (added selection, ON-AIR)
├── TrackView.cpp        (implemented cyberpunk highlight)
├── MixerView.h          (added track selection management)
├── MixerView.cpp        (implemented selection exclusivity)
├── MainWindow.h         (added new panels)
└── MainWindow.cpp       (three-column layout)

Source/
└── Main.cpp             (version updated to 0.6.0)

CMakeLists.txt           (version 0.6.0, new files added)
```

## Debug Output

### Startup
```
=== FastDAW Sprint 6 - Initializing ===
Backend: AudioEngineCore initialized (48kHz, 512 samples)
UI: MainWindow created with full assembly
=== FastDAW Sprint 6 - Ready ===
Features: 6 tracks, AudioDevice panel, Loop panel, Master section, FX chain
```

### Track Selection
```
MixerView: Track 0 selected
```

### Solo Exclusivity
```
MixerView: Solo exclusive on track 2
```

### Volume Changes
```
Track 0: Volume = -3.5 dB (0.668 linear)
MasterSection: Volume = 0.0 dB (1.000 linear)
```

### Arm/Record
```
Track 1: Record = ON
```

## Future Enhancements (Sprint 7+)

Planned features for future sprints:
- Piano roll editor (Sprint 7)
- Real audio device enumeration and selection
- Real transport playback
- Real VU metering from audio engine
- Plugin host integration (VST3/AU)
- MIDI recording and playback
- Audio recording
- Test tone generator
- Automation

## Notes

### UI/Backend Separation
- All components are UI-only (DUPONT2 domain)
- Backend integration is minimal (uses Track* pointer)
- Fake animations/timers for visual testing
- Future: Backend (DUPONT1) will provide real data via polling

### Performance
- VU meters: 30 FPS (33 Hz timer)
- Loop panel: 10 Hz fake animation
- No audio processing in UI thread
- UI polls backend for levels (future)

### Known Limitations
- Audio device selector shows fake devices
- VU meters show fake oscillating levels
- Loop panel shows fake transport animation
- Test tone button does nothing (placeholder)
- Plugin browser shows fake plugin list
- No actual audio processing or recording

## Contact
- UI Developer: DUPONT2
- Backend Developer: DUPONT1
- Project: FastDAW Sprint 6
