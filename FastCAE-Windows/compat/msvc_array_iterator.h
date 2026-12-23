// 新版 MSVC（14.4x 起）移除了 stdext::make_checked_array_iterator，
// 而 Qt 5.14 的 qvector.h / qlist.h / qvarlengtharray.h 仍在使用它。
// 通过 /FI 强制包含本头，为这些 Qt 版本补上等价实现（不做边界检查）。
#pragma once

#include <cstddef>
#include <iterator>

namespace stdext
{
    template <class T>
    T* make_checked_array_iterator(T* ptr, std::size_t)
    {
        return ptr;
    }

    template <class T>
    T* make_unchecked_array_iterator(T* ptr)
    {
        return ptr;
    }
}
