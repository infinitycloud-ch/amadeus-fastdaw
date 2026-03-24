# Plugin Hosting Report - Sprint 21

**Date**: 2025-11-24
**Agent**: Gemini (Single Agent Mode)
**Task**: Implement VST3/AU Plugin Hosting

## Architecture

### Backend
*   **PluginScanner**: New component in `Source/AudioEngine`. Uses JUCE `AudioPluginFormatManager` and `KnownPluginList` to scan and cache plugins (VST3/AU).
*   **FXChain**: Updated `TrackEngine` to utilize `FXChain` (audio processor graph) properly.
*   **AudioEngine**: Added `PluginScanner` instance and methods to manage FX (`setFXPlugin`, `getFXPlugin`, `setFXBypass`, etc.).

### Frontend
*   **PluginBrowser**: Fully wired to `PluginScanner`. Lists real installed plugins instead of fake data.
*   **FXSlot**: Connected via `MainWindow` logic.
    *   Click on empty slot -> Opens Plugin Browser.
    *   Double-click plugin -> Loads into track/slot.
    *   (Editor opening requires further UI wiring but backend supports it via `getFXPlugin`).

### Persistence
*   **StateManager**: Updated to save/load FX chains.
    *   Captures plugin ID, name, and full state (base64).
    *   Restores plugins async on project load.

## Files Modified
*   `Source/AudioEngine/AudioEngine.h` / `.cpp`
*   `Source/UI/PluginBrowser.h` / `.cpp`
*   `Source/UI/MainWindow.cpp`
*   `Source/Core/StateManager.cpp`

## Limitations & Next Steps
*   **Automation**: No parameter automation yet.
*   **UI Refinement**: Plugin Editor window opening is basic (placeholder or requires `getEditor`).
*   **Routing**: Fixed series chain (Input -> FX1..4 -> Output). No parallel routing.
*   **Scanning**: Scan is blocking or on-demand. Should be background thread in future.
