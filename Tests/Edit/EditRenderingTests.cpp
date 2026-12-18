#include <EDrums/Edit/Edit.h>
#include <TestSupport/TestAudio.h>

#include <eacp/Core/Maths/Constants.h>
#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;
using namespace EDrums::Testing;

namespace EditRenderingTests
{
constexpr auto sourceLength = 2000;

MS::Buffer makeSource()
{
    return makeBuffer(2, sourceLength, getRampSample);
}

// The timeline frames [start, start + length) of one channel, rendered in
// blocks of blockSize frames.
Vector<float> render(const EditList& list,
                     const MS::Buffer& source,
                     int channel,
                     FrameCount start,
                     int length,
                     int blockSize)
{
    auto reader = BufferSourceReader(source);
    auto output = Vector<float>(length);
    auto span = Span<float>(output);

    for (auto done = 0; done < length; done += blockSize)
    {
        auto block = span.subspan(done, std::min(blockSize, length - done));
        renderChannel(list, reader, channel, start + done, block);
    }

    return output;
}

Vector<float> renderAll(const EditList& list, const MS::Buffer& source, int channel)
{
    auto length = (int) list.getTimelineLength();
    return render(list, source, channel, 0, length, length);
}

Vector<float> getSourceFrames(const MS::Buffer& source, int channel)
{
    auto frames = Vector<float>(source.getNumSamples());

    for (auto frame = 0; frame < source.getNumSamples(); ++frame)
        frames[frame] = source.getChannel(channel)[frame];

    return frames;
}

EditList makeEditedList()
{
    auto list = EditList(sourceLength);
    list.split(300);
    list.split(900);
    list.split(1500);
    list.moveSegment(1, 77);
    list.moveSegment(3, 250);
    list.setTimelineEnd(0, 420);
    list.setFades(0, 40, 120);
    list.setFades(1, 43, 100);
    list.setFades(3, 0, 333);
    return list;
}

auto tUntouched = test("EditRendering/rendersAnUntouchedListAsItsSource") = []
{
    auto source = makeSource();
    auto list = EditList(sourceLength);

    check(renderAll(list, source, 0) == getSourceFrames(source, 0));
    check(renderAll(list, source, 1) == getSourceFrames(source, 1));
};

auto tSplit = test("EditRendering/rendersAnUnmovedSplitAsItsSource") = []
{
    auto source = makeSource();
    auto list = EditList(sourceLength);
    list.split(1);
    list.split(500);
    list.split(1234);
    list.split(1999);

    check(list.getNumSegments() == 5);
    check(renderAll(list, source, 0) == getSourceFrames(source, 0));
};

auto tBlocks = test("EditRendering/rendersTheSameWhateverTheBlockSize") = []
{
    auto source = makeSource();
    auto list = makeEditedList();
    auto length = (int) list.getTimelineLength() + 50;
    auto whole = render(list, source, 1, 0, length, length);

    for (auto blockSize: {1, 7, 64, 256, 257, 1000})
        check(render(list, source, 1, 0, length, blockSize) == whole);

    auto offsetPart = render(list, source, 1, 333, 500, 33);
    for (auto frame = 0; frame < 500; ++frame)
        check(offsetPart[frame] == whole[333 + frame]);
};

auto tGaps = test("EditRendering/rendersGapsAsSilence") = []
{
    auto source = makeSource();
    auto list = EditList(sourceLength);
    list.split(1000);
    list.moveSegment(1, 100);
    auto output = renderAll(list, source, 0);

    check(output[999] == source.getChannel(0)[999]);
    for (auto frame = 1000; frame < 1100; ++frame)
        check(output[frame] == 0.f);
    check(output[1100] == source.getChannel(0)[1000]);
};

auto tBeyond = test("EditRendering/rendersSilenceBeforeAndAfterTheEdit") = []
{
    auto source = makeSource();
    auto list = EditList(100);
    auto output = render(list, source, 0, -20, 200, 200);

    check(output[19] == 0.f);
    check(output[20] == source.getChannel(0)[0]);
    check(output[119] == source.getChannel(0)[99]);
    check(output[120] == 0.f);
};

auto tMoved = test("EditRendering/playsAMovedSegmentFromItsSource") = []
{
    auto source = makeSource();
    auto list = EditList(sourceLength);
    list.split(500);
    list.moveSegment(1, -200);
    auto output = render(list, source, 0, 300, 200, 200);

    for (auto frame = 0; frame < 200; ++frame)
    {
        auto expected =
            source.getChannel(0)[300 + frame] + source.getChannel(0)[500 + frame];
        check(output[frame] == expected);
    }
};

auto tFades = test("EditRendering/scalesFramesByTheSegmentFades") = []
{
    auto source = makeConstantBuffer(1, 100, 1.f);
    auto list = EditList(100);
    list.setFades(0, 10, 20);
    auto output = renderAll(list, source, 0);

    check(output[0] == getFadeInGain(0, 10));
    check(output[9] == getFadeInGain(9, 10));
    check(output[50] == 1.f);
    check(output[80] == getFadeOutGain(0, 20));
    check(output[99] == getFadeOutGain(19, 20));
};

auto tCrossfade = test("EditRendering/crossfadesOverlappingFadesAtEqualPower") = []
{
    constexpr auto fadeLength = 64;
    auto list = EditList(1000);
    list.split(500);
    list.moveSegment(1, -fadeLength);
    list.setFadeOut(0, fadeLength);
    list.setFadeIn(1, fadeLength);

    auto& outgoing = list.getSegments()[0];
    auto& incoming = list.getSegments()[1];

    for (auto frame = 500 - fadeLength; frame < 500; ++frame)
    {
        auto out = outgoing.getGainAt(frame);
        auto in = incoming.getGainAt(frame);
        check(eacp::Maths::nearlyEqual(out * out + in * in, 1.f, 1e-6f));
    }

    auto source = makeConstantBuffer(1, 1000, 1.f);
    auto output = renderAll(list, source, 0);

    for (auto frame = 500 - fadeLength; frame < 500; ++frame)
        check(eacp::Maths::nearlyEqual(output[frame],
                                       outgoing.getGainAt(frame)
                                           + incoming.getGainAt(frame),
                                       1e-6f));
};

auto tMissingChannel = test("EditRendering/rendersSilenceForAMissingChannel") = []
{
    auto source = makeConstantBuffer(1, 100, 1.f);
    auto output = renderAll(EditList(100), source, 1);

    for (auto sample: output)
        check(sample == 0.f);
};

auto tReader = test("EditRendering/bufferReaderFillsWhatTheSourceLacks") = []
{
    auto source = makeSource();
    auto reader = BufferSourceReader(source);
    auto frames = Vector<float>(10);

    reader.read(1, -3, frames);
    check(frames[2] == 0.f);
    check(frames[3] == source.getChannel(1)[0]);

    reader.read(0, sourceLength - 4, frames);
    check(frames[3] == source.getChannel(0)[sourceLength - 1]);
    check(frames[4] == 0.f);
};
} // namespace EditRenderingTests
