#pragma once

#include <initializer_list>

#include "traits.hpp"
#include "types.hpp"

namespace leis {
    template<typename T> struct span
    {
        T* Data = nullptr;
        size_t Size = 0;

        constexpr span() = default;

        constexpr span(T* Values, size_t Count) : Data(Values), Size(Count)
        {
        }

        template<size_t Count> constexpr span(T (&Values)[Count]) : Data(Values), Size(Count)
        {
        }

        template<typename U>
        constexpr span(span<U> Values)
            requires(detail::is_same_v<detail::remove_cv_t<U>, detail::remove_cv_t<T>> && detail::is_convertible_v<U*, T*>)
            : span(Values.Data, Values.Size)
        {
        }

        template<typename Container>
        constexpr span(Container&& Values)
            requires(
                detail::is_same_v<detail::remove_cv_t<detail::remove_pointer_t<decltype(Values.data())>>, detail::remove_cv_t<T>> && detail::is_convertible_v<decltype(Values.data()), T*> &&
                detail::is_convertible_v<decltype(Values.size()), size_t>
            )
            : span(Values.data(), Values.size())
        {
        }

        constexpr span(std::initializer_list<detail::remove_const_t<T>> Values)
            requires detail::is_const_v<T>
            : span(Values.begin(), Values.size())
        {
        }
    };

    struct byte_span
    {
        const byte* Data = nullptr;
        size_t Size = 0;

        constexpr byte_span() = default;

        byte_span(const void* Bytes, size_t ByteSize) : Data(static_cast<const byte*>(Bytes)), Size(ByteSize)
        {
        }

        template<typename T>
        byte_span(const T& Value)
            requires(__is_class(T) && !detail::is_volatile_v<T> && __is_trivially_copyable(T) && (sizeof(T) & 3u) == 0)
            : Data(reinterpret_cast<const byte*>(__builtin_addressof(Value))), Size(sizeof(T))
        {
        }
    };
} // namespace leis
