#pragma once

#include <EDrums/Timeline/Timeline.h>
#include <EDrums/Timing/Timing.h>

#include <eacp/UI/UI.h>

namespace EDrums::App
{
using namespace eacp;

// The song's timing: a fixed tempo and time signature, or a tempo map imported
// from a MIDI file, and the grid division the timeline draws. Typing a tempo or
// choosing a signature replaces the tempo map with a fixed one; a MIDI file
// that cannot be imported is reported in an alert and changes nothing.
class TempoBar final : public UI::Component
{
public:
    static constexpr float preferredHeight = 36.f;

    TempoBar();

    // Shows the map's opening tempo and meter, and where it came from.
    void showTempoMap(const TempoMap& tempoMap, std::string source);

    // Takes the file's tempo map, or says why it cannot.
    void importMidiFile(const FilePath& file);

    std::function<void(const TempoMap&)> onTempoMapChange = [](const TempoMap&) {};
    std::function<void(GridDivision)> onDivisionChange = [](GridDivision) {};

    void resized() override;

private:
    void wireControls();
    void fillChoices();
    void applyFixedTempo();
    void chooseMidiFile();
    void changeTempoMap(const TempoMap& tempoMap, std::string source);

    TempoMap shown;

    UI::Label tempoLabel {"Tempo"};
    UI::TextEditor bpm;
    UI::ComboBox signature;
    UI::Button importMidi {"Import tempo map from MIDI..."};
    UI::Label source;
    UI::Label gridLabel {"Grid"};
    UI::ComboBox division;
};

// Tells the user the MIDI file gave no tempo map, and why that may be.
void showMidiImportError(const FilePath& file);
} // namespace EDrums::App
