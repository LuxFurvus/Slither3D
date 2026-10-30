
#pragma once

#include <limits>


struct FSlitherSettingsValidation
{
public:

    static constexpr float MaximumFloat
        = std::numeric_limits<float>::max();

    static constexpr double MaximumDouble
        = std::numeric_limits<double>::max();

public:

    static constexpr bool IsInRange(
        const double Value,
        const double Minimum,
        const double Maximum)
    {
        return Value >= Minimum && Value <= Maximum;
    }
};
