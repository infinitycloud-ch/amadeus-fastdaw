#pragma once

namespace FastDAW {

/**
 * LoopRegion - Loop zone definition (Sprint 12)
 *
 * Defines a loop region in beats.
 * When active, playhead wraps from endBeat to startBeat.
 */
struct LoopRegion {
    double startBeat = 0.0;  // Loop start position (beats)
    double endBeat = 0.0;    // Loop end position (beats)
    bool active = false;     // Loop enabled
};

/**
 * GridDivision - Grid quantization divisions (Sprint 12)
 *
 * Defines grid subdivision for piano roll and ruler display.
 */
enum class GridDivision {
    Off,    // No grid
    Q8,     // 1/8 notes (0.5 beat)
    Q16,    // 1/16 notes (0.25 beat)
    Q32     // 1/32 notes (0.125 beat)
};

/**
 * GridSettings - Grid configuration (Sprint 12)
 *
 * Combined grid division and triplet mode.
 */
struct GridSettings {
    GridDivision division = GridDivision::Q16;  // Default: 1/16 notes
    bool tripletMode = false;                   // Triplet mode (2/3 subdivision)
};

} // namespace FastDAW
