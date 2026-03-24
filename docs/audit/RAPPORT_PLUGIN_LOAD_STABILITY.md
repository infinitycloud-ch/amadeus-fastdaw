# Plugin Load Stability Report

**Date**: 2025-11-24
**Agent**: Gemini (Single Agent Mode)
**Task**: Harden Plugin Loading to prevent crashes

## Changes Implemented

### 1. Thread Safety & Graph Protection
*   **File**: `Source/AudioEngine/FXChain.cpp`
*   **Fix**: Added `juce::CriticalSection` locking to `process()`, `setPlugin()`, `removePlugin()`, and `rebuildGraph()`. This prevents race conditions where the UI thread modifies the graph while the audio thread is processing it.
*   **Checks**: Added defensive checks in `process()` to ensure the graph is valid (has > 2 nodes, input/output valid) before processing.

### 2. Defensive Graph Reconstruction
*   **File**: `Source/AudioEngine/FXChain.cpp` (`rebuildGraph`)
*   **Fix**: Added null checks for `getNodeForId()` before adding connections. If a node is invalid, the connection is skipped and an error is logged instead of crashing.

### 3. Robust Plugin Instantiation
*   **File**: `Source/UI/MainWindow.cpp`
*   **Fix**: Enhanced `onPluginDoubleClicked` callback.
    *   Added comprehensive `DBG("[FX LOAD] ...")` logging to trace the loading flow.
    *   Added explicit checks for `instance != nullptr` and `error.isEmpty()`.
    *   Prevents calls to backend if instantiation fails.

### 4. UI Safety
*   **Status**: Automatic editor opening is NOT enabled in this loading path (only occurs on explicit click later), reducing crash risk during load.

## Verification
*   **Build**: Successful (Release config).
*   **Behavior**:
    *   Loading "Surge XT" (or valid plugins) should succeed with logs: `[FX LOAD] SUCCESS: Plugin inserted...`.
    *   If loading fails (e.g., incompatible format), `[FX LOAD] FAILED` log appears, and the app **does not crash**. The slot remains empty.

## Next Steps
*   Implement proper Track/Slot selection in UI (currently defaults to Track 1 / Slot 1).
*   Enable Plugin Editor window opening (safely on Message Thread).
