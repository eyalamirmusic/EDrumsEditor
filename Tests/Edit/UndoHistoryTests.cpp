#include <EDrums/Edit/Edit.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace EDrums;

namespace UndoHistoryTests
{
UndoHistory<int> makeHistory(int maxUndoSteps = 10)
{
    auto history = UndoHistory<int>(0, maxUndoSteps);
    history.push(1, "One");
    history.push(2, "Two");
    return history;
}

auto tStarts = test("UndoHistory/startsWithNothingToUndoOrRedo") = []
{
    auto history = UndoHistory<int>(7);

    check(history.getCurrent() == 7);
    check(!history.canUndo());
    check(!history.canRedo());
    check(!history.undo());
    check(!history.redo());
    check(history.getUndoDescription().empty());
    check(history.getRedoDescription().empty());
};

auto tPushes = test("UndoHistory/pushMakesAStateCurrent") = []
{
    auto history = makeHistory();

    check(history.getCurrent() == 2);
    check(history.canUndo());
    check(!history.canRedo());
    check(history.getNumUndoSteps() == 2);
    check(history.getUndoDescription() == "Two");
};

auto tUndoes = test("UndoHistory/undoAndRedoStepThroughTheStates") = []
{
    auto history = makeHistory();

    check(history.undo());
    check(history.getCurrent() == 1);
    check(history.getUndoDescription() == "One");
    check(history.getRedoDescription() == "Two");

    check(history.undo());
    check(history.getCurrent() == 0);
    check(!history.undo());
    check(history.getNumRedoSteps() == 2);

    check(history.redo());
    check(history.redo());
    check(history.getCurrent() == 2);
    check(!history.redo());
};

auto tClearsRedo = test("UndoHistory/pushDropsWhatCouldBeRedone") = []
{
    auto history = makeHistory();
    history.undo();
    history.undo();
    history.push(5, "Five");

    check(history.getCurrent() == 5);
    check(!history.canRedo());
    check(history.getNumUndoSteps() == 1);

    history.undo();
    check(history.getCurrent() == 0);
};

auto tMaxDepth = test("UndoHistory/keepsOnlyTheLatestSteps") = []
{
    auto history = makeHistory(2);
    history.push(3, "Three");

    check(history.getNumUndoSteps() == 2);
    check(history.undo());
    check(history.undo());
    check(!history.undo());
    check(history.getCurrent() == 1);
};

auto tNoDepth = test("UndoHistory/keepsNoStepsAtADepthOfZero") = []
{
    auto history = makeHistory(0);

    check(history.getCurrent() == 2);
    check(!history.canUndo());
};

auto tResets = test("UndoHistory/resetForgetsEveryStep") = []
{
    auto history = makeHistory();
    history.undo();
    history.reset(9);

    check(history.getCurrent() == 9);
    check(!history.canUndo());
    check(!history.canRedo());
};

auto tEditList = test("UndoHistory/undoesAnEditListEdit") = []
{
    auto history = UndoHistory<EditList>(EditList(1000));
    auto edited = history.getCurrent();
    edited.split(400);
    edited.moveSegment(1, 100);
    history.push(edited, "Move segment");

    check(history.getCurrent().getNumSegments() == 2);
    check(history.undo());
    check(history.getCurrent() == EditList(1000));
    check(history.redo());
    check(history.getCurrent() == edited);
};
} // namespace UndoHistoryTests
