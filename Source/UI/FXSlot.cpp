#include "FXSlot.h"

namespace FastDAW
{
    FXSlot::FXSlot(int index)
        : slotIndex(index)
        , state(SlotState::Empty)
        , bypassed(false)
    {
        setSize(Theme::fxSlotSize, Theme::fxSlotSize);
    }

    FXSlot::~FXSlot()
    {
        closePluginWindow();
    }

    void FXSlot::setPlugin(const juce::String& name)
    {
        pluginName = name;
        state = SlotState::Active;
        bypassed = false;

        DBG("FXSlot " + juce::String(slotIndex) + ": Plugin set to '" + name + "'");
        repaint();
    }

    void FXSlot::clearPlugin()
    {
        pluginName = juce::String();
        state = SlotState::Empty;
        bypassed = false;

        closePluginWindow();

        DBG("FXSlot " + juce::String(slotIndex) + ": Plugin cleared");
        repaint();
    }

    bool FXSlot::hasPlugin() const
    {
        return state != SlotState::Empty;
    }

    void FXSlot::setBypass(bool shouldBypass)
    {
        if (!hasPlugin())
            return;

        bypassed = shouldBypass;
        state = bypassed ? SlotState::Bypassed : SlotState::Active;

        if (onBypassToggled)
            onBypassToggled(slotIndex);

        DBG("FXSlot " + juce::String(slotIndex) + ": Bypass = " + juce::String(bypassed ? "ON" : "OFF"));
        repaint();
    }

    bool FXSlot::isBypassed() const
    {
        return bypassed;
    }

    FXSlot::SlotState FXSlot::getState() const
    {
        return state;
    }

    void FXSlot::openPluginWindow()
    {
        // SPRINT 22: Window management moved to TrackMixerView (needs AudioEngine access)
        DBG("FXSlot: Window opening handled by TrackMixerView");
    }

    void FXSlot::closePluginWindow()
    {
        // SPRINT 22: Moved
    }

    bool FXSlot::isWindowOpen() const
    {
        return false;
    }

    void FXSlot::handleWindowClosed()
    {
        // SPRINT 22: Moved
    }

    void FXSlot::paint(juce::Graphics& g)
    {
        switch (state)
        {
            case SlotState::Empty:
                drawEmptySlot(g);
                break;

            case SlotState::Active:
                drawActiveSlot(g);
                break;

            case SlotState::Bypassed:
                drawBypassedSlot(g);
                break;
        }
    }

    void FXSlot::drawEmptySlot(juce::Graphics& g)
    {
        auto bounds = getLocalBounds();

        // Background
        g.setColour(Theme::getFXEmptyColor());
        g.fillRoundedRectangle(bounds.toFloat(), 4.0f);

        // Border
        g.setColour(Theme::getBorderColor());
        g.drawRoundedRectangle(bounds.toFloat().reduced(1.0f), 4.0f, 1.0f);

        // "+" icon
        g.setColour(Theme::getTextColorDim());
        g.setFont(juce::FontOptions(22.0f));
        g.drawText("+", bounds, juce::Justification::centred, false);
    }

    void FXSlot::drawActiveSlot(juce::Graphics& g)
    {
        auto bounds = getLocalBounds();

        // Background (orange/yellow)
        g.setColour(Theme::getFXActiveColor());
        g.fillRoundedRectangle(bounds.toFloat(), 4.0f);

        // Border
        g.setColour(Theme::getBorderColor());
        g.drawRoundedRectangle(bounds.toFloat().reduced(1.0f), 4.0f, 1.0f);

        // Plugin name (BLACK text on yellow background for readability)
        g.setColour(juce::Colours::black);
        g.setFont(juce::FontOptions(Theme::fontSizeSmall, juce::Font::bold));
        g.drawText(pluginName, bounds.reduced(4), juce::Justification::centred, true);

        // Small "B" button indicator (bypass available)
        g.setColour(Theme::getTextColorDim().withAlpha(0.5f));
        g.setFont(juce::FontOptions(10.0f));  // +2pt
        auto badgeBounds = bounds.removeFromBottom(12).removeFromRight(12);
        g.drawText("B", badgeBounds, juce::Justification::centred, false);
    }

    void FXSlot::drawBypassedSlot(juce::Graphics& g)
    {
        auto bounds = getLocalBounds();

        // Background (pale orange)
        g.setColour(Theme::getFXBypassColor());
        g.fillRoundedRectangle(bounds.toFloat(), 4.0f);

        // Border
        g.setColour(Theme::getBorderColor());
        g.drawRoundedRectangle(bounds.toFloat().reduced(1.0f), 4.0f, 1.0f);

        // Plugin name (dimmed)
        g.setColour(Theme::getTextColorDim());
        g.setFont(juce::FontOptions(Theme::fontSizeSmall));
        g.drawText(pluginName, bounds.reduced(4), juce::Justification::centred, true);

        // Strikethrough line
        g.setColour(Theme::getTextColorDim());
        auto center = bounds.getCentre();
        g.drawLine(bounds.getX() + 4.0f, static_cast<float>(center.y),
                   bounds.getRight() - 4.0f, static_cast<float>(center.y),
                   2.0f);
    }

    void FXSlot::mouseDown(const juce::MouseEvent& e)
    {
        // Prevent further processing, handle in mouseUp
        (void)e;
    }

    void FXSlot::mouseUp(const juce::MouseEvent& e)
    {
        if (!e.mouseWasClicked())
            return;

        // Right-click: Remove plugin
        if (e.mods.isPopupMenu())
        {
            if (hasPlugin())
            {
                if (onRemoveRequested)
                    onRemoveRequested(slotIndex);

                clearPlugin();
            }
            return;
        }

        // Shift-click: Toggle bypass
        if (e.mods.isShiftDown())
        {
            if (hasPlugin())
            {
                setBypass(!bypassed);
            }
            return;
        }

        // Regular click: Open/close window or trigger callback
        if (hasPlugin())
        {
            // Toggle window
            if (isWindowOpen())
                closePluginWindow();
            else
                openPluginWindow();
        }

        // Notify callback
        if (onSlotClicked)
            onSlotClicked(slotIndex);
    }
}
