#pragma once

#include <algorithm>
#include <array>
#include <cmath>

#if !defined(PARALLAX_FORCE_SCALAR) && (defined(__SSE2__) || defined(_M_X64))
 #include <emmintrin.h>
 #define PARALLAX_HAS_SSE2 1
#else
 #define PARALLAX_HAS_SSE2 0
#endif

namespace parallax
{
    // Dati contigui per quattro butterfly indipendenti. Nessuna dipendenza
    // da AVX, FMA, librerie FFT o piani creati alla prima elaborazione.
    template<int n>
    class Fourier
    {
        static_assert(n >= 8 && (n & (n - 1)) == 0);

    public:
        static constexpr bool simd = PARALLAX_HAS_SSE2 != 0;

        void prepare() noexcept
        {
            constexpr double twoPi = 6.283185307179586;
            for (int i = 0; i < n; ++i)
            {
                window[i] = float(0.5 - 0.5 * std::cos(twoPi * i / n));
                int reversed = 0;
                for (int k = 1; k < n; k <<= 1)
                    reversed = (reversed << 1) | ((i & k) != 0 ? 1 : 0);
                permutation[i] = reversed;
            }
            for (int half = 1; half < n; half *= 2)
                for (int j = 0; j < half; ++j)
                {
                    const float phase = float(-twoPi * j / (2 * half));
                    wr[half + j] = std::cos(phase);
                    wi[half + j] = std::sin(phase);
                }
        }

        void analyse(const std::array<float, n>& ring, int cursor) noexcept
        {
            for (int i = 0; i < n; ++i)
                real[permutation[i]] = ring[(cursor + i) & (n - 1)] * window[i];

            // I primi due stadi sfruttano l'ingresso reale e le sole
            // rotazioni 1 e -j. Ogni posizione immaginaria viene riscritta.
            for (int i = 0; i < n; i += 4)
            {
                const float a = real[i] + real[i + 1], b = real[i] - real[i + 1];
                const float c = real[i + 2] + real[i + 3], d = real[i + 2] - real[i + 3];
                real[i] = a + c;
                real[i + 2] = a - c;
                real[i + 1] = real[i + 3] = b;
                imag[i] = imag[i + 2] = 0;
                imag[i + 1] = -d;
                imag[i + 3] = d;
            }
            for (int half = 4; half < n; half *= 2)
                for (int start = 0; start < n; start += 2 * half)
                {
                  #if PARALLAX_HAS_SSE2
                    for (int j = 0; j < half; j += 4)
                    {
                        const int a = start + j, b = a + half;
                        const auto x = _mm_load_ps(real.data() + b), y = _mm_load_ps(imag.data() + b);
                        const auto re = _mm_load_ps(wr.data() + half + j);
                        const auto im = _mm_load_ps(wi.data() + half + j);
                        const auto r = _mm_sub_ps(_mm_mul_ps(x, re), _mm_mul_ps(y, im));
                        const auto s = _mm_add_ps(_mm_mul_ps(x, im), _mm_mul_ps(y, re));
                        const auto ar = _mm_load_ps(real.data() + a), ai = _mm_load_ps(imag.data() + a);
                        _mm_store_ps(real.data() + a, _mm_add_ps(ar, r));
                        _mm_store_ps(imag.data() + a, _mm_add_ps(ai, s));
                        _mm_store_ps(real.data() + b, _mm_sub_ps(ar, r));
                        _mm_store_ps(imag.data() + b, _mm_sub_ps(ai, s));
                    }
                  #else
                    for (int j = 0; j < half; ++j)
                    {
                        const int a = start + j, b = a + half;
                        const float r = real[b] * wr[half + j] - imag[b] * wi[half + j];
                        const float s = real[b] * wi[half + j] + imag[b] * wr[half + j];
                        real[b] = real[a] - r;
                        imag[b] = imag[a] - s;
                        real[a] += r;
                        imag[a] += s;
                    }
                  #endif
                }
        }

        float power(int i) const noexcept { return real[i] * real[i] + imag[i] * imag[i]; }

    private:
        alignas(16) std::array<float, n> real {}, imag {}, wr {}, wi {};
        std::array<float, n> window {};
        std::array<int, n> permutation {};
    };
}

#undef PARALLAX_HAS_SSE2
