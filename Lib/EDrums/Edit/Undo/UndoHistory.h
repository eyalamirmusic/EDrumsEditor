#pragma once

#include <EDrums/Core/Core.h>

#include <string>

namespace EDrums
{
// Undo and redo by whole snapshots of a value: each step stores the state it led
// to, with a description of the change ("Split", "Move segments"). Suits small
// value types such as an EditList, where a copy is cheap and complete.
//
// Pushing a state drops every step that could be redone. Only the latest
// maxUndoSteps steps are kept; the oldest fall off. Not thread safe.
template <typename T>
class UndoHistory
{
public:
    static constexpr int defaultMaxUndoSteps = 200;

    explicit UndoHistory(T initialState, int maxUndoStepsToUse = defaultMaxUndoSteps)
        : maxUndoSteps(std::max(maxUndoStepsToUse, 0))
    {
        reset(std::move(initialState));
    }

    const T& getCurrent() const noexcept { return steps[current].state; }

    // Makes the state current, as a step undo can take back.
    void push(T state, std::string description)
    {
        steps.removeRange(current + 1, steps.size());
        steps.add({std::move(state), std::move(description)});

        if (steps.size() > maxUndoSteps + 1)
            steps.removeAt(0);

        current = steps.size() - 1;
    }

    // Forgets every step and starts again from the state.
    void reset(T state)
    {
        steps.clear();
        steps.add({std::move(state), {}});
        current = 0;
    }

    bool canUndo() const noexcept { return current > 0; }
    bool canRedo() const noexcept { return current < steps.size() - 1; }

    int getNumUndoSteps() const noexcept { return current; }
    int getNumRedoSteps() const noexcept { return steps.size() - 1 - current; }

    // What undo() or redo() would change; empty when there is nothing to.
    std::string getUndoDescription() const
    {
        return canUndo() ? steps[current].description : std::string();
    }

    std::string getRedoDescription() const
    {
        return canRedo() ? steps[current + 1].description : std::string();
    }

    // Each returns false, changing nothing, when there is no step to take.
    bool undo() noexcept
    {
        if (!canUndo())
            return false;

        --current;
        return true;
    }

    bool redo() noexcept
    {
        if (!canRedo())
            return false;

        ++current;
        return true;
    }

private:
    struct Step
    {
        T state;
        std::string description;
    };

    Vector<Step> steps;
    int current = 0;
    int maxUndoSteps = defaultMaxUndoSteps;
};
} // namespace EDrums
