#pragma once
#include "Spatial.h"

#if PARALLAX_HAS_SSE2
namespace parallax
{
    // Quattro sorgenti, una per corsia. Stessa ricorrenza per campione di
    // VoiceScene::Source, anche quando si attraversa il piano mediano.
    class VoiceBatch
    {
        struct Geometry
        {
            __m128 x, y, z, distance, air;
        };
        Geometry current {}, target {};
        __m128 low {}, offset {}, samples {};
        static float lane(__m128 v, size_t i) noexcept
        {
            alignas(16) float data[4];
            _mm_store_ps(data, v);
            return data[i];
        }

    public:
        Direction direction(size_t i) const noexcept
        {
            return { lane(current.x, i), lane(current.y, i), lane(current.z, i) };
        }

        float distance(size_t i) const noexcept { return lane(current.distance, i); }

        template<class Source>
        void load(const Source* s, bool entering) noexcept
        {
            const auto gather = [s](auto get)
            {
                return _mm_setr_ps(get(s[0]), get(s[1]), get(s[2]), get(s[3]));
            };
            if (entering)
            {
                current.x = gather([](const auto& v) { return v.position.x; });
                current.y = gather([](const auto& v) { return v.position.y; });
                current.z = gather([](const auto& v) { return v.position.z; });
                current.distance = gather([](const auto& v) { return v.distance; });
                current.air = gather([](const auto& v) { return v.air; });
                low = gather([](const auto& v) { return v.low; });
            }
            target.x = gather([](const auto& v) { return v.target.x; });
            target.y = gather([](const auto& v) { return v.target.y; });
            target.z = gather([](const auto& v) { return v.target.z; });
            target.distance = gather([](const auto& v) { return v.targetDistance; });
            target.air = gather([](const auto& v) { return v.targetAir; });
        }

        template<class Source>
        void store(Source* s) const noexcept
        {
            for (size_t j = 0; j < 4; ++j)
            {
                s[j].position = direction(j);
                s[j].distance = distance(j);
                s[j].air = lane(current.air, j);
                s[j].low = lane(low, j);
                s[j].stationary = false;
            }
        }

        void filter(const float* input, const VoicePoint* p, float slew, float* output) noexcept
        {
            const auto k = _mm_set1_ps(slew);
            const auto follow = [k](__m128& v, __m128 t)
            {
                v = _mm_add_ps(v, _mm_mul_ps(k, _mm_sub_ps(t, v)));
            };
            follow(current.x, target.x);
            follow(current.y, target.y);
            follow(current.z, target.z);
            follow(current.distance, target.distance);
            follow(current.air, target.air);
            offset = _mm_andnot_ps(_mm_set1_ps(-0.0f), current.y);
            const auto tint = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(0.16f), current.z),
                                         _mm_mul_ps(_mm_set1_ps(0.1f), current.x));
            const auto pole = _mm_sub_ps(_mm_set1_ps(1), _mm_mul_ps(_mm_set1_ps(0.85f), current.air));
            const auto gain = _mm_sub_ps(_mm_set1_ps(1.45f), _mm_mul_ps(_mm_set1_ps(1.05f), current.air));
            const auto v = _mm_loadu_ps(input);
            low = _mm_add_ps(low, _mm_mul_ps(pole, _mm_sub_ps(v, low)));
            const auto level = _mm_setr_ps(p[0].level, p[1].level, p[2].level, p[3].level);
            samples = _mm_mul_ps(level, _mm_add_ps(_mm_mul_ps(low, gain), _mm_mul_ps(tint, _mm_sub_ps(v, low))));
            _mm_storeu_ps(output, samples);
        }

        void mix(const EarHistory<maxCopies>& history, float delay, size_t first,
                 float weight, bool needMid, float& side, float& mid) const noexcept
        {
            const auto far = history.readFour(_mm_mul_ps(_mm_set1_ps(delay), offset), first);
            const auto f = _mm_mul_ps(far, _mm_sub_ps(_mm_set1_ps(1), _mm_mul_ps(_mm_set1_ps(0.65f), offset)));
            const auto n = _mm_mul_ps(samples, _mm_add_ps(_mm_set1_ps(1), _mm_mul_ps(_mm_set1_ps(0.42f), offset)));
            const auto flip = _mm_and_ps(_mm_cmplt_ps(current.y, _mm_setzero_ps()), _mm_set1_ps(-0.0f));
            const auto accumulate = [weight](float& out, __m128 values)
            {
                // Conserva l'ordine A..H anche nella riduzione orizzontale.
                alignas(16) float a[4];
                _mm_store_ps(a, _mm_mul_ps(_mm_set1_ps(weight), values));
                for (auto v : a) out += v;
            };
            accumulate(side, _mm_xor_ps(_mm_sub_ps(n, f), flip));
            if (needMid) accumulate(mid, _mm_add_ps(n, f));
        }
    };
}
#endif
