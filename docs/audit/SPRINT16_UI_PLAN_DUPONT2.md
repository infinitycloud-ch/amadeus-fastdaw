# SPRINT 16 – UI MASTER PLAN

**Agent:** DUPONT2 (UI Engineer JUCE)
**Date:** 2025-11-21
**Project:** FastDAW
**Context:** Sprint 15 completed, backend audit reviewed, planning Sprint 16

---

## 1. BACKEND STATE CONFIRMATION (Sprint 15)

### ✅ Backend API Complete
- `triggerLoopCell(trackIndex, cellIndex)` → Functional
- `setLoopCellLength(trackIndex, cellIndex, length)` → Functional
- `setLoopCellQuantization(trackIndex, cellIndex, quant)` → Functional
- `getLoopCellState(trackIndex, cellIndex)` → Returns LoopCellState enum
- `getLoopCellPosition(trackIndex, cellIndex)` → Returns LoopCellPosition{currentBar, totalBars, phase}

### ⚠️ Backend Limitations Identified
1. **Tests created but NOT integrated to CMake**
   - Impact: Manual testing required, no CI validation
   - UI Sprint 16: No blocker (backend API works)

2. **Metering thread-safe**
   - Impact: Positive, UI can poll freely at 60 FPS
   - UI Sprint 16: No issues expected

3. **StateManager ABSENT (not implemented)**
   - Impact: No backend-driven state management
   - Current workaround: UI polls backend at 60 FPS (functional but not optimal)
   - UI Sprint 16: Continue polling pattern, prepare for StateManager in Sprint 17+

4. **Countdown NOT implemented (no "4 3 2 1" pre-roll)**
   - Impact: Backend does NOT provide countdown data
   - Current state: `LoopCellView::setCountdown()` exists but receives no data
   - UI Sprint 16: **This is a P0 decision point** (see below)

---

## 2. SPRINT 16 OBJECTIVES (UI Focus)

### 🎯 Primary Goal
**Refine Loop Cells UI to production-ready state**

- Fix countdown display (decide on implementation)
- Visual polish (colors, animations, feedback)
- Performance validation (60 FPS stability)
- Edge case handling (rapid clicks, state transitions)
- User feedback improvements (hover, click feedback)

### 🎯 Secondary Goal
**MixerView decision and implementation**

- Resolve TODO Sprint 17 MixerView refactor
- Decide: Keep current TrackMixerView in TrackPanel OR restore global MixerView
- Implement chosen solution

---

## 3. SPRINT 16 TASKS BREAKDOWN

### **P0: Critical Path (Must-Have for Sprint 16)**

#### **P0.1 – Countdown Display Resolution** ⏱️ 2-4h
**Problem:**
- Backend does NOT implement countdown ("4 3 2 1")
- `LoopCellView::setCountdown()` exists but unused
- Current: Only bar position shown ("3 / 8")

**Possible Solutions:**

**Option A: UI-side Countdown Simulation (Recommended)**
- UI calculates countdown based on `LoopCellState::Waiting` + beat position
- When cell enters `Waiting` state, start countdown timer
- Requires: Access to global beat position from AudioEngine
- Pro: Immediate visual feedback, no backend changes
- Con: Approximate timing, not sample-accurate

**Option B: Remove Countdown Feature**
- Delete `setCountdown()` method from LoopCellView
- Only show bar position display
- Pro: Clean, matches backend reality
- Con: User feedback degraded

**Option C: Wait for Backend Implementation (Sprint 17+)**
- Mark countdown as "Not Implemented" in UI
- Add TODO comment
- Pro: Future-proof
- Con: Sprint 16 incomplete

**Decision Required:** Minh-Tam to choose Option A, B, or C

**Files to Modify (if Option A):**
- `Source/UI/LoopCellsPanel.cpp` (updateCellPositions + countdown logic)
- `Source/UI/LoopCellView.cpp` (countdown rendering)

**Files to Modify (if Option B):**
- `Source/UI/LoopCellView.h` (remove setCountdown)
- `Source/UI/LoopCellView.cpp` (remove countdown code)
- `Source/UI/LoopCellsPanel.cpp` (remove countdown calls)

---

#### **P0.2 – Visual Polish for LoopCells** 🎨 3-5h
**Objectives:**
- Enhance state color feedback (Stopped, Armed, Recording, Playing, Waiting)
- Add hover effect for cells
- Add click feedback (flash/pulse on trigger)
- Improve text contrast for counter display
- Add subtle border glow for active cells

**Implementation:**
1. **State Colors** (Theme.h constants):
   - `Stopped`: Dark gray (#2A2A2A)
   - `Armed`: Red (#FF4444) with pulsing animation
   - `Recording`: Bright red (#FF0000) blinking 2 Hz
   - `Playing`: Orange (#FF8800)
   - `Waiting`: Dim orange (#AA5500)

2. **Hover Effect**:
   - Add `mouseEnter()` / `mouseExit()` handlers
   - Lighten cell by 15% on hover
   - Cursor change to pointing hand

3. **Click Feedback**:
   - Flash white overlay for 100ms on trigger
   - Use `juce::Timer` for flash duration

4. **Counter Text**:
   - Font size: 32pt (bold)
   - Drop shadow for readability
   - White color with 90% alpha

**Files to Modify:**
- `Source/UI/LoopCellView.cpp` (paint, mouseEnter, mouseExit, click flash)
- `Source/UI/Theme.h` (add LoopCell color constants)

**Performance Check:**
- Validate 60 FPS during state transitions
- Test with all 24 cells active (6 tracks × 4 cells)

---

#### **P0.3 – Performance Validation (60 FPS)** ⚡ 2-3h
**Objectives:**
- Ensure UI maintains 60 FPS during:
  - Playback with all cells playing
  - Rapid cell triggering (stress test)
  - View mode switching (Piano Roll ↔ Track View)
  - Window resizing

**Test Cases:**
1. **24 Cells Active Simultaneously**
   - All 6 tracks with 4 cells playing
   - Measure FPS during playback
   - Target: Solid 60 FPS, no drops below 58 FPS

2. **Rapid Triggering Stress Test**
   - Click cells rapidly (10 clicks/second)
   - Monitor UI responsiveness
   - Ensure no lag or stutter

3. **View Switching Performance**
   - Switch Piano Roll ↔ Track View rapidly
   - Measure layout recalculation time
   - Target: < 16ms switch time

4. **Profiling**
   - Use Xcode Instruments (Time Profiler)
   - Identify any hot spots in paint() methods
   - Optimize if >5% CPU per timer callback

**Files to Monitor:**
- `Source/UI/LoopCellsPanel.cpp` (timerCallback)
- `Source/UI/TrackPanel.cpp` (timerCallback)
- `Source/UI/MainWindow.cpp` (timerCallback)

**Action if Performance Issues:**
- Reduce timer frequency (60 FPS → 30 FPS for position updates)
- Implement dirty flag pattern (only repaint on state change)
- Batch backend queries (1 call per track instead of per cell)

---

### **P1: Important (Should-Have for Sprint 16)**

#### **P1.1 – MixerView Architecture Decision** 🏗️ 4-6h
**Problem:**
- Current: `MixerView` commented out in MainWindow (line 129)
- Current: `TrackMixerView` embedded in each TrackPanel
- TODO Sprint 17: "Refactor MixerView to work with new TrackView architecture"

**Architectural Options:**

**Option A: Embedded Mixer (Current State)**
- Keep `TrackMixerView` inside each `TrackPanel`
- Delete old `MixerView` class entirely
- Pro: Simpler, already working, no refactor needed
- Con: No global mixer overview

**Option B: Dual-View Mixer**
- Restore `MixerView` as separate view mode (Piano Roll / Track View / Mixer)
- Keep `TrackMixerView` in TrackPanel for Track View
- Add view mode button for Mixer
- Pro: Flexibility, dedicated mixing view
- Con: More complexity, 3 view modes

**Option C: Hybrid Approach**
- Restore `MixerView` as bottom panel (always visible)
- Remove `TrackMixerView` from TrackPanel
- Pro: Classic DAW layout
- Con: Vertical space competition

**Recommended:** **Option A** (keep current embedded approach)
- Reason: TrackPanel already functional, no user complaints
- Sprint 16 delivery: Remove dead code, finalize architecture

**Files to Modify (if Option A chosen):**
- `Source/UI/MainWindow.cpp` (delete MixerView commented code, remove TODO)
- `CMakeLists.txt` (optionally remove MixerView.cpp if unused)
- Update MainWindow layout comments

**Effort:** 1-2h if Option A, 4-6h if Option B/C

---

#### **P1.2 – Edge Case Handling for LoopCells** 🛡️ 2-3h
**Objectives:**
- Handle rapid state transitions gracefully
- Prevent double-trigger bugs
- Handle backend null/error cases

**Test Cases:**
1. **Double-Click Protection**
   - User clicks cell twice rapidly (< 100ms interval)
   - Expected: Backend called once, UI ignores second click
   - Implementation: Add debounce flag in LoopCellView

2. **State Transition Smoothness**
   - Stopped → Armed → Waiting → Recording → Playing → Stopped
   - Verify color changes smooth at 60 FPS
   - No flickering or incorrect intermediate states

3. **Backend Null Safety**
   - AudioEngine pointer null checks in all callbacks
   - Display error message if backend unavailable

4. **Cell Index Bounds**
   - Verify cellIndex 0-3 (backend) vs 1-4 (UI) conversion correct
   - Add assertions in debug builds

**Files to Modify:**
- `Source/UI/LoopCellView.cpp` (debounce, state validation)
- `Source/UI/LoopCellsPanel.cpp` (null checks, index bounds)

---

#### **P1.3 – User Feedback Enhancements** 💬 2-3h
**Objectives:**
- Improve discoverability of features
- Add tooltips for controls
- Add visual feedback for Alt+Click (arm record)

**Enhancements:**

1. **Tooltips**
   - Cell body: "Click: Trigger/Stop | Alt+Click: Arm | Right-Click: Settings"
   - Length label: "Loop Length (4/8/16/32 bars)"
   - Settings menu items: Explain quantization values

2. **Alt+Click Visual Feedback**
   - When Alt held, show red outline on cell
   - Cursor changes to crosshair when Alt held

3. **Settings Menu Improvements**
   - Current selection highlighted with checkmark
   - Sub-menu for Length and Quantization

**Files to Modify:**
- `Source/UI/LoopCellView.cpp` (tooltips, Alt key detection, menu)

---

### **P2: Nice-to-Have (Polish for Sprint 16)**

#### **P2.1 – Cyberpunk Visual Effects for LoopCells** ✨ 2-4h
**Objectives:**
- Apply FastDAW cyberpunk theme to LoopCells
- Add NeonBorder for active cells
- Add subtle scanline effect for Recording state

**Implementation:**
1. **NeonBorder for Playing/Recording Cells**
   - Use existing NeonBorder utility (if available)
   - Animated glow effect on cell border
   - Color matches state (orange for Playing, red for Recording)

2. **Scanline Effect**
   - Subtle horizontal line animation during Recording
   - 1-2px white line moving top to bottom at 0.5 Hz

3. **Pulsing Animation for Armed State**
   - Slow fade in/out (1 Hz)
   - Alpha oscillates between 0.6 and 1.0

**Files to Modify:**
- `Source/UI/LoopCellView.cpp` (paint method, add animations)
- Check if `Source/UI/Effects/` folder exists for reusable effects

**Performance:**
- Animations must NOT impact 60 FPS
- Use juce::Timer for animation frames
- Consider disabling effects if FPS drops below 55

---

#### **P2.2 – Accessibility Improvements** ♿ 1-2h
**Objectives:**
- Keyboard navigation for cells
- Screen reader labels
- High contrast mode support

**Implementation:**
1. **Keyboard Shortcuts**
   - Number keys 1-4: Trigger cells 1-4 on selected track
   - Shift+1-4: Arm cells 1-4
   - Requires focus management in TrackPanel

2. **Screen Reader Support**
   - Add `setDescription()` for each LoopCellView
   - Example: "Cell 1, 4 bars, Playing, position 3 of 8"

3. **High Contrast Colors**
   - Add Theme option for high contrast
   - Ensure state colors distinguishable (color-blind safe)

**Files to Modify:**
- `Source/UI/LoopCellView.cpp` (accessibility labels)
- `Source/UI/TrackPanel.cpp` (keyboard focus handling)
- `Source/UI/Theme.h` (high contrast palette)

---

## 4. BACKEND DEPENDENCIES

### ✅ No Blockers for Sprint 16
- All required backend APIs functional
- 60 FPS polling pattern proven stable in Sprint 15

### ⚠️ Countdown Decision (P0.1) Dependency
- **If Option A (UI simulation):** No backend dependency
- **If Option C (wait for backend):** Requires DUPONT1 to implement countdown in Sprint 17+

### 🔮 Future Dependencies (Sprint 17+)
- **StateManager:** When implemented, replace polling with event-driven updates
- **Backend Countdown:** If implemented, remove UI simulation
- **Transport Sync:** Tighter integration with global playback state

---

## 5. PERFORMANCE BUDGET (60 FPS Target)

### Current Performance (Sprint 15)
- **UI Timer Frequency:** 60 Hz (16.67ms budget per frame)
- **Active Timers:**
  - MainWindow (transport sync): ~0.5ms
  - 6× TrackPanel (button states): ~0.3ms each = 1.8ms total
  - 6× LoopCellsPanel (4 cells each): ~0.8ms each = 4.8ms total
- **Total Timer Budget:** ~7.1ms / 16.67ms = **42% budget used** ✅

### Sprint 16 Additions
- **Visual Effects (P2.1):** +1-2ms (animations, glow)
- **Hover/Click Feedback (P0.2):** +0.5ms (event-driven, not every frame)
- **Estimated Total:** 9-10ms / 16.67ms = **55-60% budget** ⚠️

### Optimization Strategy
1. **Dirty Flag Pattern:**
   - Only repaint cells that changed state
   - Track `lastState` and `lastPosition` in LoopCellView
   - Skip repaint if no change

2. **Reduce Polling Frequency (if needed):**
   - Option: 60 FPS → 30 FPS for position updates
   - State polling stays at 60 FPS (critical for responsiveness)

3. **Batch Backend Queries:**
   - Current: 6 tracks × 4 cells × 2 queries = 48 calls/frame
   - Optimization: Add backend batch API (Sprint 17+)
   - `getTrackLoopCellsState(trackIndex)` → returns array of 4 states

**Decision:** If profiling shows >60% CPU, implement dirty flags first

---

## 6. FILES TO MODIFY (Sprint 16)

### **P0 Tasks**
```
Source/UI/LoopCellView.h          [P0.1 Countdown, P0.2 Visual Polish]
Source/UI/LoopCellView.cpp        [P0.1 Countdown, P0.2 Visual Polish]
Source/UI/LoopCellsPanel.cpp      [P0.1 Countdown logic]
Source/UI/Theme.h                 [P0.2 Color constants]
```

### **P1 Tasks**
```
Source/UI/MainWindow.cpp          [P1.1 MixerView cleanup]
Source/UI/LoopCellView.cpp        [P1.2 Edge cases, P1.3 Tooltips]
Source/UI/LoopCellsPanel.cpp      [P1.2 Null safety]
```

### **P2 Tasks**
```
Source/UI/LoopCellView.cpp        [P2.1 Cyberpunk effects, P2.2 Accessibility]
Source/UI/TrackPanel.cpp          [P2.2 Keyboard focus]
Source/UI/Theme.h                 [P2.1 Effect colors, P2.2 High contrast]
```

### **Estimated File Count**
- Modified: 6 files
- New files: 0
- Deleted: 0 (or 1 if MixerView removed)

---

## 7. IMPLEMENTATION PLAN (Phased Approach)

### **Phase 1: Critical Path (Days 1-2)**
1. **Countdown Decision Meeting** (Minh-Tam + DUPONT2)
   - Choose Option A/B/C for P0.1
   - Outcome: Clear implementation path

2. **P0.1 Countdown Implementation**
   - Execute chosen option
   - Test with all 6 tracks

3. **P0.2 Visual Polish**
   - Implement state colors
   - Add hover/click feedback
   - Test visual consistency

4. **P0.3 Performance Baseline**
   - Profile with Xcode Instruments
   - Document FPS metrics
   - Identify bottlenecks

### **Phase 2: Important Features (Days 3-4)**
5. **P1.1 MixerView Decision**
   - Decide on Option A/B/C
   - Execute cleanup or refactor

6. **P1.2 Edge Case Handling**
   - Implement debounce, null checks
   - Create test scenarios
   - Verify robustness

7. **P1.3 User Feedback**
   - Add tooltips
   - Implement Alt+Click feedback
   - Improve settings menu

### **Phase 3: Polish (Day 5)**
8. **P2 Tasks (time permitting)**
   - Cyberpunk effects
   - Accessibility improvements
   - Final performance validation

9. **Documentation & Report**
   - Sprint 16 completion report
   - Updated screenshots
   - Performance metrics

---

## 8. RISKS & MITIGATION

### **Risk 1: Performance Degradation**
- **Risk:** Visual effects drop FPS below 60
- **Probability:** Medium
- **Impact:** High (user experience)
- **Mitigation:**
  1. Profile early (P0.3)
  2. Implement dirty flags immediately if needed
  3. Make effects optional (Theme setting)

### **Risk 2: Countdown Implementation Complexity**
- **Risk:** Option A (UI simulation) harder than expected
- **Probability:** Low-Medium
- **Impact:** Medium (delays P0 completion)
- **Mitigation:**
  1. Prototype countdown logic separately first
  2. Fallback to Option B if >6h effort

### **Risk 3: MixerView Refactor Scope Creep**
- **Risk:** Option B/C takes longer than estimated
- **Probability:** High if Option B/C chosen
- **Impact:** High (delays P1 tasks)
- **Mitigation:**
  1. Strong recommendation for Option A (keep current)
  2. If B/C chosen, move to Sprint 17

---

## 9. SPRINT 17 ROADMAP (Preview)

### **Likely Sprint 17 Topics**
1. **StateManager Integration (Backend → UI)**
   - Replace polling with event-driven updates
   - Requires DUPONT1 to implement StateManager first
   - UI effort: 3-4 days

2. **MIDI Placeholder Implementation**
   - Currently just a label in TrackPanel
   - Design MIDI clip view
   - Integrate with backend MIDI engine

3. **Advanced Loop Features**
   - Loop overdub mode
   - Cell copy/paste
   - Cell clear/reset

4. **Audio Waveform Display in Cells**
   - Show recorded audio waveform in Playing cells
   - Requires backend audio buffer access API

5. **Track View Enhancements**
   - Horizontal scroll for >6 tracks
   - Track reordering (drag & drop)
   - Track color customization

### **DUPONT2 Dependencies for Sprint 17**
- **StateManager:** Blocks event-driven UI updates
- **Audio Buffer API:** Blocks waveform display
- **MIDI Engine:** Blocks MIDI view implementation

---

## 10. DELIVERABLES (Sprint 16)

### **Mandatory**
- [ ] Countdown display resolution (P0.1)
- [ ] Visual polish complete (P0.2)
- [ ] 60 FPS performance validated (P0.3)
- [ ] MixerView architecture finalized (P1.1)
- [ ] Edge cases handled (P1.2)
- [ ] User feedback enhancements (P1.3)

### **Documentation**
- [ ] Sprint 16 completion report (Markdown)
- [ ] Performance metrics table (FPS, CPU %, memory)
- [ ] Screenshots: Before/After visual polish
- [ ] Architecture decision log (Countdown + MixerView)

### **Code Quality**
- [ ] Build clean (0 errors, 0 warnings)
- [ ] No dead code (commented sections removed)
- [ ] Consistent formatting (clang-format if available)
- [ ] DBG statements cleaned up (no debug spam)

---

## 11. QUESTIONS FOR MINH-TAM (Decision Required)

### **Q1: Countdown Display (P0.1) – Which option?**
- **Option A:** UI-side countdown simulation (4-6h effort)
- **Option B:** Remove countdown feature entirely (1h effort)
- **Option C:** Wait for backend (Sprint 17+, no UI work now)

**Recommendation:** Option A (best user experience)

### **Q2: MixerView Architecture (P1.1) – Which option?**
- **Option A:** Keep embedded TrackMixerView (1-2h cleanup)
- **Option B:** Restore global MixerView as 3rd view mode (4-6h refactor)
- **Option C:** Hybrid bottom panel mixer (5-7h refactor)

**Recommendation:** Option A (fastest, already functional)

### **Q3: Sprint 16 Scope – Include P2 tasks?**
- **If Yes:** 5-day sprint, full polish
- **If No:** 3-4 day sprint, P0+P1 only

**Recommendation:** Yes, include P2 for production-ready quality

---

## 12. SUCCESS CRITERIA

### **Sprint 16 Complete When:**
1. ✅ All P0 tasks implemented and tested
2. ✅ All P1 tasks implemented and tested
3. ✅ Build passes (0 errors, 0 warnings)
4. ✅ 60 FPS maintained with 24 cells active
5. ✅ Visual polish applied (colors, hover, click feedback)
6. ✅ MixerView architecture decided and executed
7. ✅ Completion report delivered
8. ✅ Minh-Tam approval received

### **Quality Bars**
- **Performance:** Solid 60 FPS, no drops below 58 FPS
- **Visual:** Professional appearance, consistent theme
- **Robustness:** No crashes, graceful error handling
- **UX:** Intuitive, responsive, discoverable features

---

## 13. ESTIMATED TIMELINE

| Phase | Tasks | Duration |
|-------|-------|----------|
| **Phase 1** | P0.1 + P0.2 + P0.3 | 2 days |
| **Phase 2** | P1.1 + P1.2 + P1.3 | 2 days |
| **Phase 3** | P2.1 + P2.2 + Docs | 1 day |
| **Total** | All tasks | **5 days** |

**Assumptions:**
- Decisions made quickly (Q1, Q2)
- No major blockers discovered
- Option A chosen for both Countdown and MixerView

**Adjusted Timeline (if Option C for Countdown):**
- **3 days** (skip P0.1, defer to Sprint 17)

---

## SIGNATURE

**DUPONT2 – UI Engineer JUCE**
FastDAW Sprint 16 UI Master Plan
Status: **READY FOR REVIEW**
Awaiting: Minh-Tam decisions on Q1, Q2, Q3

---

*End of Sprint 16 UI Master Plan*
