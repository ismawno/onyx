#pragma once

#include "editor_utils.hpp"
#include "tkit/utils/function.hpp"

#define EDITOR_MAX_UNDO_REDO_COMMANDS 256

namespace Engine
{
enum CommandAction : u8
{
    Command_Undo,
    Command_Redo,
};
struct Command
{
    virtual ~Command() = default;
    Command() = default;
    Command(const char *name) : Name(name)
    {
    }

    const char *Name = nullptr;

    virtual void Undo() = 0;
    virtual void Redo() = 0;

    void Do(const CommandAction action)
    {
        if (action == Command_Undo)
            Undo();
        else
            Redo();
    }
};

struct LambdaCommand final : Command
{
    LambdaCommand() = default;
    template <typename F1, typename F2>
    LambdaCommand(F1 &&undo, F2 &&redo, const char *name = nullptr)
        : Command(name), UndoFn(std::forward<F1>(undo)), RedoFn(std::forward<F2>(redo))
    {
    }

    TKit::TierFunction<void()> UndoFn;
    TKit::TierFunction<void()> RedoFn;

    void Undo() override
    {
        UndoFn();
    }
    void Redo() override
    {
        RedoFn();
    }
};

template <typename T> struct LambdaValueCommand final : Command
{
    LambdaValueCommand() = default;
    template <typename F>
    LambdaValueCommand(F &&undoRedo, const T &prev, const T &curr, const char *name = nullptr)
        : Command(name), UndoRedo(std::forward<F>(undoRedo)), Prev(prev), Current(curr)
    {
    }

    TKit::TierFunction<void(const T &)> UndoRedo;

    T Prev;
    T Current;

    void Undo() override
    {
        UndoRedo(Prev);
    }
    void Redo() override
    {
        UndoRedo(Current);
    }
};

struct UndoRedo
{
    CircularStack<Command *, EDITOR_MAX_UNDO_REDO_COMMANDS> UndoStack{};
    CircularStack<Command *, EDITOR_MAX_UNDO_REDO_COMMANDS> RedoStack{};

    bool CanUndo() const
    {
        return !UndoStack.IsEmpty();
    }
    bool CanRedo() const
    {
        return !RedoStack.IsEmpty();
    }

    const char *NextUndoName() const
    {
        return CanUndo() ? UndoStack.Top()->Name : nullptr;
    }
    const char *NextRedoName() const
    {
        return CanRedo() ? RedoStack.Top()->Name : nullptr;
    }

    void Clear();
    void Undo();
    void Redo();

    template <typename T> std::remove_cvref_t<T> *Do(T &&cmd)
    {
        RedoStack.Clear();
        TKit::TierAllocator *tier = TKit::GetTier();
        T *ncmd = tier->CreateWithHeader<std::remove_cvref_t<T>>(std::forward<T>(cmd));
        UndoStack.Push(ncmd);
        return ncmd;
    }
};

} // namespace Engine
