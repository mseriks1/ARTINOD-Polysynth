#pragma once

#include <cmath>
#include <vector>

namespace testhelpers
{
/** Estimates frequency from upward zero crossings, with linear interpolation. */
inline double estimateFrequency (const std::vector<float>& x, double sampleRate)
{
    double first = -1.0, last = -1.0;
    int crossings = 0;
    for (size_t i = 1; i < x.size(); ++i)
    {
        if (x[i - 1] < 0.0f && x[i] >= 0.0f)
        {
            const double frac = x[i - 1] / (x[i - 1] - x[i]);
            const double t = (double) (i - 1) + frac;
            if (first < 0.0)
                first = t;
            last = t;
            ++crossings;
        }
    }
    if (crossings < 2)
        return 0.0;
    return sampleRate * (crossings - 1) / (last - first);
}

inline double cents (double measured, double expected) { return 1200.0 * std::log2 (measured / expected); }

inline double rms (const std::vector<float>& x, size_t from = 0)
{
    double s = 0.0;
    for (size_t i = from; i < x.size(); ++i)
        s += (double) x[i] * x[i];
    return std::sqrt (s / (double) (x.size() - from));
}
} // namespace testhelpers
