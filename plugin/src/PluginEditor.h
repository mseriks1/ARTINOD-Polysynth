#pragma once

#include "PanelControls.h"
#include "PluginProcessor.h"

class PolysynthEditor final : public juce::AudioProcessorEditor,
                              private juce::Value::Listener,
                              private juce::Timer
{
public:
    explicit PolysynthEditor (PolysynthProcessor&);
    ~PolysynthEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int kBaseHeight = 680;

private:
    /** Patch number display: the loaded patch of each layer. */
    class PatchDisplay final : public juce::Component
    {
    public:
        explicit PatchDisplay (PolysynthEditor& e) : editor (e) {}
        void paint (juce::Graphics&) override;

    private:
        PolysynthEditor& editor;
    };

    void patchNumberPressed (int number);
    void layoutPatchStrip (juce::Rectangle<int> area);
    void writeTo (int slot);

    PatchDisplay patchDisplay { *this };
    juce::OwnedArray<juce::TextButton> bankButtons, numberButtons;
    juce::TextButton writeButton { "Write" };
    juce::TextButton refButton { "REF" }; // INTERNAL REFERENCE ONLY - REMOVE BEFORE RELEASE
    int selectedBank = 0;
    juce::String statusText;

    void valueChanged (juce::Value&) override;
    void timerCallback() override;
    void bindLayer();

    artinod::ui::Section* section (const juce::String& title, bool synthRow);

    /** Registers a control bound to the edited layer's parameter with this suffix. */
    template <typename T>
    T* layer (T* c, const char* suffix)
    {
        controls.add (c);
        layerBindings.emplace_back (c, suffix);
        return c;
    }

    /** Registers a control bound to a performance parameter. */
    template <typename T>
    T* global (T* c, const char* id)
    {
        controls.add (c);
        if (auto* param = proc.apvts.getParameter (id))
            c->bind (*param);
        else
            jassertfalse;
        return c;
    }

    PolysynthProcessor& proc;
    artinod::ui::PanelLookAndFeel lnf;
    juce::Component content;
    juce::OwnedArray<artinod::ui::Control> controls;
    juce::OwnedArray<artinod::ui::Section> synthSections, perfSections;
    std::vector<std::pair<artinod::ui::Control*, juce::String>> layerBindings;
    artinod::ui::Section* lfoSection = nullptr;
    artinod::ui::Selector* panelSelector = nullptr;
    juce::Value panelLayer;
    juce::ComponentBoundsConstrainer constrainer;
    int baseWidth = 1480; // computed from the sections' preferred widths

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PolysynthEditor)
};
