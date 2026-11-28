#include "PluginEditor.h"

namespace
{
    const juce::Colour bg       { 0xff090d12 };
    const juce::Colour surface  { 0xff121a22 };
    const juce::Colour surface2 { 0xff192530 };
    const juce::Colour line     { 0xff293944 };
    const juce::Colour text     { 0xfff1f4f2 };
    const juce::Colour muted    { 0xff83949b };
    const juce::Colour mint     { 0xffa7f3d0 };
    const juce::Colour orange   { 0xffffa66b };
    const juce::Colour blue     { 0xff75c9e8 };
}

DrumPlugAudioProcessorEditor::DrumPlugAudioProcessorEditor(DrumPlugAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(1000, 720);
    setResizable(true, true);
    setResizeLimits(850, 650, 1400, 950);

    brand.setText("DRUMPLUG", juce::dontSendNotification);
    brand.setFont(juce::Font(juce::FontOptions(25.0f, juce::Font::bold)));
    brand.setColour(juce::Label::textColourId, text);
    addAndMakeVisible(brand);

    subtitle.setText("RHYTHM LAB  /  GENERATIVE DRUM INSTRUMENT", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    subtitle.setColour(juce::Label::textColourId, muted);
    addAndMakeVisible(subtitle);

    genreLabel.setText("STYLE", juce::dontSendNotification);
    genreLabel.setColour(juce::Label::textColourId, muted);
    genreLabel.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    addAndMakeVisible(genreLabel);

    genreBox.addItem("AFROBEATS", 1);
    genreBox.addItem("TRAP", 2);
    genreBox.addItem("R&B", 3);
    genreBox.addItem("ZOUK", 4);
    genreBox.setSelectedId(1, juce::dontSendNotification);
    genreBox.setColour(juce::ComboBox::backgroundColourId, surface2);
    genreBox.setColour(juce::ComboBox::textColourId, text);
    genreBox.setColour(juce::ComboBox::outlineColourId, line);
    genreBox.onChange = [this]
    {
        const auto selected = genreBox.getSelectedId() - 1;
        processor.getEngine().setGenre(static_cast<drumplug::Genre>(juce::jlimit(0, 3, selected)));
        processor.regenerate();
        refreshPattern();
    };
    addAndMakeVisible(genreBox);

    bpmLabel.setText("TEMPO", juce::dontSendNotification);
    bpmLabel.setColour(juce::Label::textColourId, muted);
    bpmLabel.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    addAndMakeVisible(bpmLabel);

    bpmSlider.setRange(60.0, 180.0, 1.0);
    bpmSlider.setValue(100.0, juce::dontSendNotification);
    bpmSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 28);
    bpmSlider.setColour(juce::Slider::trackColourId, mint);
    bpmSlider.setColour(juce::Slider::thumbColourId, mint);
    bpmSlider.setColour(juce::Slider::textBoxTextColourId, text);
    bpmSlider.setColour(juce::Slider::textBoxBackgroundColourId, surface2);
    bpmSlider.setColour(juce::Slider::textBoxOutlineColourId, line);
    bpmSlider.onValueChange = [this]
    {
        processor.getEngine().setBpm(bpmSlider.getValue());
        processor.regenerate();
        refreshPattern();
    };
    addAndMakeVisible(bpmSlider);

    styleButton(startButton, mint, bg);
    startButton.onClick = [this] { processor.startPlayback(); repaint(); };
    addAndMakeVisible(startButton);

    styleButton(stopButton, surface2, text);
    stopButton.onClick = [this] { processor.stopPlayback(); repaint(); };
    addAndMakeVisible(stopButton);

    styleButton(generateButton, orange, bg);
    generateButton.onClick = [this] { processor.regenerate(); refreshPattern(); };
    addAndMakeVisible(generateButton);

    styleButton(midiButton, surface2, text);
    midiButton.onClick = [this] { processor.exportMidi(); };
    addAndMakeVisible(midiButton);

    styleButton(stemsButton, surface2, text);
    stemsButton.onClick = [this] { processor.exportStems(); };
    addAndMakeVisible(stemsButton);

    for (int lane = 0; lane < drumplug::laneCount; ++lane)
    {
        auto& label = laneLabels[static_cast<size_t>(lane)];
        label.setText(drumplug::DrumEngine::laneName(static_cast<drumplug::Lane>(lane)), juce::dontSendNotification);
        label.setColour(juce::Label::textColourId, text);
        label.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
        addAndMakeVisible(label);

        auto& lock = lockButtons[static_cast<size_t>(lane)];
        lock.setButtonText("UNLOCKED");
        styleButton(lock, surface2, muted);
        lock.onClick = [this, lane]
        {
            const auto pattern = processor.getEngine().getPattern();
            const bool next = !pattern.lanes[static_cast<size_t>(lane)].locked;
            processor.getEngine().setLocked(static_cast<drumplug::Lane>(lane), next);
            refreshPattern();
        };
        addAndMakeVisible(lock);
    }

    refreshPattern();
}

void DrumPlugAudioProcessorEditor::styleButton(juce::TextButton& button, juce::Colour fill, juce::Colour foreground)
{
    button.setColour(juce::TextButton::buttonColourId, fill);
    button.setColour(juce::TextButton::textColourOffId, foreground);
    button.setColour(juce::TextButton::buttonOnColourId, fill.brighter(0.12f));
    button.setColour(juce::TextButton::textColourOnId, foreground);
    button.setColour(juce::TextButton::textColourOnId, foreground);
    button.setColour(juce::TextButton::buttonColourId, fill);
    button.setColour(juce::TextButton::textColourOffId, foreground);
    button.setClickingTogglesState(false);
    button.setColour(juce::TextButton::outlineColourId, juce::Colours::transparentBlack);
}

void DrumPlugAudioProcessorEditor::refreshPattern()
{
    const auto pattern = processor.getEngine().getPattern();
    for (int lane = 0; lane < drumplug::laneCount; ++lane)
    {
        const auto& row = pattern.lanes[static_cast<size_t>(lane)];
        auto& lock = lockButtons[static_cast<size_t>(lane)];
        lock.setButtonText(row.locked ? "LOCKED  •" : "LOCK LANE");
        lock.setColour(juce::TextButton::buttonColourId, row.locked ? juce::Colour(0xff245b4b) : surface2);
        lock.setColour(juce::TextButton::textColourOffId, row.locked ? mint : muted);
    }
    bpmSlider.setValue(pattern.bpm, juce::dontSendNotification);
    genreBox.setSelectedId(static_cast<int>(pattern.genre) + 1, juce::dontSendNotification);
    repaint();
}

void DrumPlugAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);
    const auto w = static_cast<float>(getWidth());

    // Header and panel architecture
    g.setColour(juce::Colour(0xff101820));
    g.fillRect(0.0f, 0.0f, w, 104.0f);
    g.setColour(line);
    g.drawHorizontalLine(103, 0.0f, w);
    g.setColour(surface);
    g.fillRoundedRectangle(24.0f, 122.0f, w - 48.0f, 242.0f, 18.0f);
    g.fillRoundedRectangle(24.0f, 382.0f, w - 48.0f, 270.0f, 18.0f);
    g.setColour(line);
    g.drawRoundedRectangle(24.0f, 122.0f, w - 48.0f, 242.0f, 18.0f, 1.0f);
    g.drawRoundedRectangle(24.0f, 382.0f, w - 48.0f, 270.0f, 18.0f, 1.0f);

    // Custom rhythm sculpture: concentric rings and a kinetic waveform.
    const juce::Rectangle<float> orb(48.0f, 148.0f, 188.0f, 188.0f);
    const auto centre = orb.getCentre();
    for (int i = 0; i < 6; ++i)
    {
        const float radius = 84.0f - i * 11.0f;
        g.setColour((i % 2 == 0 ? mint : blue).withAlpha(0.10f + i * 0.025f));
        g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.2f);
    }
    g.setColour(mint.withAlpha(0.14f));
    g.fillEllipse(centre.x - 37.0f, centre.y - 37.0f, 74.0f, 74.0f);
    g.setColour(mint);
    g.fillEllipse(centre.x - 5.0f, centre.y - 5.0f, 10.0f, 10.0f);

    juce::Path waveform;
    for (int i = 0; i <= 48; ++i)
    {
        const float x = 55.0f + static_cast<float>(i) * 3.55f;
        const float y = centre.y + std::sin(static_cast<float>(i) * 0.47f) * (12.0f + 5.0f * std::sin(static_cast<float>(i) * 0.13f));
        if (i == 0) waveform.startNewSubPath(x, y); else waveform.lineTo(x, y);
    }
    g.setColour(orange);
    g.strokePath(waveform, juce::PathStrokeType(2.0f));

    g.setColour(muted);
    g.setFont(10.0f);
    g.drawText("THE GROOVE ENGINE", 264, 151, 240, 18, juce::Justification::left);
    g.setColour(text);
    g.setFont(juce::Font(juce::FontOptions(27.0f, juce::Font::bold)));
    g.drawText("Build your rhythm.", 264, 173, 420, 38, juce::Justification::left);
    g.setColour(muted);
    g.setFont(13.0f);
    g.drawText("Generate. Lock what you love. Shape the loop.", 266, 211, 440, 24, juce::Justification::left);

    g.setColour(line);
    g.drawHorizontalLine(253, 264.0f, w - 50.0f);
    g.setColour(muted);
    g.setFont(10.0f);
    g.drawText("TRANSPORT", 264, 267, 120, 16, juce::Justification::left);
    g.setColour(processor.isPlaying() ? mint : muted);
    g.fillEllipse(266.0f, 292.0f, 7.0f, 7.0f);
    g.setColour(processor.isPlaying() ? mint : text);
    g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    g.drawText(processor.isPlaying() ? "PLAYING" : "READY", 280, 287, 100, 18, juce::Justification::left);
    g.setColour(muted);
    g.setFont(10.0f);
    g.drawText("ONE BAR  /  16 STEPS", static_cast<int>(w) - 240, 267, 190, 16, juce::Justification::right);

    // Sequencer section
    g.setColour(text);
    g.setFont(juce::Font(juce::FontOptions(15.0f, juce::Font::bold)));
    g.drawText("SEQUENCER", 48, 398, 200, 24, juce::Justification::left);
    g.setColour(muted);
    g.setFont(10.0f);
    g.drawText("16-STEP PATTERN  /  CLICK GENERATE TO CREATE A NEW GROOVE", 48, 423, 440, 16, juce::Justification::left);

    const auto pattern = processor.getEngine().getPattern();
    const float gridX = 264.0f;
    const float gridW = w - gridX - 52.0f;
    const float cellGap = 5.0f;
    const float cellW = (gridW - cellGap * 15.0f) / 16.0f;
    for (int step = 0; step < 16; ++step)
    {
        g.setColour(step % 4 == 0 ? juce::Colour(0xff31434a) : line);
        g.setFont(9.0f);
        g.drawText(juce::String(step + 1).paddedLeft('0', 2),
                   static_cast<int>(gridX + step * (cellW + cellGap)), 444,
                   static_cast<int>(cellW), 13, juce::Justification::centred);
    }

    const juce::Colour laneColours[drumplug::laneCount] = { orange, blue, mint, juce::Colour(0xffc4a4ff), juce::Colour(0xffffd18c) };
    for (int lane = 0; lane < drumplug::laneCount; ++lane)
    {
        const float y = 466.0f + lane * 34.0f;
        g.setColour(surface2);
        g.fillRoundedRectangle(gridX, y, gridW, 26.0f, 5.0f);
        for (int step = 0; step < 16; ++step)
        {
            const float x = gridX + step * (cellW + cellGap);
            const float velocity = pattern.lanes[static_cast<size_t>(lane)].velocity[static_cast<size_t>(step)];
            const bool active = velocity > 0.001f;
            g.setColour(active ? laneColours[lane].withAlpha(0.35f + velocity * 0.65f) : (step % 4 == 0 ? juce::Colour(0xff35464e) : juce::Colour(0xff27343d)));
            g.fillRoundedRectangle(x, y + 3.0f, cellW, 20.0f, 3.0f);
            if (active)
            {
                g.setColour(laneColours[lane]);
                g.fillRoundedRectangle(x + cellW * 0.35f, y + 6.0f, cellW * 0.3f, 14.0f, 2.0f);
            }
        }
    }

    g.setColour(muted);
    g.setFont(9.0f);
    g.drawText("LOCK A LANE TO PRESERVE IT DURING RE-GENERATION", 48, 641, 420, 14, juce::Justification::left);
    g.setColour(line);
    g.drawVerticalLine(238, 140.0f, 345.0f);
}

void DrumPlugAudioProcessorEditor::resized()
{
    const int w = getWidth();
    brand.setBounds(28, 17, 250, 36);
    subtitle.setBounds(30, 55, 330, 20);

    genreLabel.setBounds(w - 435, 17, 75, 16);
    genreBox.setBounds(w - 435, 39, 130, 34);
    bpmLabel.setBounds(w - 285, 17, 65, 16);
    bpmSlider.setBounds(w - 285, 39, 150, 34);

    startButton.setBounds(w - 300, 286, 112, 38);
    stopButton.setBounds(w - 178, 286, 112, 38);
    generateButton.setBounds(w - 214, 148, 166, 40);

    for (int lane = 0; lane < drumplug::laneCount; ++lane)
    {
        const int y = 465 + lane * 34;
        laneLabels[static_cast<size_t>(lane)].setBounds(48, y + 3, 150, 22);
        lockButtons[static_cast<size_t>(lane)].setBounds(154, y + 2, 88, 22);
    }

    midiButton.setBounds(48, 664, 150, 34);
    stemsButton.setBounds(210, 664, 170, 34);
}
