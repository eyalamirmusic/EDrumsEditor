#include "TempoBar.h"

namespace EDrums::App
{
constexpr auto padding = 4.f;
constexpr auto gap = 6.f;
constexpr auto labelWidth = 44.f;
constexpr auto bpmWidth = 64.f;
constexpr auto signatureWidth = 72.f;
constexpr auto importWidth = 220.f;
constexpr auto divisionWidth = 80.f;

std::string describeTempoSource(const std::optional<FilePath>& midiFile)
{
    return midiFile ? "Tempo map from " + midiFile->fileName() : "Fixed tempo";
}

void showMidiImportError(const FilePath& file)
{
    Apps::showAlert(
        {.title = "The tempo map was not imported",
         .message = Strings::format(
             "{} could not be read as a MIDI file with musical time. SMPTE-timed "
             "files have no tempo map.",
             file.fileName()),
         .icon = Apps::AlertIcon::warning});
}

TempoBar::TempoBar()
{
    tempoLabel.setThemeColour(UI::ThemeKeys::dimText);
    gridLabel.setThemeColour(UI::ThemeKeys::dimText);
    gridLabel.setJustification(UI::Justification::Right);
    source.setThemeColour(UI::ThemeKeys::dimText);

    fillChoices();
    wireControls();
    showTempoMap(shown);

    addChildren(
        {tempoLabel, bpm, signature, importMidi, source, gridLabel, division});
}

void TempoBar::fillChoices()
{
    for (auto meter: getCommonTimeSignatures())
        signature.addItem(formatTimeSignature(meter));

    for (auto choice: getGridDivisions())
        division.addItem(getDivisionName(choice));

    division.setSelectedIndex(getDivisionIndex(defaultGridDivision));
}

void TempoBar::wireControls()
{
    bpm.onReturnKey = [this](const std::string&) { applyFixedTempo(); };
    bpm.onFocusChange = [this](bool focused)
    {
        if (!focused)
            applyFixedTempo();
    };

    signature.onChange = [this](int) { applyFixedTempo(); };
    importMidi.onClick = [this] { chooseMidiFile(); };

    division.onChange = [this](int index)
    { onDivisionChange(getGridDivisions()[index]); };
}

void TempoBar::showTempoMap(const TempoMap& tempoMap,
                            const std::optional<FilePath>& midiFile)
{
    shown = tempoMap;
    shownMidiFile = midiFile;

    bpm.setText(formatBpm(tempoMap.getTempoAt(0.0)));
    signature.setSelectedIndex(
        getTimeSignatureIndex(tempoMap.getTimeSignatureAt(0.0)));
    source.setText(describeTempoSource(midiFile));
}

void TempoBar::showDivision(GridDivision newDivision)
{
    division.setSelectedIndex(getDivisionIndex(newDivision));
}

void TempoBar::applyFixedTempo()
{
    auto tempo = parseBpm(bpm.getText());
    auto meterIndex = signature.getSelectedIndex();

    if (!tempo || meterIndex < 0)
    {
        showTempoMap(shown, shownMidiFile);
        return;
    }

    auto meter = getCommonTimeSignatures()[meterIndex];

    if (!isFixedTempo(shown, *tempo, meter))
        changeTempoMap(TempoMap::fixed(*tempo, meter), {});
}

void TempoBar::chooseMidiFile()
{
    auto options = Apps::FilePickerOptions {.allowedExtensions = {"mid", "midi"},
                                            .title = "Import a tempo map"};

    Apps::chooseFileAsync(options,
                          [this](const std::optional<std::string>& file)
                          {
                              if (file)
                                  importMidiFile(FilePath(*file));
                          });
}

void TempoBar::importMidiFile(const FilePath& file)
{
    auto tempoMap = loadMidiTempoMap(file);

    if (!tempoMap)
    {
        showMidiImportError(file);
        return;
    }

    changeTempoMap(*tempoMap, file);
}

void TempoBar::changeTempoMap(const TempoMap& tempoMap,
                              const std::optional<FilePath>& midiFile)
{
    showTempoMap(tempoMap, midiFile);
    onTempoMapChange(tempoMap, midiFile);
}

void TempoBar::resized()
{
    auto area = getLocalBounds().inset(padding);

    tempoLabel.setBounds(area.removeFromLeft(labelWidth));
    bpm.setBounds(area.removeFromLeft(bpmWidth));
    area.removeFromLeft(gap);
    signature.setBounds(area.removeFromLeft(signatureWidth));
    area.removeFromLeft(gap);
    importMidi.setBounds(area.removeFromLeft(importWidth));
    area.removeFromLeft(gap);

    division.setBounds(area.removeFromRight(divisionWidth));
    gridLabel.setBounds(area.removeFromRight(labelWidth));
    area.removeFromRight(gap);
    source.setBounds(area);
}
} // namespace EDrums::App
