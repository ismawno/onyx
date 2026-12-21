#pragma once

#include "identity.hpp"
#include "tkit/utils/bit.hpp"
#include "tkit/container/hive.hpp"
#include "tkit/container/stack_array.hpp"

namespace Engine
{
template <typename T, u32 N> class CircularStack
{
    static_assert(TKit::IsPowerOfTwo(N), "[ONYX][C-STACK] N must be a power of 2");

  public:
    void Clear()
    {
        m_Size = 0;
        m_Cursor = 0;
    }

    void Push(const T &elm)
    {
        m_Stack[m_Cursor] = elm;
        m_Cursor = normalizeIndex(m_Cursor + 1);
        if (m_Size < N)
            ++m_Size;
    }
    T Pop()
    {
        const T cmd = m_Stack[--m_Cursor];
        --m_Size;
        m_Stack[m_Cursor] = T{};
        return cmd;
    }

    const T &Top() const
    {
        return m_Stack[m_Cursor - 1];
    }
    T &Top()
    {
        return m_Stack[m_Cursor - 1];
    }

    template <typename F> void Each(F func)
    {
        for (u32 i = 0; i < m_Size; ++i)
            func(m_Stack[normalizeIndex(m_Cursor + i)]);
    }

    bool IsEmpty() const
    {
        return m_Size == 0;
    }

    const T &operator[](const u32 idx) const
    {
        return m_Stack[idx];
    }
    T &operator[](const u32 idx)
    {
        return m_Stack[idx];
    }

  private:
    static u32 normalizeIndex(const u32 idx)
    {
        return idx & (N - 1);
    }
    TKit::FixedArray<T, N> m_Stack{};
    u32 m_Cursor = 0;
    u32 m_Size = 0;
};

template <typename Id> struct SortedNameIds
{
    TKit::TierArray<TKit::TierString> Names{};
    TKit::TierArray<Identity<Id>> Ids{};

    Identity<Id> GetIdentity(const u32 idx) const
    {
        return idx < Ids.GetSize() ? Ids[idx] : Identity<Id>{};
    }
};

template <typename T, typename Id>
void FillSortedNameIds(SortedNameIds<Id> &arr, const TKit::TierHive<T, Id> &elements,
                       const TKit::TierString &prefix = {})
{
    arr.Names.Reserve(elements.GetSize());
    arr.Ids.Reserve(elements.GetSize());

    elements.IterateByInsertionOrder([&](const T &element) {
        if (prefix.IsEmpty())
            arr.Names.Append(element.Name);
        else
            arr.Names.Append(TKit::TierString::Format("{}-{}", prefix, element.Name));
        arr.Ids.Append(element.Id);
    });
}

template <typename T, typename Id> SortedNameIds<Id> CreateSortedNameIds(const TKit::TierHive<T, Id> &elements)
{
    SortedNameIds<Id> array{};
    FillSortedNameIds(array, elements);
    return array;
}

template <typename T, typename Id> TKit::StackArray<Id> CreateIdArray(const TKit::TierHive<T, Id> &elements)
{
    TKit::StackArray<Id> ids{};
    ids.Reserve(elements.GetSize());

    elements.IterateByInsertionOrder([&](const Id id) { ids.Append(id); });
    return ids;
}

TKit::TierPath GetHomePath();
TKit::TierPath GetConfigPath();

ONYX_NO_DISCARD Result<TKit::StackArray<TKit::TierPath>> LoadRecentProjects();
ONYX_NO_DISCARD Result<> UpdateRecentProjects(const TKit::TierPath &path);
} // namespace Engine
