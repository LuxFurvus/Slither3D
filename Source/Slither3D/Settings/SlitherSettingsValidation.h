
#pragma once


struct FSlitherSettingsValidation
{
public:

    static constexpr bool IsInRange(
        const double Value,
        const double Minimum,
        const double Maximum)
    {
        return Value >= Minimum && Value <= Maximum;
    }

    // Constexpr counterpart of FMath::IsNearlyEqual()
    static constexpr bool IsNearlyEqual(
        const double First,
        const double Second,
        const double Tolerance)
    {
        const double Difference = First - Second;

        const double AbsoluteDifference =
            Difference < 0.0 ? -Difference : Difference;

        return AbsoluteDifference <= Tolerance;
    }
};
