#pragma once

#include <initializer_list>

#include "traits.hpp"
#include "types.hpp"

namespace leis {
    template<typename T> struct Span
    {
        T* data = nullptr;
        size_t size = 0;

        constexpr Span() = default;

        constexpr Span(T* values, size_t count) : data(values), size(count)
        {
        }

        template<size_t Count> constexpr Span(T (&values)[Count]) : data(values), size(Count)
        {
        }

        template<typename U>
        constexpr Span(Span<U> values)
            requires(detail::is_same_v<detail::remove_cv_t<U>, detail::remove_cv_t<T>> && detail::is_convertible_v<U*, T*>)
            : Span(values.data, values.size)
        {
        }

        template<typename Container>
        constexpr Span(Container&& values)
            requires(
                detail::is_same_v<detail::remove_cv_t<detail::remove_pointer_t<decltype(values.data())>>, detail::remove_cv_t<T>> && detail::is_convertible_v<decltype(values.data()), T*> &&
                detail::is_convertible_v<decltype(values.size()), size_t>
            )
            : Span(values.data(), values.size())
        {
        }

        constexpr Span(std::initializer_list<detail::remove_const_t<T>> values)
            requires detail::is_const_v<T>
            : Span(values.begin(), values.size())
        {
        }
    };

    struct ByteSpan
    {
        const byte* data = nullptr;
        size_t size = 0;

        constexpr ByteSpan() = default;

        ByteSpan(const void* bytes, size_t byte_size) : data(static_cast<const byte*>(bytes)), size(byte_size)
        {
        }

        template<typename T>
        ByteSpan(const T& value)
            requires(__is_class(T) && !detail::is_volatile_v<T> && __is_trivially_copyable(T) && (sizeof(T) & 3u) == 0)
            : data(reinterpret_cast<const byte*>(__builtin_addressof(value))), size(sizeof(T))
        {
        }
    };
} // namespace leis
