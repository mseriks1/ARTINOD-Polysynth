#include "PanelControls.h"

namespace artinod::ui
{
juce::Font legendFont (float height, bool bold)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

//==============================================================================
PanelLookAndFeel::PanelLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, colours::legend);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::textColourOffId, colours::dimLegend);
    setColour (juce::TextButton::textColourOnId, colours::body);
}

void PanelLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                         juce::Slider::SliderStyle, juce::Slider&)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float cx = area.getCentreX();

    // Scale ticks 0..10 on both sides of the slot.
    g.setColour (colours::rule);
    for (int i = 0; i <= 10; ++i)
    {
        const float ty = juce::jmap ((float) i, 0.0f, 10.0f, area.getBottom() - 6.0f, area.getY() + 6.0f);
        const float len = (i % 5 == 0) ? 6.0f : 3.0f;
        g.drawLine (cx - 9.0f - len, ty, cx - 9.0f, ty, 1.0f);
        g.drawLine (cx + 9.0f, ty, cx + 9.0f + len, ty, 1.0f);
    }

    // Slot.
    g.setColour (colours::slot);
    g.fillRoundedRectangle (cx - 2.5f, area.getY() + 4.0f, 5.0f, area.getHeight() - 8.0f, 2.0f);

    // Rectangular cap with an accent line.
    const auto capArea = juce::Rectangle<float> (14.0f, 22.0f).withCentre ({ cx, pos });
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (capArea.translated (0.0f, 2.0f), 2.0f);
    g.setColour (colours::cap);
    g.fillRoundedRectangle (capArea, 2.0f);
    g.setColour (accent);
    g.fillRect (capArea.withSizeKeepingCentre (capArea.getWidth(), 2.5f));
}

void PanelLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float startAngle,
                                         float endAngle, juce::Slider&)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6.0f);
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();

    // Scale dots.
    g.setColour (colours::rule);
    for (int i = 0; i <= 10; ++i)
    {
        const float a = juce::jmap ((float) i, 0.0f, 10.0f, startAngle, endAngle);
        g.fillEllipse (juce::Rectangle<float> (2.5f, 2.5f).withCentre (c.getPointOnCircumference (r, a)));
    }

    const float knobR = r - 6.0f;
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillEllipse (juce::Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre (c.translated (0.0f, 2.0f)));
    g.setColour (juce::Colour (0xff34373c));
    g.fillEllipse (juce::Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre (c));

    const float angle = startAngle + pos * (endAngle - startAngle);
    g.setColour (accent);
    g.drawLine ({ c.getPointOnCircumference (knobR * 0.25f, angle), c.getPointOnCircumference (knobR - 2.0f, angle) }, 2.5f);
}

void PanelLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted,
                                             bool down)
{
    auto area = b.getLocalBounds().toFloat().reduced (1.5f);
    const bool on = b.getToggleState();
    g.setColour (on ? accent : juce::Colour (0xff30343a));
    if (highlighted && ! on)
        g.setColour (juce::Colour (0xff3a3f46));
    if (down)
        g.setColour (accent.darker (0.3f));
    g.fillRoundedRectangle (area, 2.5f);
}

void PanelLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (legendFont (11.0f, true));
    g.setColour (b.getToggleState() ? colours::body : colours::legend);
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (2, 0), juce::Justification::centred, 1);
}

//==============================================================================
void Control::paintOverChildren (juce::Graphics& g)
{
    g.setColour (colours::legend);
    g.setFont (legendFont (10.5f, true));
    g.drawFittedText (caption.toUpperCase(), getLocalBounds().removeFromBottom (kCaptionHeight).reduced (1, 2),
                      juce::Justification::centredTop, 2, 0.8f);
}

//==============================================================================
Fader::Fader (juce::String c) : Control (std::move (c), 38)
{
    slider.setSliderStyle (juce::Slider::LinearVertical);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setPopupDisplayEnabled (true, true, nullptr);
    addAndMakeVisible (slider);
}

void Fader::bind (juce::RangedAudioParameter& p)
{
    attachment.reset();
    attachment = std::make_unique<juce::SliderParameterAttachment> (p, slider);
}

void Fader::resized() { slider.setBounds (controlArea()); }

//==============================================================================
Knob::Knob (juce::String c, int w) : Control (std::move (c), w)
{
    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setPopupDisplayEnabled (true, true, nullptr);
    addAndMakeVisible (slider);
}

void Knob::bind (juce::RangedAudioParameter& p)
{
    attachment.reset();
    attachment = std::make_unique<juce::SliderParameterAttachment> (p, slider);
}

void Knob::resized()
{
    auto a = controlArea();
    const int size = juce::jmin (a.getHeight(), a.getWidth() + 6, 64);
    slider.setBounds (a.withSizeKeepingCentre (juce::jmax (size, a.getWidth()), size));
}

//==============================================================================
Selector::Selector (juce::String c, juce::StringArray labels, int w) : Control (std::move (c), w)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (labels[i]));
        b->setClickingTogglesState (false);
        b->onClick = [this, i] {
            if (attachment != nullptr)
                attachment->setValueAsCompleteGesture ((float) i);
            else
            {
                setSelected (i);
                if (onSelect)
                    onSelect (i);
            }
        };
        addAndMakeVisible (b);
    }
}

void Selector::bind (juce::RangedAudioParameter& p)
{
    attachment.reset();
    attachment = std::make_unique<juce::ParameterAttachment> (p, [this] (float v) { setSelected ((int) std::lround (v)); });
    attachment->sendInitialUpdate();
}

void Selector::setSelected (int index)
{
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState (i == index, juce::dontSendNotification);
}

void Selector::resized()
{
    auto a = controlArea();
    const int n = buttons.size();
    const int h = juce::jmin (22, a.getHeight() / juce::jmax (n, 1));
    a = a.withSizeKeepingCentre (a.getWidth(), h * n);
    for (auto* b : buttons)
        b->setBounds (a.removeFromTop (h));
}

//==============================================================================
Switch::Switch (juce::String c, juce::String text, int w) : Control (std::move (c), w), button (std::move (text))
{
    button.setClickingTogglesState (true);
    addAndMakeVisible (button);
}

void Switch::bind (juce::RangedAudioParameter& p)
{
    attachment.reset();
    attachment = std::make_unique<juce::ButtonParameterAttachment> (p, button);
}

void Switch::resized()
{
    auto a = controlArea();
    button.setBounds (a.withSizeKeepingCentre (a.getWidth(), juce::jmin (24, a.getHeight())));
}

//==============================================================================
void Section::addColumn (std::initializer_list<Control*> stacked)
{
    columns.emplace_back (stacked);
    for (auto* c : stacked)
        addAndMakeVisible (c);
}

int Section::getPreferredWidth() const
{
    int w = 2 * kPadding;
    for (const auto& col : columns)
    {
        int cw = 0;
        for (auto* c : col)
            cw = juce::jmax (cw, c->getPreferredWidth());
        w += cw + 4;
    }
    return w;
}

void Section::setTitleAccent (juce::Colour c)
{
    accent = c;
    repaint();
}

void Section::setLed (float brightness)
{
    if (std::abs (brightness - led) > 0.02f)
    {
        led = brightness;
        repaint (getLocalBounds().removeFromTop (kTitleHeight));
    }
}

void Section::paint (juce::Graphics& g)
{
    auto a = getLocalBounds().toFloat();
    g.setColour (colours::section);
    g.fillRoundedRectangle (a, 4.0f);

    auto title = getLocalBounds().removeFromTop (kTitleHeight);
    g.setColour (accent);
    g.fillRect (title.removeFromBottom (2).reduced (kPadding, 0));
    g.setColour (colours::legend);
    g.setFont (legendFont (12.5f, true));
    g.drawText (name.toUpperCase(), title.reduced (kPadding, 0), juce::Justification::centredLeft);

    if (led >= 0.0f)
    {
        const auto ledArea = juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ (float) getWidth() - 16.0f, kTitleHeight * 0.5f - 1.0f });
        g.setColour (juce::Colour (0xff3a1010));
        g.fillEllipse (ledArea);
        g.setColour (juce::Colour (0xffff4a3a).withAlpha (led));
        g.fillEllipse (ledArea);
    }
}

void Section::resized()
{
    auto a = getLocalBounds().reduced (kPadding).withTrimmedTop (kTitleHeight);
    // Spread any width beyond the preferred one evenly over the columns.
    const int extra = juce::jmax (0, getWidth() - getPreferredWidth()) / juce::jmax (1, (int) columns.size());
    for (const auto& col : columns)
    {
        int cw = 0;
        for (auto* c : col)
            cw = juce::jmax (cw, c->getPreferredWidth());
        auto colArea = a.removeFromLeft (cw + extra);
        a.removeFromLeft (4);
        const int h = colArea.getHeight() / (int) col.size();
        for (auto* c : col)
            c->setBounds (colArea.removeFromTop (h));
    }
}
} // namespace artinod::ui
