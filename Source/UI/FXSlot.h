#pragma once

#include <JuceHeader.h>
#include "Theme.h"
#include "PluginWindow.h"

namespace FastDAW
{
    /**
     * FXSlot - Single FX slot with visual states
     *
     * Sprint 5:
     * - Three visual states: Empty, Active, Bypassed
     * - Mouse interactions:
     *   * Click: Open/close plugin window
     *   * Shift-Click: Toggle bypass (if plugin loaded)
     *   * Right-Click: Remove plugin (if plugin loaded)
     *
     * Visual states:
     * - Empty: Gray square with "+" icon
     * - Active: Orange square with plugin name
     * - Bypassed: Pale orange with strikethrough
     *
     * Size: 40x40px (configurable via Theme)
     */
    class FXSlot : public juce::Component
    {
    public:
        enum class SlotState
        {
            Empty,      // No plugin loaded (gray)
            Active,     // Plugin loaded and active (orange)
            Bypassed    // Plugin loaded but bypassed (pale orange + strikethrough)
        };

        FXSlot(int slotIndex);
        ~FXSlot() override;

        // Plugin assignment
        void setPlugin(const juce::String& pluginName);
        void clearPlugin();
        bool hasPlugin() const;

        // State management
        void setBypass(bool bypassed);
        bool isBypassed() const;
        SlotState getState() const;

        // Window management
        void openPluginWindow();
        void closePluginWindow();
        bool isWindowOpen() const;

        // Component overrides
        void paint(juce::Graphics& g) override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseUp(const juce::MouseEvent& e) override;

        // Callbacks
        std::function<void(int slotIndex)> onSlotClicked;
        std::function<void(int slotIndex)> onBypassToggled;
        std::function<void(int slotIndex)> onRemoveRequested;

    private:
        int slotIndex;
        SlotState state;
        juce::String pluginName;
        bool bypassed;

        std::unique_ptr<PluginWindow> pluginWindow;

        // Drawing helpers
        void drawEmptySlot(juce::Graphics& g);
        void drawActiveSlot(juce::Graphics& g);
        void drawBypassedSlot(juce::Graphics& g);

        // Window callback
        void handleWindowClosed();

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FXSlot)
    };
}
