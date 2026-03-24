#pragma once

#include <JuceHeader.h>
#include "Theme.h"

namespace FastDAW
{
    /**
     * PluginWindow - Floating window for plugin editor
     *
     * Sprint 22:
     * - Wraps the real AudioProcessorEditor
     * - Auto-resizes to fit plugin GUI
     */
    class PluginWindow : public juce::DocumentWindow
    {
    public:
        PluginWindow(juce::AudioProcessor* processor, const juce::String& title);
        ~PluginWindow() override;

        // DocumentWindow overrides
        void closeButtonPressed() override;

        // Callback for close event
        std::function<void()> onWindowClosed;

    private:
        juce::AudioProcessor* activeProcessor; // Reference only

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginWindow)
    };
}
