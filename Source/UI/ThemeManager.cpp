#include "ThemeManager.h"

namespace FastDAW
{
    //==============================================================================
    // CyberpunkLookAndFeel Implementation - Sprint 52
    //==============================================================================

    CyberpunkLookAndFeel::CyberpunkLookAndFeel()
    {
        // Set default colors from theme
        setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF0D1118));
        setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF0D1118));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xFF00E7FF));
    }

    void CyberpunkLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                                     juce::Button& button,
                                                     const juce::Colour& backgroundColour,
                                                     bool isMouseOverButton,
                                                     bool isButtonDown)
    {
        auto bounds = button.getLocalBounds().toFloat();

        // ANGULAR - No rounded corners! (cornerRadius = 0)
        // Cyberpunk 2077 style: hard edges, sharp corners

        // Background color with hover/pressed states
        juce::Colour bgColor = backgroundColour;

        if (isButtonDown)
        {
            bgColor = bgColor.brighter(0.2f);
        }
        else if (isMouseOverButton)
        {
            bgColor = bgColor.brighter(0.1f);
        }

        // Fill with SHARP rectangle (no rounded corners)
        g.setColour(bgColor);
        g.fillRect(bounds.reduced(1.0f));

        // NEON BORDER - Angular style
        // Cyberpunk look: bright border on hover/pressed
        juce::Colour borderColor = juce::Colour(0xFF333333);  // Default subtle border

        if (isButtonDown)
        {
            borderColor = juce::Colour(0xFFFFD800);  // Yellow when pressed
        }
        else if (isMouseOverButton)
        {
            borderColor = juce::Colour(0xFF00E7FF);  // Cyan on hover
        }

        g.setColour(borderColor);
        g.drawRect(bounds, 1.5f);  // SHARP rectangle border

        // Optional: Add "cut corner" effect for cyberpunk look
        // Small triangle cut from top-right corner
        if (bounds.getWidth() > 60 && bounds.getHeight() > 20)
        {
            float cutSize = 6.0f;
            juce::Path cutCorner;
            cutCorner.startNewSubPath(bounds.getRight(), bounds.getY());
            cutCorner.lineTo(bounds.getRight() - cutSize, bounds.getY());
            cutCorner.lineTo(bounds.getRight(), bounds.getY() + cutSize);
            cutCorner.closeSubPath();

            g.setColour(juce::Colour(0xFF05070A));  // Match window background
            g.fillPath(cutCorner);

            // Draw diagonal line for the cut
            g.setColour(borderColor);
            g.drawLine(bounds.getRight() - cutSize, bounds.getY(),
                      bounds.getRight(), bounds.getY() + cutSize, 1.5f);
        }
    }

    void CyberpunkLookAndFeel::drawButtonText(juce::Graphics& g,
                                               juce::TextButton& button,
                                               bool isMouseOverButton,
                                               bool isButtonDown)
    {
        auto font = juce::FontOptions(14.0f, juce::Font::bold);
        g.setFont(font);

        // Text color - brighter on hover
        juce::Colour textColor = button.findColour(juce::TextButton::textColourOffId);

        if (isMouseOverButton || isButtonDown)
        {
            textColor = textColor.brighter(0.3f);
        }

        g.setColour(textColor);

        // Draw text slightly offset for cut corner
        auto bounds = button.getLocalBounds();
        if (bounds.getWidth() > 60)
        {
            bounds.removeFromRight(4);  // Account for cut corner
        }

        g.drawText(button.getButtonText(), bounds, juce::Justification::centred, true);
    }

    void CyberpunkLookAndFeel::drawComboBox(juce::Graphics& g,
                                            int width, int height,
                                            bool isButtonDown,
                                            int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                                            juce::ComboBox& box)
    {
        auto bounds = juce::Rectangle<float>(0, 0, (float)width, (float)height);

        // ANGULAR background (no rounded corners)
        juce::Colour bgColor = box.findColour(juce::ComboBox::backgroundColourId);
        if (isButtonDown)
            bgColor = bgColor.brighter(0.1f);

        g.setColour(bgColor);
        g.fillRect(bounds.reduced(1.0f));

        // Border
        juce::Colour borderColor = isButtonDown ? juce::Colour(0xFFFFD800) : juce::Colour(0xFF00E7FF);
        g.setColour(borderColor.withAlpha(0.5f));
        g.drawRect(bounds, 1.0f);

        // Arrow indicator (angular, not rounded)
        auto arrowZone = bounds.removeFromRight(20.0f).reduced(6.0f);
        juce::Path arrow;
        arrow.startNewSubPath(arrowZone.getX(), arrowZone.getCentreY() - 3);
        arrow.lineTo(arrowZone.getCentreX(), arrowZone.getCentreY() + 3);
        arrow.lineTo(arrowZone.getRight(), arrowZone.getCentreY() - 3);

        g.setColour(juce::Colour(0xFF00E7FF));
        g.strokePath(arrow, juce::PathStrokeType(2.0f));
    }

    //==============================================================================
    // ThemeManager Implementation
    //==============================================================================

    // Static member definitions
    ThemeId ThemeManager::currentTheme = ThemeId::Cyberpunk;
    ThemePalette ThemeManager::paperPalette;
    ThemePalette ThemeManager::cyberpunkPalette;
    std::unique_ptr<CyberpunkLookAndFeel> ThemeManager::lookAndFeel;

    void ThemeManager::initialise()
    {
        initialisePaperPalette();
        initialiseCyberpunkPalette();

        // Sprint 52: Create and apply global LookAndFeel
        lookAndFeel = std::make_unique<CyberpunkLookAndFeel>();
        juce::LookAndFeel::setDefaultLookAndFeel(lookAndFeel.get());
    }

    void ThemeManager::initialisePaperPalette()
    {
        // PAPER THEME - ÉPOQUE MOZART / VIEUX PAPIER ANCIEN (18ème siècle)
        // Look véritablement vintage : sépia, parchemin usé, encre brune
        // Contraste fort avec le thème Cyberpunk moderne

        // FONDAMENTAUX - Parchemin vieilli / Sépia
        paperPalette.colors[static_cast<int>(ColorToken::WindowBackground)]    = juce::Colour(0xFFD4C4A8);  // Parchemin vieilli (sépia moyen)
        paperPalette.colors[static_cast<int>(ColorToken::PanelBackground)]     = juce::Colour(0xFFE8DCC8);  // Papier ancien légèrement plus clair
        paperPalette.colors[static_cast<int>(ColorToken::PanelBorder)]         = juce::Colour(0xFF5C4A32);  // Brun foncé (bordures bois/cuir)

        // TEXTES - Encre brune manuscrite (pas noir pur)
        paperPalette.colors[static_cast<int>(ColorToken::TextPrimary)]         = juce::Colour(0xFF3D2B1F);  // Brun foncé (encre sépia)
        paperPalette.colors[static_cast<int>(ColorToken::TextSecondary)]       = juce::Colour(0xFF6B5344);  // Brun moyen (encre passée)

        // ACCENTS - Or/Laiton et Rouge bordeaux (style baroque)
        paperPalette.colors[static_cast<int>(ColorToken::AccentPrimary)]       = juce::Colour(0xFFC9A227);  // Or vieilli / Laiton
        paperPalette.colors[static_cast<int>(ColorToken::AccentSecondary)]     = juce::Colour(0xFF8B2323);  // Rouge bordeaux (cire à cacheter)

        // ÉTATS - Tons chauds vieillis
        paperPalette.colors[static_cast<int>(ColorToken::Warning)]             = juce::Colour(0xFFB8860B);  // Or foncé (DarkGoldenrod)
        paperPalette.colors[static_cast<int>(ColorToken::Record)]              = juce::Colour(0xFF8B0000);  // Rouge sang séché

        // VU METERS - Sépia dégradé (pas de couleurs modernes)
        paperPalette.colors[static_cast<int>(ColorToken::MeterGreen)]          = juce::Colour(0xFF8B7355);  // Brun clair
        paperPalette.colors[static_cast<int>(ColorToken::MeterYellow)]         = juce::Colour(0xFF705840);  // Brun moyen
        paperPalette.colors[static_cast<int>(ColorToken::MeterRed)]            = juce::Colour(0xFF5C4033);  // Brun foncé

        // LOOP CELLS - Style partition ancienne
        paperPalette.colors[static_cast<int>(ColorToken::LoopCellActive)]      = juce::Colour(0xFFC9A227);  // Or (actif)
        paperPalette.colors[static_cast<int>(ColorToken::LoopCellIdle)]        = juce::Colour(0xFFCBBD9E);  // Parchemin usé

        // FADERS - Bois et cuir
        paperPalette.colors[static_cast<int>(ColorToken::FaderTrack)]          = juce::Colour(0xFFC4B896);  // Parchemin foncé
        paperPalette.colors[static_cast<int>(ColorToken::FaderThumb)]          = juce::Colour(0xFF5C4A32);  // Bois foncé

        // PIANO ROLL - Partition manuscrite
        paperPalette.colors[static_cast<int>(ColorToken::PianoRollBackground)] = juce::Colour(0xFFE8DCC8);  // Papier ancien
        paperPalette.colors[static_cast<int>(ColorToken::PianoRollGridLine)]   = juce::Colour(0xFF9C8B73);  // Lignes brunes fines
        paperPalette.colors[static_cast<int>(ColorToken::PianoRollNote)]       = juce::Colour(0xFF3D2B1F);  // Notes encre brune
        paperPalette.colors[static_cast<int>(ColorToken::PianoRollNoteBright)] = juce::Colour(0xFFC9A227);  // Notes dorées (sélection)

        // BOUTONS - Parchemin avec bordure cuir
        paperPalette.colors[static_cast<int>(ColorToken::ButtonNormal)]        = juce::Colour(0xFFDACFB8);  // Parchemin clair
        paperPalette.colors[static_cast<int>(ColorToken::ButtonHover)]         = juce::Colour(0xFFE8DCC8);  // Parchemin hover
        paperPalette.colors[static_cast<int>(ColorToken::ButtonActive)]        = juce::Colour(0xFFC9A227);  // Or actif
    }

    void ThemeManager::initialiseCyberpunkPalette()
    {
        // CYBERPUNK 2077 OFFICIAL PALETTE - JAUNE DOMINANT
        cyberpunkPalette.colors[static_cast<int>(ColorToken::WindowBackground)]    = juce::Colour(0xFF05070A);  // Noir bleuté
        cyberpunkPalette.colors[static_cast<int>(ColorToken::PanelBackground)]     = juce::Colour(0xFF0D1118);  // Panel dark (slate)
        cyberpunkPalette.colors[static_cast<int>(ColorToken::PanelBorder)]         = juce::Colour(0xFF00E7FF);  // Cyan néon

        cyberpunkPalette.colors[static_cast<int>(ColorToken::TextPrimary)]         = juce::Colour(0xFFFFFFFF);  // Blanc pur
        cyberpunkPalette.colors[static_cast<int>(ColorToken::TextSecondary)]       = juce::Colour(0xFFA7B3C2);  // Gris clair

        cyberpunkPalette.colors[static_cast<int>(ColorToken::AccentPrimary)]       = juce::Colour(0xFFFFD800);  // JAUNE DOMINANT
        cyberpunkPalette.colors[static_cast<int>(ColorToken::AccentSecondary)]     = juce::Colour(0xFF00E7FF);  // Cyan néon

        cyberpunkPalette.colors[static_cast<int>(ColorToken::Warning)]             = juce::Colour(0xFFFF5E00);  // Orange néon
        cyberpunkPalette.colors[static_cast<int>(ColorToken::Record)]              = juce::Colour(0xFFFF0000);  // Rouge pur

        cyberpunkPalette.colors[static_cast<int>(ColorToken::MeterGreen)]          = juce::Colour(0xFF7CFF4F);  // Play green
        cyberpunkPalette.colors[static_cast<int>(ColorToken::MeterYellow)]         = juce::Colour(0xFFFFD800);  // Jaune
        cyberpunkPalette.colors[static_cast<int>(ColorToken::MeterRed)]            = juce::Colour(0xFFFF2A2A);  // Stop red

        cyberpunkPalette.colors[static_cast<int>(ColorToken::LoopCellActive)]      = juce::Colour(0xFFFFD800);  // JAUNE actif
        cyberpunkPalette.colors[static_cast<int>(ColorToken::LoopCellIdle)]        = juce::Colour(0xFF0D1118);  // Panel dark

        cyberpunkPalette.colors[static_cast<int>(ColorToken::FaderTrack)]          = juce::Colour(0xFF1A1F27);  // Panel light
        cyberpunkPalette.colors[static_cast<int>(ColorToken::FaderThumb)]          = juce::Colour(0xFF00E7FF);  // CYAN (pas jaune pour contraste)

        cyberpunkPalette.colors[static_cast<int>(ColorToken::PianoRollBackground)] = juce::Colour(0xFF05070A);  // Noir bleuté
        cyberpunkPalette.colors[static_cast<int>(ColorToken::PianoRollGridLine)]   = juce::Colour(0xFF00E7FF).withAlpha(0.2f);  // Cyan très faible
        cyberpunkPalette.colors[static_cast<int>(ColorToken::PianoRollNote)]       = juce::Colour(0xFF00E7FF);  // Cyan solide
        cyberpunkPalette.colors[static_cast<int>(ColorToken::PianoRollNoteBright)] = juce::Colour(0xFFFFD800);  // Jaune

        cyberpunkPalette.colors[static_cast<int>(ColorToken::ButtonNormal)]        = juce::Colour(0xFF0D1118);  // Panel dark
        cyberpunkPalette.colors[static_cast<int>(ColorToken::ButtonHover)]         = juce::Colour(0xFF1A1F27);  // Panel light
        cyberpunkPalette.colors[static_cast<int>(ColorToken::ButtonActive)]        = juce::Colour(0xFFFFD800);  // JAUNE actif
    }

    void ThemeManager::setTheme(ThemeId theme)
    {
        currentTheme = theme;
    }

    ThemeId ThemeManager::getTheme()
    {
        return currentTheme;
    }

    juce::Colour ThemeManager::getColor(ColorToken token)
    {
        const ThemePalette& palette = (currentTheme == ThemeId::Paper)
                                      ? paperPalette
                                      : cyberpunkPalette;

        return palette.colors[static_cast<int>(token)];
    }

} // namespace FastDAW
