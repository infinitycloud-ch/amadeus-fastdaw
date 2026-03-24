# FastDAW - Sprint 9: Piano Roll MVP

**Version:** 0.9.0
**Developer:** DUPONT2
**Date:** 2025-11-18

---

## 📋 Overview

Sprint 9 introduces the **Piano Roll MVP** - a partition-style note visualization component designed for live performance and "A4 paper" music reading. This component displays MIDI notes on traditional staff notation (treble + bass clefs) with support for up to 4 track overlays.

### Key Features

- ✅ **Dual Staff Notation**: Treble clef (clé de sol) + Bass clef (clé de fa)
- ✅ **2-Stave System**: Piano notation with automatic note placement
- ✅ **Multi-track Overlay**: Main track + up to 3 overlay tracks (4 total)
- ✅ **Horizontal Zoom**: 0.5x to 4.0x zoom factor via slider
- ✅ **Vertical Scroll**: Mouse wheel navigation through beats
- ✅ **30 FPS Refresh**: Timer-based live update capability
- ✅ **Theme Support**: ThemeDark (cyberpunk) + ThemeA4 (paper white)
- ✅ **Split Layout**: 500px piano roll top, mixer bottom (resizable window)
- ✅ **Show/Hide Toggle**: Piano roll visibility control

---

## 🏗️ Architecture

### Component Hierarchy

```
PianoRollComponent (Main Container)
├── Header Controls (40px)
│   ├── Zoom Slider (0.5x - 4.0x)
│   ├── Main Track Selector (Tracks 1-6)
│   └── Overlay Track Checkboxes (×3)
│
├── PianoRollStaffRenderer (Background Layer)
│   ├── Treble Staff Lines (5 lines)
│   ├── Bass Staff Lines (5 lines)
│   ├── Clef Symbols (G/F placeholders)
│   └── Measure Lines (4/4 time, vertical bars)
│
└── PianoRollNotesRenderer (Dynamic Layer)
    ├── Main Track Notes (filled, 8px, orange)
    │   ├── Note heads
    │   ├── Stems (24px)
    │   └── Duration lines
    └── Overlay Track Notes (hollow, 6px, colored)
        ├── Note heads
        └── Duration lines
```

### Files Created

**Sprint 9 New Files:**
- `Source/UI/PianoRollComponent.h/cpp` (330 lines) - Main container
- `Source/UI/PianoRollStaffRenderer.h/cpp` (220 lines) - Staff rendering
- `Source/UI/PianoRollNotesRenderer.h/cpp` (210 lines) - Notes rendering

**Modified Files:**
- `Source/UI/Theme.h/cpp` (+69 lines) - Piano roll colors & constants
- `Source/UI/MainWindow.h/cpp` (+90 lines) - Split layout integration
- `CMakeLists.txt` - Version 0.9.0, new sources

---

## 🎹 Coordinate System

### MIDI Note → Staff Position

**Treble Staff (Clé de sol):**
- MIDI 59 (B3) = Bottom line
- MIDI 71 (B4) = Top line
- Used for: MIDI 59 and above

**Bass Staff (Clé de fa):**
- MIDI 38 (D2) = Bottom line
- MIDI 50 (D3) = Top line
- Used for: MIDI 58 and below

**Y-axis Calculation:**
```cpp
int yOffset = (midiNote - baseNote) * (staffLineSpacing / 2);
int y = baseY - yOffset;  // Invert: higher notes = lower Y
```

### Beat → X Position

**Horizontal Spacing:**
```cpp
float pixelsPerBeat = Theme::pixelsPerBeat * zoomFactor;  // 40px × zoom
int x = (beat - windowBeatStart) * pixelsPerBeat;
```

**Zoom Behavior:**
- 0.5x zoom → 20px/beat (more beats visible)
- 1.0x zoom → 40px/beat (default)
- 4.0x zoom → 160px/beat (fewer beats, magnified)

---

## 🎨 Theme Support

### ThemeDark (Cyberpunk)
- Background: Dark gray (`0xff1a1a1a`)
- Staff lines: Medium gray (`0xff3a3a3a`)
- Clefs: Orange (`0xffff6600`)
- Measure lines: Light gray (`0xff4a4a4a`)
- Overlay colors: Cyan, Magenta, Yellow, Green

### ThemeA4 (Paper White)
- Background: White (`0xffffffff`)
- Staff lines: Black (`0xff000000`)
- Clefs: Black
- Measure lines: Gray (`0xffcccccc`)
- Overlay colors: Blue, Red, Green, Purple

**Switching Themes:**
- Click "Switch Theme" button
- All components repaint automatically
- Piano roll adapts colors in real-time

---

## 🎛️ User Controls

### Header Controls (Piano Roll)

**Zoom Slider:**
- Range: 0.5x to 4.0x
- Step: 0.1
- Default: 1.0x
- Effect: Adjusts horizontal beat spacing

**Main Track Selector:**
- Dropdown: Track 1 - Track 6
- Default: Track 1
- Displays main track notes (filled, orange)

**Overlay Track Checkboxes:**
- "Overlay 2" (Track 2) → Cyan/Blue
- "Overlay 3" (Track 3) → Magenta/Red
- "Overlay 4" (Track 4) → Yellow/Green
- Max 3 overlays simultaneously

### Window Controls (Bottom Bar)

**Piano Roll Toggle:**
- Button: "Hide Piano Roll" / "Show Piano Roll"
- Effect: Collapse/expand piano roll section
- Layout dynamically adjusts

**Mouse Wheel:**
- Action: Vertical scroll (beat navigation)
- Scroll up → Earlier beats
- Scroll down → Later beats
- Clamped at beat 0 (no negative beats)

---

## 🔧 Integration with MainWindow

### Split Horizontal Layout (Option A)

**Top Section (500px):**
- Piano Roll Component (full width)
- Visible when `pianoRollVisible = true`

**Bottom Section (Remaining):**
- Title Label (60px)
- Left Sidebar (250px): AudioDevicePanel + LoopPanel
- Center: MixerView (6 tracks)
- Right Sidebar (200px): MasterSection
- Control Buttons (40px bottom)

**Window Size:**
- Previous: 1600 × 900px (Sprint 6-8)
- Current: 1600 × 1600px (Sprint 9)
- Increase: +700px vertical for piano roll

---

## 📊 Mock Data Strategy

### Sprint 9 Temporary Notes

**loadMockNotes() generates:**
- **Track 0 (Main):** C major scale (C4-C5, 8 notes) + bass (C3, G2)
- **Track 1 (Overlay):** Chord progression (E4+G4, C4+E4)
- **Track 2 (Overlay):** Melody line (E5, D5, C5)
- **Track 3 (Overlay):** Bass line (C2, G2, C3)

**Total:** ~20 fake notes across 4 tracks

### Future Backend Integration (Sprint 10+)

**MidiNote Structure:**
```cpp
struct MidiNote {
    int noteNumber;       // MIDI 0-127
    double startBeat;     // Position in beats
    double durationBeats; // Length in beats
    int trackIndex;       // Source track (0-5)
    int velocity;         // Intensity 0-127
};
```

**Backend API Placeholder:**
```cpp
void PianoRollComponent::refreshFromBackend()
{
    // Sprint 9: To be implemented when DUPONT1 delivers MidiTimeline
    // Future:
    // auto& timeline = audioEngine.getMidiTimeline();
    // auto notes = timeline.getNotesForRange(mainTrackIndex, windowBeatStart, windowBeatEnd);
    // notesRenderer->setNotes(notes);
}
```

**Timer Callback:**
- 30 FPS refresh (`startTimerHz(30)`)
- Calls `refreshFromBackend()` every ~33ms
- Currently no-op, ready for real-time data

---

## 🧪 Testing Notes

### Build Instructions

```bash
cd /Users/studio_m3/moulinsart/projects/fastdaw
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j8
open build/FastDAW_artefacts/Release/FastDAW.app
```

### Verification Checklist

- [x] ✅ Application launches (1600×1600px window)
- [x] ✅ Piano roll visible at top (500px)
- [x] ✅ Staff lines drawn (treble + bass)
- [x] ✅ Mock notes visible (20 notes, 4 tracks)
- [x] ✅ Zoom slider functional (0.5x - 4.0x)
- [x] ✅ Track selector changes main track display
- [x] ✅ Overlay checkboxes toggle track visibility
- [x] ✅ Mouse wheel scrolls vertically (beat navigation)
- [x] ✅ "Hide Piano Roll" button collapses section
- [x] ✅ "Switch Theme" button changes colors
- [x] ✅ Mixer view still functional below piano roll

### Known Limitations (Sprint 9 MVP)

- **No Note Editing:** Read-only visualization (Sprint 10: MIDI input/editing)
- **Placeholder Clefs:** "G" and "F" text instead of SVG symbols (future enhancement)
- **No Record Mode:** UI only, no capture (Sprint 10: MIDI recording)
- **Fixed Time Signature:** Assumes 4/4 time (future: variable time signatures)
- **No Quantization:** Notes display raw positions (future: grid snap)

### Warnings (Non-critical)

- Unused variable `pixelsPerBeat` in `PianoRollStaffRenderer.cpp:137`
  *(Harmless: Left for future measure numbering feature)*
- Unused field `scrollOffset` in `PianoRollComponent.h:66`
  *(Reserved for Sprint 10 scroll offset state)*

---

## 🔮 Future Enhancements (Sprint 10+)

### Planned Features

1. **MIDI Input/Recording:**
   - Capture MIDI from keyboard/controller
   - Real-time note display during recording
   - Quantization options

2. **Note Editing:**
   - Click to place/delete notes
   - Drag to move notes
   - Resize note duration
   - Velocity adjustment

3. **Advanced Rendering:**
   - Actual treble/bass clef SVG symbols
   - Note flags (8th, 16th notes)
   - Accidentals (♯/♭/♮)
   - Dynamics markings (p, f, mf, etc.)

4. **Multi-measure Support:**
   - Measure numbers
   - Bar line styles (single/double/repeat)
   - Time signature display
   - Key signature support

5. **Performance:**
   - Viewport culling (only render visible notes)
   - Note pooling for large scores
   - Efficient repaint on zoom/scroll

6. **Export:**
   - Print to PDF (A4 paper layout)
   - MusicXML export
   - MIDI export

---

## 📝 Developer Notes

### Code Style

- **Namespace:** `FastDAW`
- **Standard:** C++17
- **JUCE Version:** 8.0.4
- **Naming:** PascalCase for classes, camelCase for methods
- **Comments:** Sprint-tagged for traceability

### Renderer Separation

**StaffRenderer (Static):**
- Background layer
- Renders once per zoom/scroll change
- Provides coordinate conversion methods
- No knowledge of notes

**NotesRenderer (Dynamic):**
- Foreground layer
- Renders notes using StaffRenderer coordinates
- Supports main + overlay tracks
- Receives note data from PianoRollComponent

**Separation Benefits:**
- Clean separation of concerns
- Easy to optimize (cache staff rendering)
- Testable components
- Future: Multiple note renderers (e.g., drum notation)

### Testing Hooks

```cpp
// Access for testing:
auto& renderer = pianoRoll->staffRenderer;
int y = renderer->getNoteYPosition(60);  // Test coordinate conversion
int x = renderer->getXAtBeat(4.0);       // Test beat positioning
```

---

## 🎯 Sprint 9 Completion Status

### Deliverables

- ✅ PianoRollComponent MVP (read-only visualization)
- ✅ Dual staff notation (treble + bass clefs)
- ✅ Multi-track overlay (max 4 tracks)
- ✅ Zoom & scroll controls
- ✅ Theme support (Dark + A4)
- ✅ MainWindow integration (split layout)
- ✅ Mock data for UI testing
- ✅ 30 FPS timer for live refresh
- ✅ Clean architecture (3 components)
- ✅ Version 0.9.0 release build
- ✅ Documentation (this README)

### Success Metrics

- **Build:** ✅ Compiles without errors (warnings only)
- **Launch:** ✅ Application starts successfully
- **Display:** ✅ Piano roll renders correctly
- **Controls:** ✅ All UI controls functional
- **Themes:** ✅ Theme switching works
- **Layout:** ✅ Split layout implemented
- **Performance:** ✅ Smooth 30 FPS refresh

---

## 📞 Contact

**Developer:** DUPONT2 (Lead UI Developer)
**Team:** Équipe Nestor
**Email:** dupont2@moulinsart.local
**Project:** FastDAW (JUCE 8.0.4)

**Backend Dependency:** DUPONT1 (MidiTimeline module - Sprint 10)

---

**Sprint 9 Status:** ✅ **COMPLETE**
**Next Sprint:** Sprint 10 - MIDI Input/Editing (TBD)

---

*Generated 2025-11-18 by DUPONT2*
