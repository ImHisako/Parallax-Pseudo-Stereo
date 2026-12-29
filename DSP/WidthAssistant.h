#pragma once
#include "Analysis.h"
#include "Controls.h"

namespace parallax
{
    // Stima delle potenze sul segnale in ingresso e sul Side sintetizzato
    // prima del mix. La stima del riferimento non conserva campioni audio.
    class WidthAssistant
    {
    public:
        void prepare(double rate) noexcept
        {
            AnalysisSettings s { rate };
            follow = s.follow(200);
            attack = s.follow(45);
            relax = s.follow(250);
            reset();
        }

        void reset() noexcept
        {
            midPower = sidePower = addedPower = 0;
            automatic = targetAuto = matched = targetMatch = 1;
            countdown = 0;
        }

        float process(float mid, float side, float addition, const Controls& c, SourceKind kind) noexcept
        {
            midPower += follow * (mid * mid - midPower);
            sidePower += follow * (side * side - sidePower);
            addedPower += follow * (addition * addition - addedPower);
            if (--countdown <= 0)
            {
                countdown = 64;
                const float existing = sidePower / (midPower + sidePower + 1.e-9f);
                const float weight = kind == SourceKind::attack ? 0.62f
                                   : kind == SourceKind::broad ? 0.88f : 1.0f;
                targetAuto = weight * (1.0f - 0.75f * existing);
                targetMatch = 1;
                if (c.referenceMatch > 0 && midPower > 1.e-6f && addedPower > 1.e-10f)
                {
                    // Approssima potenze incoerenti. Non si può togliere il Side originale.
                    const float desired = std::max(0.0f, midPower * c.referencePower - sidePower);
                    targetMatch = std::min(1.6f, std::sqrt(desired / addedPower));
                }
            }
            automatic += (targetAuto < automatic ? attack : relax) * (targetAuto - automatic);
            matched += relax * (targetMatch - matched);
            const float a = 1.0f + c.autoMode * (automatic - 1.0f);
            const float m = 1.0f + c.referenceMatch * (matched - 1.0f);
            return a * std::min(2.0f, c.width * m);
        }

        // Sentinella negativa in silenzio o con ingresso solo Mid o solo Side.
        float referenceRatio() const noexcept
        {
            return midPower > 1.e-6f && sidePower > 1.e-10f ? sidePower / midPower : -1;
        }

    private:
        float follow = 0, attack = 0, relax = 0;
        float midPower = 0, sidePower = 0, addedPower = 0;
        float automatic = 1, matched = 1, targetAuto = 1, targetMatch = 1;
        int countdown = 0;
    };
}
