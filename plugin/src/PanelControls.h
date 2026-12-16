#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace artinod::ui
{
/** ARTINOD panel colours: graphite body, off-white legends, one accent per layer. */
namespace colours
{
inline const juce::Colour body { 0xff1b1d20 };
inline const juce::Colour section { 0xff24272b };
inline const juce::Colour rule { 0xff3a3e44 };
inline const juce::Colour legend { 0xffe6e2d8 };
inline const juce::Colour dimLegend { 0xff8d9096 };
inline const juce::Colour upper { 0xff3fc1c9 };
inline const juce::Colour lower { 0xffe0a545 };
inline const juce::Colour slot { 0xff0e0f11 };
inline const juce::Colour cap { 0xffd9d6cf };
} // namespace colours

juce::Font legendFont (float height, bool bold = false);

class PanelLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    PanelLookAndFeel();

    void setAccent (juce::Colour c) { accent = c; }
    juce::Colour getAccent() const { return accent; }

    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle,
                           float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted,
                               bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;

private:
    juce::Colour accent = colours::upper;
};

/** Base for every panel control: a caption under the control and a preferred width. */
class Control : public juce::Component
{
public:
    Control (juce::String captionText, int preferredWidth) : caption (std::move (captionText)), width (preferredWidth) {}

    int getPreferredWidth() const { return width; }

    /** Connects the control to a parameter, replacing any previous connection. */
    virtual void bind (juce::RangedAudioParameter& p) = 0;

    void paintOverChildren (juce::Graphics& g) override;

protected:
    static constexpr int kCaptionHeight = 26;
    juce::Rectangle<int> controlArea() const { return getLocalBounds().withTrimmedBottom (kCaptionHeight); }

    juce::String caption;
    int width;
};

/** Vertical fader, the main control of the panel. */
class Fader final : public Control
{
public:
    explicit Fader (juce::String caption);
    void bind (juce::RangedAudioParameter& p) override;
    void resized() override;

private:
    juce::Slider slider;
    std::unique_ptr<juce::SliderParameterAttachment> attachment;
};

/** Rotary control, used where the original uses a rotary (VCO-2 range, mixer, ...). */
class Knob final : public Control
{
public:
    explicit Knob (juce::String caption, int preferredWidth = 64);
    void bind (juce::RangedAudioParameter& p) override;
    void resized() override;

private:
    juce::Slider slider;
    std::unique_ptr<juce::SliderParameterAttachment> attachment;
};

/** A column of mutually exclusive buttons for a choice parameter. */
class Selector final : public Control
{
public:
    Selector (juce::String caption, juce::StringArray labels, int preferredWidth = 58);
    void bind (juce::RangedAudioParameter& p) override;
    void resized() override;

    /** For non-parameter choices (the panel layer). */
    std::function<void (int)> onSelect;
    void setSelected (int index);

private:
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

/** A single latching switch for a bool parameter. */
class Switch final : public Control
{
public:
    Switch (juce::String caption, juce::String buttonText, int preferredWidth = 58);
    void bind (juce::RangedAudioParameter& p) override;
    void resized() override;

private:
    juce::TextButton button;
    std::unique_ptr<juce::ButtonParameterAttachment> attachment;
};

/** A titled group of controls laid out left to right; a column may stack several controls. */
class Section final : public juce::Component
{
public:
    explicit Section (juce::String title) : name (std::move (title)) {}

    void addColumn (std::initializer_list<Control*> stacked);
    int getPreferredWidth() const;
    void setTitleAccent (juce::Colour c);
    void setLed (float brightness);

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int kTitleHeight = 24;
    static constexpr int kPadding = 8;

private:
    juce::String name;
    std::vector<std::vector<Control*>> columns;
    juce::Colour accent = colours::upper;
    float led = -1.0f; // < 0 = no LED
};
} // namespace artinod::ui
