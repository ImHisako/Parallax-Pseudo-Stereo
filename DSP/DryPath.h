#pragma once

#include <algorithm>

namespace parallax
{
    inline void duplicateMono(const float* left, float* right, int samples) noexcept
    {
        std::copy_n(left, samples, right);
    }
}
