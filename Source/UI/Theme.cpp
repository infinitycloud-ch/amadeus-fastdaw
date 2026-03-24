#include "Theme.h"
#include "ThemeManager.h"

namespace FastDAW
{
    // ========== STATIC INITIALIZATION ==========

    Theme::ThemeType Theme::currentTheme = Theme::ThemeType::ThemeDark;

    // ========== THEME DARK PALETTE ==========

    const juce::Colour Theme::ThemeDarkPalette::backgroundDark(0xff0a0a0a);
    const juce::Colour Theme::ThemeDarkPalette::backgroundMedium(0xff1a1a1a);
    const juce::Colour Theme::ThemeDarkPalette::backgroundLight(0xff2a2a2a);

    const juce::Colour Theme::ThemeDarkPalette::textColor(0xffe0e0e0);
    const juce::Colour Theme::ThemeDarkPalette::textColorDim(0xff808080);

    const juce::Colour Theme::ThemeDarkPalette::accentOrange(0xffff6600);
    const juce::Colour Theme::ThemeDarkPalette::accentCyan(0xff00ffff);

    const juce::Colour Theme::ThemeDarkPalette::mutedOrange(0xffff6600);
    const juce::Colour Theme::ThemeDarkPalette::soloYellow(0xffffcc00);
    const juce::Colour Theme::ThemeDarkPalette::armRed(0xffff3333);

    const juce::Colour Theme::ThemeDarkPalette::fxEmpty(0xff3a3a3a);
    const juce::Colour Theme::ThemeDarkPalette::fxActive(0xffff6600);
    const juce::Colour Theme::ThemeDarkPalette::fxBypass(0xffaa4400);

    const juce::Colour Theme::ThemeDarkPalette::vuGreen(0xff00ff00);
    const juce::Colour Theme::ThemeDarkPalette::vuYellow(0xffffff00);
    const juce::Colour Theme::ThemeDarkPalette::vuRed(0xffff0000);

    const juce::Colour Theme::ThemeDarkPalette::borderColor(0xff404040);

    // ========== THEME A4 PALETTE ==========

    const juce::Colour Theme::ThemeA4Palette::backgroundWarm(0xfff5f5dc);
    const juce::Colour Theme::ThemeA4Palette::backgroundPaper(0xffffffff);
    const juce::Colour Theme::ThemeA4Palette::backgroundWood(0xffd2b48c);

    const juce::Colour Theme::ThemeA4Palette::textColor(0xff2f2f2f);
    const juce::Colour Theme::ThemeA4Palette::textColorDim(0xff888888);

    const juce::Colour Theme::ThemeA4Palette::accentBrass(0xffb5a642);
    const juce::Colour Theme::ThemeA4Palette::accentWood(0xff8b4513);

    const juce::Colour Theme::ThemeA4Palette::mutedBrown(0xff8b4513);
    const juce::Colour Theme::ThemeA4Palette::soloGold(0xffdaa520);
    const juce::Colour Theme::ThemeA4Palette::armRed(0xffcd5c5c);

    const juce::Colour Theme::ThemeA4Palette::fxEmpty(0xffe0e0e0);
    const juce::Colour Theme::ThemeA4Palette::fxActive(0xffb5a642);
    const juce::Colour Theme::ThemeA4Palette::fxBypass(0xffc4b454);

    const juce::Colour Theme::ThemeA4Palette::vuGreen(0xff228b22);
    const juce::Colour Theme::ThemeA4Palette::vuYellow(0xffffd700);
    const juce::Colour Theme::ThemeA4Palette::vuRed(0xffcd5c5c);

    const juce::Colour Theme::ThemeA4Palette::borderColor(0xffa0a0a0);

    // ========== SPRINT 16: LOOP CELLS COLORS ==========

    const juce::Colour Theme::LoopCellColors::Stopped(0xff2a2a2a);     // Dark gray
    const juce::Colour Theme::LoopCellColors::Armed(0xffff4444);       // Red
    const juce::Colour Theme::LoopCellColors::Recording(0xffff0000);   // Bright red
    const juce::Colour Theme::LoopCellColors::Playing(0xffff8800);     // Orange
    const juce::Colour Theme::LoopCellColors::Waiting(0xffaa5500);     // Dim orange

    // ========== THEME MANAGEMENT ==========

    void Theme::setCurrentTheme(ThemeType type)
    {
        currentTheme = type;
        DBG("Theme changed to: " + juce::String(type == ThemeType::ThemeDark ? "ThemeDark" : "ThemeA4"));
    }

    Theme::ThemeType Theme::getCurrentTheme()
    {
        return currentTheme;
    }

    // ========== DYNAMIC COLOR GETTERS ==========
    // SPRINT UI: Bridge to ThemeManager when Paper theme is active

    juce::Colour Theme::getBackgroundDark()
    {
        // Use ThemeManager for Paper theme (vintage sépia)
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::PanelBackground);  // Papier ancien
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::backgroundDark
            : ThemeA4Palette::backgroundWarm;
    }

    juce::Colour Theme::getBackgroundMedium()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::WindowBackground);  // Parchemin
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::backgroundMedium
            : ThemeA4Palette::backgroundPaper;
    }

    juce::Colour Theme::getBackgroundLight()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::FaderTrack);  // Parchemin foncé
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::backgroundLight
            : ThemeA4Palette::backgroundWood;
    }

    juce::Colour Theme::getTextColor()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::TextPrimary);  // Encre brune
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::textColor
            : ThemeA4Palette::textColor;
    }

    juce::Colour Theme::getTextColorDim()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::TextSecondary);  // Brun moyen
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::textColorDim
            : ThemeA4Palette::textColorDim;
    }

    juce::Colour Theme::getAccentPrimary()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::AccentPrimary);  // Or vieilli
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::accentOrange
            : ThemeA4Palette::accentBrass;
    }

    juce::Colour Theme::getAccentSecondary()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::AccentSecondary);  // Rouge bordeaux
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::accentCyan
            : ThemeA4Palette::accentWood;
    }

    juce::Colour Theme::getMuteColor()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return juce::Colour(0xFF6B5344);  // Brun moyen (style sépia)
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::mutedOrange
            : ThemeA4Palette::mutedBrown;
    }

    juce::Colour Theme::getSoloColor()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::AccentPrimary);  // Or vieilli
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::soloYellow
            : ThemeA4Palette::soloGold;
    }

    juce::Colour Theme::getArmColor()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::AccentSecondary);  // Rouge bordeaux
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::armRed
            : ThemeA4Palette::armRed;
    }

    juce::Colour Theme::getFXEmptyColor()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::FaderTrack);  // Parchemin foncé
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::fxEmpty
            : ThemeA4Palette::fxEmpty;
    }

    juce::Colour Theme::getFXActiveColor()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::AccentPrimary);  // Or vieilli
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::fxActive
            : ThemeA4Palette::fxActive;
    }

    juce::Colour Theme::getFXBypassColor()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return juce::Colour(0xFFB8A050);  // Or foncé (bypass)
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::fxBypass
            : ThemeA4Palette::fxBypass;
    }

    juce::Colour Theme::getVUGreen()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::MeterGreen);  // Brun clair
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::vuGreen
            : ThemeA4Palette::vuGreen;
    }

    juce::Colour Theme::getVUYellow()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::MeterYellow);  // Brun moyen
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::vuYellow
            : ThemeA4Palette::vuYellow;
    }

    juce::Colour Theme::getVURed()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::MeterRed);  // Brun foncé
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::vuRed
            : ThemeA4Palette::vuRed;
    }

    juce::Colour Theme::getBorderColor()
    {
        if (ThemeManager::getTheme() == ThemeId::Paper) {
            return ThemeManager::getColor(ColorToken::PanelBorder);  // Brun foncé (bois/cuir)
        }
        return currentTheme == ThemeType::ThemeDark
            ? ThemeDarkPalette::borderColor
            : ThemeA4Palette::borderColor;
    }

    // ========== SPRINT 9: PIANO ROLL COLORS ==========

    juce::Colour Theme::getStaffLineColor()
    {
        return currentTheme == ThemeType::ThemeDark
            ? juce::Colour(0xff3a3a3a)  // Dark gray
            : juce::Colour(0xff000000);  // Black
    }

    juce::Colour Theme::getClefColor()
    {
        return currentTheme == ThemeType::ThemeDark
            ? juce::Colour(0xffffffff)  // White
            : juce::Colour(0xff000000);  // Black
    }

    juce::Colour Theme::getMeasureLineColor()
    {
        return currentTheme == ThemeType::ThemeDark
            ? juce::Colour(0xff555555)  // Medium gray
            : juce::Colour(0xffcccccc);  // Light gray
    }

    juce::Colour Theme::getPianoRollBackground()
    {
        return currentTheme == ThemeType::ThemeDark
            ? juce::Colour(0xff0f0f0f)  // Near black
            : juce::Colour(0xfff5f5f5);  // Off-white (paper)
    }

    juce::Colour Theme::getOverlayTrackColor(int trackIndex)
    {
        // 4 colors for overlay tracks (0-3)
        if (currentTheme == ThemeType::ThemeDark)
        {
            switch (trackIndex % 4)
            {
                case 0: return juce::Colour(0xff00ffff);  // Cyan
                case 1: return juce::Colour(0xffff00ff);  // Magenta
                case 2: return juce::Colour(0xffffff00);  // Yellow
                case 3: return juce::Colour(0xff00ff00);  // Green
                default: return juce::Colour(0xff00ffff);
            }
        }
        else  // ThemeA4
        {
            switch (trackIndex % 4)
            {
                case 0: return juce::Colour(0xff0066cc);  // Blue
                case 1: return juce::Colour(0xffcc0000);  // Red
                case 2: return juce::Colour(0xff009900);  // Green
                case 3: return juce::Colour(0xff9900cc);  // Purple
                default: return juce::Colour(0xff0066cc);
            }
        }
    }
}
