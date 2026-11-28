#include "PluginEditor.h"

namespace
{
    const juce::Colour background { 0xff101216 };
    const juce::Colour panel { 0xff191d24 };
    const juce::Colour muted { 0xff89919d };
    const juce::Colour accent { 0xffd8a85b };
}

DrumPlugAudioProcessorEditor::DrumPlugAudioProcessorEditor(DrumPlugAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(860, 570);

    brand.setText("DRUM PLUG", juce::dontSendNotification);
    brand.setFont(juce::Font(juce::FontOptions(27.0f, juce::Font::bold)));
    brand.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(brand);

    subtitle.setText("GENRE-BASED DRUM LOOP GENERATOR", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    subtitle.setColour(juce::Label::textColourId, muted);
    addAndMakeVisible(subtitle);

    genreLabel.setText("GENRE", juce::dontSendNotification);
    genreLabel.setColour(juce::Label::textColourId, muted);
    addAndMakeVisible(genreLabel);
    genreBox.addItem("Afrobeats", 1);
    genreBox.addItem("Trap", 2);
    genreBox.addItem("R&B", 3);
    genreBox.addItem("Zouk", 4);
    genreBox.setSelectedId(1);
    genreBox.onChange = [this]
    {
        const auto selected = genreBox.getSelectedId() - 1;
        const juce::ScopedLock lock(processor.getEngine().getPattern().genre == drumplug::Genre::Afrobeats
            ? juce::CriticalSection() : juce::CriticalSection());
        processor.getEngine().setGenre(static_cast<drumplug::Genre>(juce::jlimit(0, 3, selected)));
        processor.regenerate();
        refreshPattern();
    };
    addAndMakeVisible(genreBox);

    bpmLabel.setText("BPM", juce::dontSendNotification);
    bpmLabel.setColour(juce::Label::textColourId, muted);
    addAndMakeVisible(bpmLabel);
    bpmSlider.setRange(60.0, 180.0, 1.0);
    bpmSlider.setValue(100.0);
    bpmSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 28);
    bpmSlider.setColour(juce::Slider::trackColourId, accent);
    bpmSlider.setColour(juce::Slider::thumbColourId, accent);
    bpmSlider.onValueChange = [this]
    {
        processor.getEngine().setBpm(bpmSlider.getValue());
        processor.regenerate();
    };
    addAndMakeVisible(bpmSlider);

    styleButton(generateButton, true);
    generateButton.onClick = [this] { processor.regenerate(); refreshPattern(); };
    addAndMakeVisible(generateButton);
    styleButton(midiButton);
    midiButton.onClick = [this] { processor.exportMidi(); };
    addAndMakeVisible(midiButton);
    styleButton(stemsButton);
    stemsButton.onClick = [this] { processor.exportStems(); };
    addAndMakeVisible(stemsButton);

    for (int lane = 0; lane < drumplug::laneCount; ++lane)
    {
        laneLabels[static_cast<size_t>(lane)].setText(drumplug::DrumEngine::laneName(static_cast<drumplug::Lane>(lane)), juce::dontSendNotification);
        laneLabels[static_cast<size_t>(lane)].setColour(juce::Label::textColourId, juce::Colours::white);
        laneLabels[static_cast<size_t>(lane)].setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
        addAndMakeVisible(laneLabels[static_cast<size_t>(lane)]);

        auto& lock = lockButtons[static_cast<size_t>(lane)];
        lock.setButtonText("UNLOCKED");
        styleButton(lock);
        lock.onClick = [this, lane]
        {
            auto pattern = processor.getEngine().getPattern();
            const bool next = !pattern.lanes[static_cast<size_t>(lane)].locked;
            processor.getEngine().setLocked(static_cast<drumplug::Lane>(lane), next);
            refreshPattern();
        };
        addAndMakeVisible(lock);

        for (int step = 0; step < drumplug::stepCount; ++step)
        {
            auto& cell = stepCells[static_cast<size_t>(lane)][static_cast<size_t>(step)];
            cell.setBounds(0, 0, 1, 1);
            addAndMakeVisible(cell);
        }
    }
    refreshPattern();
}

void DrumPlugAudioProcessorEditor::styleButton(juce::TextButton& button, bool primary)
{
    button.setColour(juce::TextButton::buttonColourId, primary ? accent : panel);
    button.setColour(juce::TextButton::textColourOffId, primary ? background : juce::Colours::white);
    button.setColour(juce::TextButton::buttonOnColourId, accent.brighter(0.1f));
    button.setColour(juce::TextButton::textColourOnId, background);
    button.setColour(juce::TextButton::buttonColourId, primary ? accent : panel);
    button.setClickingTogglesState(false);
}

void DrumPlugAudioProcessorEditor::refreshPattern()
{
    const auto pattern = processor.getEngine().getPattern();
    for (int lane = 0; lane < drumplug::laneCount; ++lane)
    {
        const auto& row = pattern.lanes[static_cast<size_t>(lane)];
        auto& lock = lockButtons[static_cast<size_t>(lane)];
        lock.setButtonText(row.locked ? "LOCKED" : "UNLOCKED");
        lock.setColour(juce::TextButton::buttonColourId, row.locked ? juce::Colour(0xff315c4b) : panel);

        for (int step = 0; step < drumplug::stepCount; ++step)
        {
            auto& cell = stepCells[static_cast<size_t>(lane)][static_cast<size_t>(step)];
            const float velocity = row.velocity[static_cast<size_t>(step)];
            cell.setVisible(true);
            cell.setOpaque(true);
            cell.setBounds(cell.getX(), cell.getY(), cell.getWidth(), cell.getHeight());
            cell.setComponentID(velocity > 0.001f ? "hit" : "empty");
            cell.repaint();
        }
    }
    bpmSlider.setValue(pattern.bpm, juce::dontSendNotification);
}

void DrumPlugAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(background);
    g.setColour(panel);
    g.fillRoundedRectangle(20.0f, 108.0f, 820.0f, 430.0f, 12.0f);
    g.setColour(juce::Colour(0xff292f38));
    g.drawHorizontalLine(100, 20.0f, 840.0f);

    const auto pattern = processor.getEngine().getPattern();
    for (int lane = 0; lane < drumplug::laneCount; ++lane)
    {
        const int y = 205 + lane * 61;
        g.setColour(juce::Colour(0xff242a33));
        g.fillRoundedRectangle(220.0f, static_cast<float>(y), 600.0f, 38.0f, 5.0f);
        for (int step = 0; step < drumplug::stepCount; ++step)
        {
            const float x = 226.0f + step * 37.0f;
            const float velocity = pattern.lanes[static_cast<size_t>(lane)].velocity[static_cast<size_t>(step)];
            const bool active = velocity > 0.001f;
            const float height = active ? 10.0f + velocity * 20.0f : 5.0f;
            g.setColour(active ? accent.withAlpha(0.45f + velocity * 0.5f) : juce::Colour(0xff39414c));
            g.fillRoundedRectangle(x, static_cast<float>(y + 33) - height, 25.0f, height, 3.0f);
            if (step % 4 == 0)
            {
                g.setColour(juce::Colour(0xff5b6572));
                g.drawVerticalLine(static_cast<int>(x - 3), static_cast<float>(y + 3), static_cast<float>(y + 34));
            }
        }
    }
    g.setColour(muted);
    g.setFont(10.0f);
    g.drawText("16-STEP PATTERN  /  ONE BAR", 220, 168, 300, 20, juce::Justification::left);
    g.drawText("LOCK A LANE TO KEEP IT WHEN REGENERATING", 500, 168, 320, 20, juce::Justification::right);
}

void DrumPlugAudioProcessorEditor::resized()
{
    brand.setBounds(24, 18, 260, 38);
    subtitle.setBounds(27, 57, 280, 20);
    genreLabel.setBounds(330, 22, 70, 18);
    genreBox.setBounds(330, 43, 145, 32);
    bpmLabel.setBounds(495, 22, 50, 18);
    bpmSlider.setBounds(495, 42, 180, 34);
    generateButton.setBounds(695, 34, 135, 40);

    for (int lane = 0; lane < drumplug::laneCount; ++lane)
    {
        const int y = 198 + lane * 61;
        laneLabels[static_cast<size_t>(lane)].setBounds(38, y + 4, 165, 28);
        lockButtons[static_cast<size_t>(lane)].setBounds(38, y + 32, 145, 24);
    }
    midiButton.setBounds(38, 488, 165, 34);
    stemsButton.setBounds(220, 488, 190, 34);
}
