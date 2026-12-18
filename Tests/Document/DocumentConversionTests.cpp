#include <EDrums/Document/Document.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace DocumentConversionTests
{
// The value written as JSON text and read back.
template <typename T>
T throughJSON(const T& value)
{
    return Miro::createFromJSONString<T>(Miro::toJSONString(value));
}

TempoMap makeChangingTempoMap()
{
    return {
        {{.quarterNotes = 0.0, .bpm = 120.0}, {.quarterNotes = 8.0, .bpm = 90.0}},
        {{.quarterNotes = 0.0, .signature = {4, 4}},
         {.quarterNotes = 16.0, .signature = {6, 8}}}};
}

bool haveSameChanges(const TempoMap& a, const TempoMap& b)
{
    auto& tempoA = a.getTempoSegments();
    auto& tempoB = b.getTempoSegments();
    auto& meterA = a.getMeterSegments();
    auto& meterB = b.getMeterSegments();

    if (tempoA.size() != tempoB.size() || meterA.size() != meterB.size())
        return false;

    for (auto index = 0; index < tempoA.size(); ++index)
        if (tempoA[index].change != tempoB[index].change)
            return false;

    for (auto index = 0; index < meterA.size(); ++index)
        if (meterA[index].change != meterB[index].change)
            return false;

    return true;
}

EditList makeEditedList()
{
    auto list = EditList(48000);
    list.split(12000);
    list.split(30000);
    list.moveSegment(1, 500);
    list.setFades(1, 64, 128);
    return list;
}

Vector<Hit> makeHits()
{
    auto detected = Hit {.onsets = {{.track = 0,
                                     .onset = {.position = 1000, .strength = 0.9f},
                                     .alignedPosition = 1000},
                                    {.track = 2,
                                     .onset = {.position = 1040, .strength = 0.4f},
                                     .alignedPosition = 1010}},
                         .triggerTrack = 0,
                         .position = 1000,
                         .cutPoint = 904};

    auto placedByHand = Hit {.position = 5000, .cutPoint = 4904};

    return {detected, placedByHand};
}

bool haveSameHits(const Vector<Hit>& a, const Vector<Hit>& b)
{
    return toDocument(a) == toDocument(b);
}

auto tMix = test("Conversion/mixSurvivesJSON") = []
{
    auto mix =
        ChannelSettings {.gainDecibels = -6.5f, .muted = true, .soloed = true};

    check(fromDocument(throughJSON(toDocument(mix))) == mix);
};

auto tOnsetSettings = test("Conversion/onsetSettingsSurviveJSON") = []
{
    auto settings = OnsetSettings {.sensitivity = 0.8f,
                                   .minIntervalSeconds = 0.04,
                                   .fftSize = 2048,
                                   .hopSize = 256,
                                   .refineWindowSeconds = 0.002};

    auto loaded = fromDocument(throughJSON(toDocument(settings)));

    check(loaded.sensitivity == settings.sensitivity);
    check(loaded.minIntervalSeconds == settings.minIntervalSeconds);
    check(loaded.fftSize == settings.fftSize);
    check(loaded.hopSize == settings.hopSize);
    check(loaded.refineWindowSeconds == settings.refineWindowSeconds);
};

auto tTrack = test("Conversion/trackKeepsItsKindRoleAndMix") = []
{
    auto track = Track {.name = "Snare Top",
                        .kind = TrackKind::Drum,
                        .file = "/Songs/One/Audio/Snare Top.wav",
                        .mix = {.gainDecibels = -3.f},
                        .role = DrumRole::Snare};

    auto document = throughJSON(toDocument(track, "/Songs/One/One.edrums"));

    check(document.name == "Snare Top");
    check(document.kind == TrackKind::Drum);
    check(document.role == DrumRole::Snare);
    check(fromDocument(document.mix) == track.mix);
    check(document.file.relativePath == "Audio/Snare Top.wav");
};

auto tEditList = test("Conversion/editListSurvivesJSON") = []
{
    auto list = makeEditedList();

    auto loaded = fromDocument(throughJSON(toDocument(list)));

    check(loaded.has_value());
    check(*loaded == list);
};

auto tInvalidSegments =
    test("Conversion/editWithASegmentPastTheSourceIsRejected") = []
{
    auto document = toDocument(EditList(1000));
    document.segments[0].sourceLength = 2000;

    check(!fromDocument(document).has_value());
};

auto tNegativeTimeline =
    test("Conversion/editWithASegmentBeforeTheStartIsRejected") = []
{
    auto document = toDocument(EditList(1000));
    document.segments[0].timelineStart = -10;

    check(!fromDocument(document).has_value());
};

auto tTempoChanges = test("Conversion/tempoAndMeterChangesSurviveJSON") = []
{
    auto tempoMap = makeChangingTempoMap();
    auto midiFile = FileReference {.relativePath = "tempo.mid",
                                   .absolutePath = "/Songs/One/tempo.mid"};

    auto document = throughJSON(toDocument(tempoMap, midiFile));

    check(haveSameChanges(fromDocument(document), tempoMap));
    check(document.midiFile == midiFile);
};

auto tFixedTempo = test("Conversion/fixedTempoSurvivesJSONWithNoMidiFile") = []
{
    auto tempoMap = TempoMap::fixed(97.5, {7, 8});

    auto document = throughJSON(toDocument(tempoMap));
    auto loaded = fromDocument(document);

    check(haveSameChanges(loaded, tempoMap));
    check(loaded.getTempoAt(0.0) == 97.5);
    check(loaded.getTimeSignatureAt(0.0) == TimeSignature {7, 8});
    check(!document.midiFile.has_value());
};

auto tGrid = test("Conversion/gridDivisionAndSwingSurviveJSON") = []
{
    auto grid = Grid(TempoMap(), 48000.0, GridDivision::EighthTriplet, 0.4);

    auto loaded = fromDocument(throughJSON(toDocument(grid)), TempoMap(), 48000.0);

    check(loaded.getDivision() == GridDivision::EighthTriplet);
    check(loaded.getSwing() == 0.4);
};

auto tTransientSettings = test("Conversion/transientSettingsSurviveJSON") = []
{
    auto settings = TransientSettings {.hits = {.windowSeconds = 0.025,
                                                .preRollSeconds = 0.004,
                                                .confidentStrength = 0.35f},
                                       .maxAmbientDelaySeconds = 0.02};

    auto loaded = fromDocument(throughJSON(toDocument(settings)));

    check(toDocument(loaded) == toDocument(settings));
};

auto tHits = test("Conversion/hitsAndHandPlacedHitsSurviveJSON") = []
{
    auto hits = makeHits();

    auto loaded = fromDocument(throughJSON(toDocument(hits)));

    check(haveSameHits(loaded, hits));
    check(loaded[1].triggerTrack == Hit::noTrigger);
    check(loaded[1].onsets.empty());
};

auto tQuantize = test("Conversion/quantizeSettingsSurviveJSON") = []
{
    auto settings = getDefaultQuantizeSettings(44100.0);
    settings.strength = 0.6;

    auto loaded = fromDocument(throughJSON(toDocument(settings)));

    check(toDocument(loaded) == toDocument(settings));
};

auto tUnlimited = test("Conversion/unlimitedQuantizeLengthsSurviveJSON") = []
{
    auto loaded = fromDocument(throughJSON(toDocument(QuantizeSettings())));

    check(loaded.captureWindow == unlimitedFrames);
    check(loaded.maxFillLength == unlimitedFrames);
};
} // namespace DocumentConversionTests
