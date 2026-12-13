#include "PluginEditor.h"

#include <cmath>
#include <functional>

namespace {

const int NAME_WIDTH_MIN = 200;  // The width of the names is measured with the font (it differs among the OSes)
const int TRACK_LENGTH   = 254;  // 2 px for each of the 127 steps, so that the thumb and the markers are at whole pixels
const int SLIDER_WIDTH   = TRACK_LENGTH + (2 * 16);  // With the indent of the thumb (THUMB_SIZE in PluginEditor.h) at each end
const int VALUE_WIDTH    = 90;
const int ROW_HEIGHT     = 30;   // 40 in JUCE's generic editor; lower, so that 20 rows fit in a 720 px high screen
const int VISIBLE_ROWS   = 20;   // The default; the height can be changed
const int MIN_VISIBLE_ROWS = 4;
const int HEADER_HEIGHT  = 28;   // The header (the name, the version, and the "Program Change" button)
const int HEADER_MARGIN  = 8;
const int SCROLL_BAR_THICKNESS = 16;  // 8 in JUCE's LookAndFeel_V4; thicker, so that it is easy to grab
const int RIGHT_MARGIN   = 8;   // The resize border of the Standalone (7 px on Windows) would cover the scroll bar
const float HEADER_FONT_HEIGHT = 15.0f;

}  // namespace

// A slider with the markers (short lines below the track), the same as PRA32-U2 Editor; dragged near a marker of a
// switch, it snaps to it (see PRA32U2Engine::getSnapMarkers()), not by the keys nor the text
class MarkedSlider : public juce::Slider {
public:
  using SnapMarkersGetter = std::function<int(const uint8_t**)>;

  MarkedSlider() : juce::Slider(juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight) {}

  void setMarkers(const uint8_t* values, int numValues) {
    m_markers.assign(values, values + numValues);
    repaint();
  }

  void setSnapMarkersGetter(SnapMarkersGetter getter) {
    m_snapMarkersGetter = std::move(getter);
  }

  double snapValue(double attemptedValue, DragMode dragMode) override {
    if ((dragMode == notDragging) || !m_snapMarkersGetter) {
      return attemptedValue;
    }
    const uint8_t* snapMarkers = nullptr;
    const int numSnapMarkers = m_snapMarkersGetter(&snapMarkers);
    const double value = std::round(attemptedValue);
    for (int i = 0; i < numSnapMarkers; ++i) {
      if (std::abs(value - snapMarkers[i]) <= PRA32U2Engine::kSnapDistance) {
        return snapMarkers[i];
      }
    }
    return attemptedValue;
  }

  void paint(juce::Graphics& g) override {
    juce::Slider::paint(g);

    if (m_markers.empty()) {
      return;
    }

    const auto layout = getLookAndFeel().getSliderLayout(*this);
    const float centreY = static_cast<float>(layout.sliderBounds.getCentreY());
    const int thumbSize = getLookAndFeel().getSliderThumbRadius(*this);  // (the size across, in LookAndFeel_V4)
    g.setColour(findColour(juce::Slider::textBoxTextColourId).withAlpha(0.6f));
    for (const uint8_t value : m_markers) {
      const float x = static_cast<float>(getPositionOfValue(static_cast<double>(value)));
      // Below the thumb (4 px long, as in PRA32-U2 Editor; 2 px wide, centred on the thumb, at a whole pixel by TRACK_LENGTH)
      const float top = centreY + static_cast<float>(thumbSize / 2 + 1);
      g.fillRect(juce::Rectangle<float>(std::round(x) - 1.0f, top, 2.0f, 4.0f));
    }
  }

private:
  std::vector<uint8_t> m_markers;
  SnapMarkersGetter    m_snapMarkersGetter;
};

// A row of a parameter: the name, the slider, and the value text (e.g. "26 [Sqr]"), which can be edited
class PRA32U2NativeAudioProcessorEditor::ParameterRow : public juce::Component {
public:
  // osc1WaveParameter: that of Osc 1 Wave (for the snap of Osc 1 Morph), nullptr if none
  ParameterRow(juce::RangedAudioParameter& parameter, uint8_t controlNumber, const juce::String& name,
               juce::LookAndFeel& lookAndFeel, const juce::AudioParameterInt* osc1WaveParameter)
  : m_nameWidth(NAME_WIDTH_MIN)
  , m_attachment(parameter, m_slider)
  {
    m_name.setText(name, juce::dontSendNotification);
    m_name.setFont(juce::FontOptions(LookAndFeel::ROW_FONT_HEIGHT));
    m_name.setJustificationType(juce::Justification::centredLeft);  // centredRight in JUCE's generic editor
    m_name.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(m_name);

    m_slider.setLookAndFeel(&lookAndFeel);  // The value text is left-justified
    m_slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, VALUE_WIDTH, 20);
    m_slider.setScrollWheelEnabled(false);
    const uint8_t* markerValues = nullptr;
    const int numMarkers = PRA32U2Engine::getMarkers(controlNumber, &markerValues);
    m_slider.setMarkers(markerValues, numMarkers);
    m_slider.setSnapMarkersGetter([controlNumber, osc1WaveParameter](const uint8_t** snapMarkers) {
      const uint8_t osc1Wave = osc1WaveParameter ? static_cast<uint8_t>(osc1WaveParameter->get()) : 0;
      return PRA32U2Engine::getSnapMarkers(controlNumber, osc1Wave, snapMarkers);
    });
    addAndMakeVisible(m_slider);
  }

  // The width needed to show the name in full (with the borders of the label)
  int getNeededNameWidth() const {
    const auto border = m_name.getBorderSize();
    const float textWidth = juce::GlyphArrangement::getStringWidth(m_name.getFont(), m_name.getText());
    return static_cast<int>(std::ceil(textWidth)) + border.getLeftAndRight() + 4;
  }

  void setNameWidth(int nameWidth) {
    m_nameWidth = nameWidth;
    resized();
  }

  void resized() override {
    auto area = getLocalBounds();
    m_name.setBounds(area.removeFromLeft(m_nameWidth));
    area.removeFromLeft(8);
    m_slider.setBounds(area);  // The full height of the row, for the thumb and the markers (the value text 20 px high)
  }

private:
  int                             m_nameWidth;
  juce::Label                     m_name;
  MarkedSlider                    m_slider;
  juce::SliderParameterAttachment m_attachment;
};

PRA32U2NativeAudioProcessorEditor::PRA32U2NativeAudioProcessorEditor(PRA32U2NativeAudioProcessor& processor)
: AudioProcessorEditor(processor)
, m_processor(processor)
, m_hasHeader(true)
, m_programChangeButton("Program Change")
, m_randomizeSynthButton("Randomize Synth")
, m_randomizeFxButton("Randomize FX")
{
  if (m_hasHeader) {
    m_nameAndVersion = juce::String(JucePlugin_Name) + " v" + JucePlugin_VersionString;
    m_nameAndVersionWidth = static_cast<int>(std::ceil(
        juce::GlyphArrangement::getStringWidth(juce::FontOptions(HEADER_FONT_HEIGHT), m_nameAndVersion)));

    // The same as the "Options" button of the Standalone (StandaloneFilterWindow)
    m_programChangeButton.setTriggeredOnMouseDown(true);
    m_programChangeButton.onClick = [this] { showProgramChangeMenu(); };
    addAndMakeVisible(m_programChangeButton);

    m_randomizeSynthButton.onClick = [this] { m_processor.randomizeSynth(); };
    addAndMakeVisible(m_randomizeSynthButton);

    m_randomizeFxButton.onClick = [this] { m_processor.randomizeFx(); };
    addAndMakeVisible(m_randomizeFxButton);

    // The same style as the "Program Change" button
    m_synthIdButton.setTriggeredOnMouseDown(true);
    m_synthIdButton.onClick = [this] { showSynthIdMenu(); };
    addAndMakeVisible(m_synthIdButton);
    updateSynthIdButton();
    startTimerHz(4);
  }

  const auto& parameters = processor.getSoundParameters();
  const juce::AudioParameterInt* osc1WaveParameter = nullptr;
  for (size_t i = 0; i < parameters.size(); ++i) {
    if (PRA32U2Engine::isOsc1Wave(PRA32U2Engine::getParameterInfo(static_cast<int>(i)).controlNumber)) {
      osc1WaveParameter = parameters[i];
    }
  }
  for (size_t i = 0; i < parameters.size(); ++i) {
    m_rows.push_back(std::make_unique<ParameterRow>(*parameters[i],
                                                    PRA32U2Engine::getParameterInfo(static_cast<int>(i)).controlNumber,
                                                    PRA32U2NativeAudioProcessor::getSoundParameterFullName(static_cast<int>(i)),
                                                    m_lookAndFeel, osc1WaveParameter));
    m_content.addAndMakeVisible(*m_rows.back());
  }

  int nameWidth = NAME_WIDTH_MIN;
  for (const auto& row : m_rows) {
    nameWidth = juce::jmax(nameWidth, row->getNeededNameWidth());
  }
  const int rowWidth = nameWidth + 8 + SLIDER_WIDTH + VALUE_WIDTH;

  m_content.setSize(rowWidth, ROW_HEIGHT * static_cast<int>(m_rows.size()));
  for (size_t i = 0; i < m_rows.size(); ++i) {
    m_rows[i]->setNameWidth(nameWidth);
    m_rows[i]->setBounds(0, ROW_HEIGHT * static_cast<int>(i), rowWidth, ROW_HEIGHT);
  }

  m_viewport.setScrollBarThickness(SCROLL_BAR_THICKNESS);  // Before the bounds are set (Viewport trims the scroll bar in resized())
  m_viewport.setViewedComponent(&m_content, false);
  m_viewport.setScrollBarsShown(true, false);
  addAndMakeVisible(m_viewport);

  setOpaque(true);
  const int width = rowWidth + m_viewport.getScrollBarThickness() + RIGHT_MARGIN;
  const int headerHeight = m_hasHeader ? HEADER_HEIGHT : 0;
  setSize(width, headerHeight + juce::jmin(ROW_HEIGHT * VISIBLE_ROWS, m_content.getHeight()));

  // The height can be changed (by the corner resizer, or the window border of the Standalone or the host), up to all the rows
  setResizable(true, true);
  setResizeLimits(width, headerHeight + juce::jmin(ROW_HEIGHT * MIN_VISIBLE_ROWS, m_content.getHeight()),
                  width, headerHeight + m_content.getHeight());
}

PRA32U2NativeAudioProcessorEditor::~PRA32U2NativeAudioProcessorEditor() = default;

void PRA32U2NativeAudioProcessorEditor::paint(juce::Graphics& g) {
  g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));

  if (m_hasHeader) {
    auto header = getLocalBounds().removeFromTop(HEADER_HEIGHT);
    g.setColour(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId).darker(0.3f));
    g.fillRect(header);
    g.setColour(getLookAndFeel().findColour(juce::Label::textColourId));
    g.setFont(juce::FontOptions(HEADER_FONT_HEIGHT));
    g.drawText(m_nameAndVersion, header.withTrimmedLeft(HEADER_MARGIN), juce::Justification::centredLeft, false);
  }
}

void PRA32U2NativeAudioProcessorEditor::resized() {
  auto area = getLocalBounds();
  if (m_hasHeader) {
    auto header = area.removeFromTop(HEADER_HEIGHT);
    header.removeFromLeft(HEADER_MARGIN + m_nameAndVersionWidth + HEADER_MARGIN * 2);
    m_programChangeButton.setBounds(header.removeFromLeft(110).reduced(0, 5));
    header.removeFromLeft(HEADER_MARGIN * 2);
    m_randomizeSynthButton.setBounds(header.removeFromLeft(110).reduced(0, 5));
    header.removeFromLeft(HEADER_MARGIN);
    m_randomizeFxButton.setBounds(header.removeFromLeft(100).reduced(0, 5));
    header.removeFromLeft(HEADER_MARGIN * 2);
    m_synthIdButton.setBounds(header.removeFromLeft(80).reduced(0, 5));
  }
  m_viewport.setBounds(area.withTrimmedRight(RIGHT_MARGIN));
}

void PRA32U2NativeAudioProcessorEditor::showProgramChangeMenu() {
  // The items refer to the processor, which outlives the editor
  PRA32U2NativeAudioProcessor& processor = m_processor;

  juce::PopupMenu menu;
  for (int i = 0; i < PRA32U2NativeAudioProcessor::kNumFactoryPresets; ++i) {
    const int program = PRA32U2NativeAudioProcessor::kFactoryPresetFirst + i;
    menu.addItem(PRA32U2NativeAudioProcessor::getFactoryPresetName(program), [&processor, program] {
      processor.sendProgramChange(program);
    });
  }

  menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&m_programChangeButton));
}

void PRA32U2NativeAudioProcessorEditor::showSynthIdMenu() {
  // The items refer to the processor, which outlives the editor
  PRA32U2NativeAudioProcessor& processor = m_processor;

  static const char* const NAMES[PRA32U2NativeAudioProcessor::kNumSynthIds] = {
    "Synth ID 0 (as the Main Synth of PRA32-U2/M)",
    "Synth ID 1 (as Sub Synth 1)",
    "Synth ID 2 (as Sub Synth 2)",
    "Synth ID 3 (as Sub Synth 3)",
  };
  juce::PopupMenu menu;
  for (int id = 0; id < PRA32U2NativeAudioProcessor::kNumSynthIds; ++id) {
    menu.addItem(NAMES[id], true, processor.getSynthId() == id, [&processor, id] { processor.setSynthId(id); });
  }

  menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&m_synthIdButton));
}

void PRA32U2NativeAudioProcessorEditor::updateSynthIdButton() {
  const juce::String text = "Synth ID " + juce::String(m_processor.getSynthId());
  if (m_synthIdButton.getButtonText() != text) {
    m_synthIdButton.setButtonText(text);
  }
}

void PRA32U2NativeAudioProcessorEditor::timerCallback() {
  updateSynthIdButton();
}
