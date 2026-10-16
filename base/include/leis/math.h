#pragma once

template<typename T>
constexpr T Min(T A, T B)
{
    return A < B ? A : B;
}

template<typename T>
constexpr T Max(T A, T B)
{
    return A > B ? A : B;
}

template<typename T>
constexpr T Clamp(T Lo, T Hi, T V)
{
    return Min(Max(V, Lo), Hi);
}

template<typename T>
constexpr T Sign(T V)
{
    return (T)((V > 0) - (V < 0));
}
