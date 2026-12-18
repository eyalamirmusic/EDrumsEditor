#include <EDrums/Session/Session.h>
#include <TestSupport/TestAudio.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace SessionTests
{
constexpr auto sampleRate = 48000.0;
constexpr auto blockSize = 512;
constexpr auto drumLength = 3000;
constexpr auto splitFrame = 1000;
constexpr auto moveOffset = 500;

float getDrumSample(int frame)
{
    return getRampSample(0, frame);
}

struct SessionFixture
{
    SessionFixture()
    {
        session.getPlayer().prepare({.sampleRate = sampleRate,
                                     .maxBlockSize = blockSize,
                                     .layout = MS::BusLayout::stereoOut()});
        importRamp(TrackKind::Drum, drumLength);
    }

    void importRamp(TrackKind kind, int numFrames)
    {
        auto file = writeWav(makeBuffer(1, numFrames, getRampSample), sampleRate);
        auto files = Vector<FilePath> {file.path()};
        session.importWavs(files, kind);
    }

    void splitAndMove()
    {
        session.splitAt(splitFrame);
        auto moved = Array<int, 1> {1};
        session.moveSegments(moved, moveOffset);
    }

    // What the player plays from the start: the left channel of every frame
    // up to the playback length.
    Vector<float> renderFromStart()
    {
        auto& player = session.getPlayer();
        auto settle = MS::Buffer(2, blockSize);

        session.stop();
        player.render(settle);
        session.setPosition(0);
        session.play();

        auto output = MS::Buffer(2, (int) session.getLength());
        player.render(output);

        auto rendered = Vector<float>();

        for (auto sample: output.getChannel(0))
            rendered.add(sample);

        return rendered;
    }

    Session session {AudioOutput::None};
};

auto tStartsEdit = test("Session/startsTheEditWithTheDrumTracks") = []
{
    auto fixture = SessionFixture();
    auto& session = fixture.session;

    check(session.getEditList() == EditList(drumLength));
    check(!session.canUndo());
    check(session.getLength() == drumLength);
};

auto tPlaysEdit = test("Session/playsTheEditedDrums") = []
{
    auto fixture = SessionFixture();
    fixture.splitAndMove();

    auto rendered = fixture.renderFromStart();

    check(fixture.session.getLength() == drumLength + moveOffset);
    check(rendered[500] == getDrumSample(500));
    check(rendered[1200] == 0.f);
    check(rendered[1600] == getDrumSample(1600 - moveOffset));
};

auto tUndoRedo = test("Session/undoAndRedoRestoreTheEditAndWhatPlays") = []
{
    auto fixture = SessionFixture();
    auto& session = fixture.session;
    fixture.splitAndMove();
    auto edited = session.getEditList();

    check(session.getUndoDescription() == "Move segments");
    check(session.undo());
    check(session.getUndoDescription() == "Split");
    check(session.getRedoDescription() == "Move segments");
    check(session.getEditList().getNumSegments() == 2);
    check(session.getLength() == drumLength);
    check(fixture.renderFromStart()[1200] == getDrumSample(1200));

    check(session.redo());
    check(!session.canRedo());
    check(session.getEditList() == edited);
    check(fixture.renderFromStart()[1200] == 0.f);
};

auto tIgnoresNoOps = test("Session/ignoresEditsThatChangeNothing") = []
{
    auto fixture = SessionFixture();
    auto& session = fixture.session;

    check(!session.splitAt(0));
    check(!session.removeSegment(5));
    check(!session.applyEdit(EditList(drumLength), "Same"));
    check(!session.applyEdit(EditList(drumLength * 2), "Other source"));
    check(!session.canUndo());
};

auto tAppliesWholeList = test("Session/appliesAWholeNewListAsOneStep") = []
{
    auto fixture = SessionFixture();
    auto& session = fixture.session;
    auto list = EditList(drumLength);
    list.split(splitFrame);
    list.setFades(1, 10, 20);

    check(session.applyEdit(list, "Quantize"));
    check(session.getEditList() == list);
    check(session.getUndoDescription() == "Quantize");

    check(session.removeSegment(0));
    check(session.getEditList().getNumSegments() == 1);
    check(session.undo());
    check(session.getEditList() == list);
};

auto tGuideKeepsEdit = test("Session/importingAGuideKeepsTheEdit") = []
{
    auto fixture = SessionFixture();
    auto& session = fixture.session;
    fixture.splitAndMove();
    auto edited = session.getEditList();

    fixture.importRamp(TrackKind::Guide, drumLength * 2);

    check(session.getEditList() == edited);
    check(session.canUndo());
    check(session.getLength() == drumLength * 2);
};

auto tDrumsRestartEdit = test("Session/importingDrumsStartsTheEditAgain") = []
{
    auto fixture = SessionFixture();
    auto& session = fixture.session;
    fixture.splitAndMove();

    fixture.importRamp(TrackKind::Drum, drumLength * 2);

    check(session.getEditList() == EditList(drumLength * 2));
    check(!session.canUndo());
};
} // namespace SessionTests
