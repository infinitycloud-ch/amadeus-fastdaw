#include "PluginWindow.h"

namespace FastDAW
{
    PluginWindow::PluginWindow(juce::AudioProcessor* processor, const juce::String& title)
        : DocumentWindow(title,
                        Theme::getBackgroundDark(),
                        DocumentWindow::closeButton | DocumentWindow::minimiseButton),
          activeProcessor(processor)
    {
        setUsingNativeTitleBar(true);

        if (activeProcessor)
        {
            // Create the plugin's custom editor
            if (auto* editor = activeProcessor->createEditorIfNeeded())
            {
                setContentOwned(editor, true);
            }
            else
            {
                // Fallback if no editor (generic param view could go here)
                juce::Label* label = new juce::Label();
                label->setText("No GUI available for this plugin.", juce::dontSendNotification);
                label->setColour(juce::Label::textColourId, juce::Colours::white);
                label->setSize(300, 100);
                setContentOwned(label, true);
            }
        }

        setResizable(true, true); // Allow resizing if plugin supports it

        // Position window lower on screen so user can freely move/resize it
        const int startY = 100;
        const int startX = 200;

        int w = getWidth();
        int h = getHeight();

        setBounds(startX, startY, w, h);

        setVisible(true);
    }

    PluginWindow::~PluginWindow()
    {
        // Content component (editor) is deleted automatically by DocumentWindow
    }

    void PluginWindow::closeButtonPressed()
    {
        if (onWindowClosed)
            onWindowClosed();
            
        // We don't delete ourselves here; owner (FXSlot) will delete us
        // But to be safe, we can hide
        setVisible(false);
    }
}
