#include "PianoRollNotesRenderer.h"
#include "ThemeManager.h"
#include "SMuFLFont.h"

#include <vector>
#include <set> // SPRINT 41: For beamed notes tracking

namespace FastDAW
{
    // Piano Roll Color Themes (5 variants)
    namespace
    {
        // Helper alias for the enum type defined in the class
        using NT = PianoRollNotesRenderer::NoteType;

        // SPRINT 43: Distinct colors per track for Overlays
        static const juce::Colour trackPalette[] = {
            juce::Colour(0xFF4488FF), // 0: Royal Blue
            juce::Colour(0xFF00E7FF), // 1: Cyan
            juce::Colour(0xFF7CFF4F), // 2: Lime Green
            juce::Colour(0xFFFFD700), // 3: Gold
            juce::Colour(0xFFD400FF), // 4: Magenta
            juce::Colour(0xFFFF80A0)  // 5: Pink
        };

        // SPRINT 43: "Vintage Matte" palette for Mozart Theme
        static const juce::Colour mozartMattePalette[] = {
            juce::Colour(0xFF4A6B8A), // 0: Matte Royal Blue
            juce::Colour(0xFF4A8A84), // 1: Matte Cyan/Teal
            juce::Colour(0xFF5E8A4A), // 2: Matte Green
            juce::Colour(0xFF8A764A), // 3: Matte Gold/Ochre
            juce::Colour(0xFF6B4A8A), // 4: Matte Violet
            juce::Colour(0xFF8A4A6B)  // 5: Matte Pink/Rose
        };

        static juce::Colour getOverlayColorForTrack(int trackIndex, int velocity, PianoRollColorTheme theme)
        {
            if (theme == PianoRollColorTheme::MOZART) {
                // SPRINT 43: Use vintage matte colors for Mozart overlays
                juce::Colour base = mozartMattePalette[trackIndex % 6];
                return base.withAlpha(0.9f); // Slightly transparent ink look
            }

            // Use trackIndex (modulo 6) to pick a consistent color
            juce::Colour base = trackPalette[trackIndex % 6];
            juce::Colour finalColor;

            // Apply Velocity Scaling
            if (velocity <= 60)       finalColor = base.darker(0.3f);
            else if (velocity <= 100) finalColor = base;
            else                      finalColor = base.brighter(0.2f);

            // Slight transparency for overlay
            return finalColor.withAlpha(0.85f);
        }

        // Static helper implementation of getNoteType
        // Note: It returns the public enum type from the class
        static NT getNoteType(double durationBeats)
        {
            // A more standard implementation of note type quantization
            if (durationBeats >= 3.8) return NT::Whole;       // ~Whole note
            if (durationBeats >= 1.9) return NT::Half;        // ~Half note
            if (durationBeats >= 0.9) return NT::Quarter;     // ~Quarter note
            if (durationBeats >= 0.45) return NT::Eighth;      // ~Eighth note
            if (durationBeats >= 0.2) return NT::Sixteenth;   // ~Sixteenth note
            
            return NT::Sixteenth; // Default to shortest for very fast notes
        }

        // VECTOR GRAPHICS HELPER
        static void drawVectorNotehead(juce::Graphics& g, float x, float y, float width, float height, bool isFilled, juce::Colour color)
        {
            juce::Path notehead;
            notehead.addEllipse(-width / 2.0f, -height / 2.0f, width, height);
            
            // Rotate -20 degrees + Slight Shear for organic look
            juce::AffineTransform transform = juce::AffineTransform::shear(-0.2f, 0.0f)
                                                .rotated(-0.35f)
                                                .translated(x, y);
            
            notehead.applyTransform(transform);
            
            g.setColour(color);
            if (isFilled)
                g.fillPath(notehead);
            else {
                juce::Path hollow;
                hollow.addEllipse(x - width/2.0f, y - height/2.0f, width, height);
                hollow.applyTransform(juce::AffineTransform::rotation(-0.2f, x, y));
                g.strokePath(hollow, juce::PathStrokeType(2.2f)); 
            }
        }

        // DRAW VECTOR RESTS
        static void drawVectorRest(juce::Graphics& g, float x, float y, NT type, juce::Colour color)
        {
            juce::Path p;
            g.setColour(color);

            if (type == NT::Quarter) // Soupir
            {
                p.startNewSubPath(x - 4, y - 10);
                p.lineTo(x + 4, y - 4);
                p.lineTo(x - 4, y + 4);
                p.quadraticTo(x + 2, y + 8, x, y + 12);
                p.quadraticTo(x - 4, y + 10, x - 2, y + 14);
                g.strokePath(p, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            else if (type == NT::Eighth) // Demi-soupir
            {
                g.fillEllipse(x - 3, y - 12, 5, 5);
                p.startNewSubPath(x - 1, y - 10);
                p.quadraticTo(x + 4, y - 8, x + 2, y + 5);
                p.lineTo(x - 2, y + 12);
                g.strokePath(p, juce::PathStrokeType(2.0f));
            }
            else if (type == NT::Sixteenth) // Quart de soupir
            {
                g.fillEllipse(x - 3, y - 14, 4, 4);
                g.fillEllipse(x - 3, y - 6, 4, 4);
                juce::Path s;
                s.startNewSubPath(x - 1, y - 12);
                s.quadraticTo(x + 3, y - 10, x + 1, y - 4);
                s.lineTo(x - 2, y + 4);
                s.startNewSubPath(x - 1, y - 4);
                s.quadraticTo(x + 3, y - 2, x + 1, y + 4);
                s.lineTo(x - 2, y + 12);
                g.strokePath(s, juce::PathStrokeType(1.8f));
            }
        }
    }

    PianoRollNotesRenderer::PianoRollNotesRenderer(PianoRollStaffRenderer* staff)
        : staffRenderer(staff)
        , mainTrackIndex(0)
        , currentTheme(PianoRollColorTheme::FIRE)
    {
        // NOTE: Keep opaque=true (default) for notes to render correctly
        // Transparency is handled by GridRenderer's background, not NotesRenderer
    }

    // DRAWING HELPERS IMPLEMENTATION BEFORE PAINT

    void PianoRollNotesRenderer::drawBeamSegment(juce::Graphics& g, float x1, float y1, float x2, float y2, float beamWidth, juce::Colour color)
    {
        juce::Path p;
        p.startNewSubPath(x1, y1);
        p.lineTo(x2, y2);
        p.lineTo(x2, y2 + beamWidth);
        p.lineTo(x1, y1 + beamWidth);
        p.closeSubPath();
        
        g.setColour(color);
        g.fillPath(p);
    }

    void PianoRollNotesRenderer::drawBeams(juce::Graphics& g, const std::vector<PianoRollNote>& notes, int trackIndex)
    {
        if (notes.empty()) return;

        std::vector<const PianoRollNote*> currentGroup;
        
        auto flushGroup = [&](const std::vector<const PianoRollNote*>& group) {
            if (group.size() < 2) return;

            // Calculate Stem Direction (Average pitch relative to middle line B4=71)
            float avgPitch = 0.0f;
            for (auto* n : group) avgPitch += n->noteNumber;
            avgPitch /= group.size();
            bool stemUp = (avgPitch < 71.0f); // Below B4 -> Stem Up

            // Calculate beam Y positions
            float startX = (float)staffRenderer->getXAtBeat(group.front()->startBeat);
            float endX = (float)staffRenderer->getXAtBeat(group.back()->startBeat);
            
            // FIXED: Prevent vertical beams for chords (notes at same time)
            if (std::abs(endX - startX) < 1.0f) return;

            // Offset for stem attachment
            float stemXOffset = stemUp ? 3.5f : -3.5f;
            startX += stemXOffset;
            endX += stemXOffset;

            // Get Y positions of noteheads (using track index for multi-staff support)
            int grpTrackIdx = group.front()->trackIndex;
            
            // SPRINT 43 FIX: Find correct anchor notes for chords/intervals
            // For Stem Up, anchor to Highest Pitch (Lowest Y).
            // For Stem Down, anchor to Lowest Pitch (Highest Y).
            const PianoRollNote* startAnchor = group.front();
            const PianoRollNote* endAnchor = group.back();
            
            // Find extreme notes at start and end times
            for (auto* n : group) {
                if (std::abs(n->startBeat - group.front()->startBeat) < 0.01) {
                    if (stemUp) {
                        if (n->noteNumber > startAnchor->noteNumber) startAnchor = n;
                    } else {
                        if (n->noteNumber < startAnchor->noteNumber) startAnchor = n;
                    }
                }
                if (std::abs(n->startBeat - group.back()->startBeat) < 0.01) {
                    if (stemUp) {
                        if (n->noteNumber > endAnchor->noteNumber) endAnchor = n;
                    } else {
                        if (n->noteNumber < endAnchor->noteNumber) endAnchor = n;
                    }
                }
            }

            float startHeadY = (float)staffRenderer->getNoteYPositionForTrack(startAnchor->noteNumber, grpTrackIdx);
            float endHeadY = (float)staffRenderer->getNoteYPositionForTrack(endAnchor->noteNumber, grpTrackIdx);

            // Stem length
            float stemHeight = 28.0f;
            
            // Beam Y start/end (Tips of stems)
            float startBeamY = stemUp ? (startHeadY - stemHeight) : (startHeadY + stemHeight);
            float endBeamY = stemUp ? (endHeadY - stemHeight) : (endHeadY + stemHeight);
            
            // Flatten slope if too steep (esthetic adjustment)
            // float slope = 0.0f;
            // if (std::abs(endX - startX) > 0.1f) slope = (endBeamY - startBeamY) / (endX - startX);
            
            // SPRINT 43 FIX: Don't force horizontal beams for steep slopes.
            // Allow the beam to follow the musical contour (arpeggios).
            /* 
            if (std::abs(slope) > 0.5f) {
                float avgY = (startBeamY + endBeamY) * 0.5f;
                startBeamY = avgY; 
                endBeamY = avgY;
            }
            */

            // SPRINT 43 FIX: Correct Color for Beams (Main vs Overlay)
            // Previously hardcoded to getNoteColorForVelocity (Main Theme)
            juce::Colour beamColor;
            if (trackIndex == mainTrackIndex) {
                 beamColor = getNoteColorForVelocity(group.front()->velocity);
            } else {
                 beamColor = getOverlayColorForTrack(trackIndex, group.front()->velocity, currentTheme);
            }

            // Draw Main Beam (8th)
            drawBeamSegment(g, startX, startBeamY, endX, endBeamY, 4.0f, beamColor);

            // Draw Stems connecting to beam
            g.setColour(beamColor);
            
            for (auto* n : group) {
                beamedNotes.insert(n); // SPRINT 41: Mark as beamed to disable flags
                float nx = (float)staffRenderer->getXAtBeat(n->startBeat) + stemXOffset;
                float ny_head = (float)staffRenderer->getNoteYPositionForTrack(n->noteNumber, grpTrackIdx);
                
                // Interpolate beam Y at this x
                float progress = 0.0f;
                if (std::abs(endX - startX) > 0.1f) {
                    progress = (nx - startX) / (endX - startX);
                }
                float beamYAtNote = startBeamY + (endBeamY - startBeamY) * progress;
                
                // Draw stem from head to beam
                // FIXED: Extend stem slightly into notehead to avoid gaps (Triplets issue)
                float overlap = stemUp ? 4.0f : -4.0f;
                g.drawLine(nx, ny_head + overlap, nx, beamYAtNote, 1.5f);
            }
            
            // Draw Secondary Beams (16th)
            float beamGap = stemUp ? 6.0f : -6.0f;
            
            for (size_t i = 0; i < group.size() - 1; ++i) {
                if (group[i]->durationBeats <= 0.30 && group[i+1]->durationBeats <= 0.30) {
                    // Draw short beam segment
                    float x1 = (float)staffRenderer->getXAtBeat(group[i]->startBeat) + stemXOffset;
                    float x2 = (float)staffRenderer->getXAtBeat(group[i+1]->startBeat) + stemXOffset;
                    
                    float progress1 = 0.0f; 
                    if (std::abs(endX - startX) > 0.1f) progress1 = (x1 - startX) / (endX - startX);
                    
                    float y1 = startBeamY + (endBeamY - startBeamY) * progress1 + beamGap;
                    
                    float progress2 = 0.0f;
                    if (std::abs(endX - startX) > 0.1f) progress2 = (x2 - startX) / (endX - startX);
                    
                    float y2 = startBeamY + (endBeamY - startBeamY) * progress2 + beamGap;
                    
                    // SPRINT 43: Correct color for secondary beams
                    juce::Colour segColor;
                    if (trackIndex == mainTrackIndex) segColor = getNoteColorForVelocity(group[i]->velocity);
                    else segColor = getOverlayColorForTrack(trackIndex, group[i]->velocity, currentTheme);

                    drawBeamSegment(g, x1, y1, x2, y2, 4.0f, segColor);
                }
            }
        };

        for (size_t i = 0; i < notes.size(); ++i)
        {
            const auto& note = notes[i];
            if (note.trackIndex != trackIndex) continue;
            
            if (note.durationBeats > 0.6) {
                flushGroup(currentGroup);
                currentGroup.clear();
                continue;
            }

            if (currentGroup.empty()) {
                currentGroup.push_back(&note);
            } else {
                int currentBeatIdx = (int)note.startBeat;
                int prevBeatIdx = (int)currentGroup.back()->startBeat;
                bool closeEnough = (note.startBeat - currentGroup.back()->startBeat) < 0.6;

                if (currentBeatIdx == prevBeatIdx && closeEnough) {
                    currentGroup.push_back(&note);
                } else {
                    flushGroup(currentGroup);
                    currentGroup.clear();
                    currentGroup.push_back(&note);
                }
            }
        }
        flushGroup(currentGroup); // Flush last
    }

    void PianoRollNotesRenderer::drawAutoRests(juce::Graphics& g, const std::vector<PianoRollNote>& notes, int trackIndex)
    {
        if (notes.empty()) return;
        
        double lastEndBeat = 0.0;
        
        for (const auto& note : notes)
        {
            if (note.trackIndex != trackIndex) continue;
            
            double gap = note.startBeat - lastEndBeat;
            double currentPos = lastEndBeat;
            
            while (gap >= 0.24) { 
                NoteType restType = NoteType::Other;
                double restDur = 0;
                
                if (gap >= 1.0 && std::abs(std::fmod(currentPos, 1.0)) < 0.01) {
                    restType = NoteType::Quarter; restDur = 1.0;
                }
                else if (gap >= 0.5 && std::abs(std::fmod(currentPos, 0.5)) < 0.01) {
                    restType = NoteType::Eighth; restDur = 0.5;
                }
                else if (gap >= 0.25) {
                    restType = NoteType::Sixteenth; restDur = 0.25;
                }
                else {
                    currentPos += 0.25; gap -= 0.25; continue;
                }
                
                int x = staffRenderer->getXAtBeat(currentPos); 
                int y = staffRenderer->getNoteYPosition(71);
                
                drawVectorRest(g, (float)x + 10.0f, (float)y, restType, getNoteColorForVelocity(100).withAlpha(0.5f));
                
                currentPos += restDur;
                gap -= restDur;
            }
            lastEndBeat = note.startBeat + note.durationBeats;
        }
    }

    // DRAW RHYTHMIC MARKER
    void PianoRollNotesRenderer::drawRhythmicMarker(juce::Graphics& g, int x, int y, juce::Colour color, NoteType type, bool stemUp, bool isBeamed)
    {
        // 1. Draw Notehead (Vector)
        // SPRINT 42: Enlarge noteheads ("Agrandir un poil les boules")
        float noteWidth = 12.8f; // Was 11.0
        float noteHeight = 9.4f; // Was 8.0
        bool filled = (type != NoteType::Whole && type != NoteType::Half);
        
        if (type == NoteType::Whole) {
            noteWidth = 16.0f; 
            noteHeight = 10.5f;
        }
        else if (type == NoteType::Sixteenth) {
            // Reduced width for 16th but still larger than before
            noteWidth = 11.5f; 
        }

        drawVectorNotehead(g, (float)x, (float)y, noteWidth, noteHeight, filled, color);

        if (type == NoteType::Whole) return;

        // 2. Draw Stem (Vector Line)
        // SPRINT 42 FIX: Only draw stem here if NOT beamed. 
        // If beamed, the stem is drawn by drawBeams() with correct length to reach the beam.
        float stemX = stemUp ? ((float)x + 3.5f) : ((float)x - 3.5f);
        float stemYStart = (float)y;
        // int stemHeight = 28; // Moved inside if block
        float stemYEnd = 0.0f; // Calculated below if needed

        if (!isBeamed)
        {
            int stemHeight = 28;
            stemYEnd = stemUp ? ((float)y - stemHeight) : ((float)y + stemHeight);

            g.setColour(color);
            g.drawLine(stemX, stemYStart, stemX, stemYEnd, 1.5f); 
        }
        else
        {
             // For flagged logic below, we might need stemYEnd anchor?
             // But flags are only drawn if !isBeamed, so we are safe.
             // We do need stemX/stemYEnd for flags?
             // The flags block is: if (!isBeamed) { ... }
             // So actually we don't need to calculate stemYEnd if isBeamed.
        }

        // 3. Draw Flags (Vector Bezier Curves)
        // Enabled for isolated notes (Beams draw on top if present)
        int numFlags = 0;
        if (!isBeamed) // Only draw flags if not beamed
        {
            if (type == NoteType::Eighth) numFlags = 1;
            if (type == NoteType::Sixteenth) numFlags = 2;
            // Add 32nd/64th later if needed
        }

        if (numFlags > 0)
        {
            g.setColour(color); // Ensure color
            
            for (int i = 0; i < numFlags; ++i)
            {
                juce::Path flagPath;
                float spacing = 5.5f; // Gap between flags
                float yOff = i * spacing;
                
                float startX = stemX;
                float startY = stemUp ? (stemYEnd + yOff) : (stemYEnd - yOff);

                // Standard curved flag shape (Parallel)
                if (stemUp)
                {
                    // Flag goes down-right
                    // Control points tuned for elegant hook
                    flagPath.startNewSubPath(startX, startY);
                    flagPath.quadraticTo(startX + 8.0f, startY + 8.0f, startX + 1.0f, startY + 22.0f);
                }
                else
                {
                    // Flag goes up-right
                    flagPath.startNewSubPath(startX, startY);
                    flagPath.quadraticTo(startX + 8.0f, startY - 8.0f, startX + 1.0f, startY - 22.0f);
                }

                g.strokePath(flagPath, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved));
            }
        }
    }

    // COMPONENT DRAWING

    void PianoRollNotesRenderer::paint(juce::Graphics& g)
    {
        if (!staffRenderer) return;
        
        // SPRINT 41: Clear beamed status
        beamedNotes.clear();

        // Overlay Tracks
        for (size_t i = 0; i < overlayTracks.size(); ++i)
        {
            int overlayTrackIndex = overlayTracks[i];
            if (overlayTrackIndex == mainTrackIndex) continue; // Prevent double rendering if same track selected

            // SPRINT 43: Disable beams for overlay tracks to prevent visual clutter and "long stem" artifacts on chords
            drawBeams(g, notes, overlayTrackIndex); 
            
            for (const auto& note : notes) {
                if (note.trackIndex == overlayTrackIndex)
                    drawOverlayNote(g, note, static_cast<int>(i));
            }
        }

        // Second pass: Draw main track notes (on top)
        // drawAutoRests(g, notes, mainTrackIndex); // DISABLED: Too cluttered for Live Show (Sprint 32)
        drawBeams(g, notes, mainTrackIndex); // SPRINT 30: Beams for main track
        
        for (const auto& note : notes) {
            if (note.trackIndex == mainTrackIndex)
                drawMainTrackNote(g, note);
        }
    }

    void PianoRollNotesRenderer::setNotes(const std::vector<PianoRollNote>& newNotes) {
        if (notes == newNotes) return; // Optimization: Prevent unnecessary repaints
        notes = newNotes;
        repaint();
    }

    void PianoRollNotesRenderer::setMainTrackIndex(int trackIndex) {
        mainTrackIndex = trackIndex;
        repaint();
    }

    void PianoRollNotesRenderer::setOverlayTracks(const std::vector<int>& overlayIndices) {
        overlayTracks = overlayIndices;
        if (overlayTracks.size() > 3) overlayTracks.resize(3);
        repaint();
    }

    void PianoRollNotesRenderer::setColorTheme(PianoRollColorTheme theme) {
        currentTheme = theme;
        repaint();
    }

    void PianoRollNotesRenderer::setShowHoldLines(bool shouldShow)
    {
        showHoldLines = shouldShow;
        repaint();
    }

    juce::Colour PianoRollNotesRenderer::getNoteColorForVelocity(int velocity) const {
        switch (currentTheme) {
            case PianoRollColorTheme::FIRE:
                // SPRINT 43: Unified Red-Orange Fire. Solid normal, vivid/intense at high velocity.
                if (velocity <= 60) return juce::Colour(0xFFCC3300);  // Darker Red-Orange
                if (velocity <= 100) return juce::Colour(0xFFFF4500); // Normal Red-Orange
                return juce::Colour(0xFFFF8800);                      // Vivid Fire Orange (Intense)
            case PianoRollColorTheme::MATRIX:
                if (velocity <= 60) return juce::Colour(0xFF00FF00);
                if (velocity <= 100) return juce::Colour(0xFFAAFF00);
                return juce::Colour(0xFFFFAA00);
            case PianoRollColorTheme::OCEAN:
                if (velocity <= 60) return juce::Colour(0xFF0088FF);
                if (velocity <= 100) return juce::Colour(0xFF00CCFF);
                return juce::Colour(0xFFFFDD00);
            case PianoRollColorTheme::MOZART:
                return juce::Colour(0xFF000000);
            case PianoRollColorTheme::CYBER:
            default:
                if (velocity <= 60) return juce::Colour(0xFF00FFFF);
                if (velocity <= 100) return juce::Colour(0xFFFF00FF);
                return juce::Colour(0xFFFFA500);
        }
    }

    juce::Colour PianoRollNotesRenderer::getStaffLineColor() const {
        switch (currentTheme) {
            case PianoRollColorTheme::FIRE: return juce::Colour(0xFF665500);
            case PianoRollColorTheme::MATRIX: return juce::Colour(0xFF004400);
            case PianoRollColorTheme::OCEAN: return juce::Colour(0xFF003366);
            case PianoRollColorTheme::MOZART: return juce::Colour(0xFF4A3C28);
            case PianoRollColorTheme::CYBER: default: return juce::Colour(0xFF006666);
        }
    }

    void PianoRollNotesRenderer::drawMainTrackNote(juce::Graphics& g, const PianoRollNote& note) {
        int x = staffRenderer->getXAtBeat(note.startBeat);
        // SPRINT 39: Use Track-specific Y position
        int y = staffRenderer->getNoteYPositionForTrack(note.noteNumber, note.trackIndex);
        juce::Colour mainColor = getNoteColorForVelocity(note.velocity);
        
        NoteType type = getNoteType(note.durationBeats);

        // SPRINT 42 FIX: Prevent "Morphing" visual artifact. 
        if (note.isActive && (type == NT::Sixteenth || type == NT::Eighth)) {
            type = NT::Quarter;
        }
        
        bool stemUp;
        if (note.noteNumber >= 59) stemUp = (note.noteNumber < 71);
        else stemUp = (note.noteNumber < 50);

        // SPRINT 40: Hold Line (Voice Leading)
        if (showHoldLines)
        {
            // Draw a horizontal line from notehead to indicate held duration
            int xEnd = staffRenderer->getXAtBeat(note.startBeat + note.durationBeats);
            if (xEnd > x + 8) { // Only if visible length
                // SPRINT 42: "Trait de liaison" very thin and subtle
                g.setColour(mainColor.withAlpha(0.5f)); // More transparent
                g.drawLine((float)x, (float)y, (float)xEnd, (float)y, 0.8f); // Very thin
            }
        }

        drawRhythmicMarker(g, x + 6, y, mainColor, type, stemUp, beamedNotes.count(&note) > 0);
    }

    void PianoRollNotesRenderer::drawOverlayNote(juce::Graphics& g, const PianoRollNote& note, int /*overlayIndex*/) {
        int x = staffRenderer->getXAtBeat(note.startBeat);
        // SPRINT 39: Use Track-specific Y position
        int y = staffRenderer->getNoteYPositionForTrack(note.noteNumber, note.trackIndex);
        
        // SPRINT 43: Use centralized Overlay Color Logic
        juce::Colour overlayColor = getOverlayColorForTrack(note.trackIndex, note.velocity, currentTheme);
        
        NoteType type = getNoteType(note.durationBeats);
        
        bool stemUp;
        if (note.noteNumber >= 59) stemUp = (note.noteNumber < 71);
        else stemUp = (note.noteNumber < 50);

        // SPRINT 40: Hold Line (Voice Leading)
        if (showHoldLines)
        {
            int xEnd = staffRenderer->getXAtBeat(note.startBeat + note.durationBeats);
            if (xEnd > x + 8) {
                // SPRINT 42: Thin/Subtle
                g.setColour(overlayColor.withAlpha(0.5f));
                g.drawLine((float)x, (float)y, (float)xEnd, (float)y, 0.8f);
            }
        }

        drawRhythmicMarker(g, x + 6, y, overlayColor, type, stemUp, beamedNotes.count(&note) > 0); // SPRINT 42 FIX: Respect beaming for overlays too
    }
}
