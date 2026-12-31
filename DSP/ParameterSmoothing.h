#pragma once

#include "Source/Parameters.h"
#include "Controls.h"
#include <cmath>

namespace parallax
{
    class ParameterSmoothing
    {
    public:
        explicit ParameterSmoothing(State& state)
        {
            for (size_t i = 0; i < raw.size(); ++i)
                raw[i] = state.getRawParameterValue(definitions[i].id);
        }

        void prepare(double sampleRate, const std::array<float, count>* patch = nullptr)
        {
            initial = patch;
            updateTargets(0.0);
            for (auto& ramp : ramps)
                ramp.reset(sampleRate, 0.020);
        }

        void setInitialPatch(const std::array<float, count>* patch) noexcept { initial = patch; }
        bool needsTempo() const noexcept { return read(rateSync) != 0; }
        bool isMoving() const noexcept
        {
            for (const auto& ramp : ramps)
                if (ramp.isSmoothing()) return true;
            return false;
        }

        void updateTargets(double bpm) noexcept
        {
            const auto division = static_cast<size_t>(read(rateSync));
            constexpr std::array<double, 6> beats { 0, 4, 2, 1, 0.5, 0.25 };
            const auto synced = division > 0 && division < beats.size() && std::isfinite(bpm) && bpm > 0;
            ramps[width].setTargetValue(read(width) * 0.01f);
            ramps[motion].setTargetValue(read(motion) * 0.01f);
            ramps[rate].setTargetValue(synced ? float(std::min(40.0, bpm / (60.0 * beats[division]))) : read(rate));
            ramps[depth].setTargetValue(read(depth) * 0.01f);
            ramps[bassMono].setTargetValue(read(bassMono));
            ramps[transientPreserve].setTargetValue(read(transientPreserve) * 0.01f);
            ramps[monoSafe].setTargetValue(read(monoSafe));
            ramps[mix].setTargetValue(read(mix) * 0.01f);
            const auto db = read(outputGain);
            if (db != lastGainDb)
            {
                lastGainDb = db;
                ramps[outputGain].setTargetValue(juce::Decibels::decibelsToGain(db));
            }
            ramps[phaseOffset].setTargetValue(read(phaseOffset) / 360.0f);
            ramps[monoCheck].setTargetValue(read(monoCheck));
            ramps[autoMode].setTargetValue(read(autoMode));
            ramps[referenceMatch].setTargetValue(read(referenceMatch));
            ramps[fullAutoPan].setTargetValue(read(fullAutoPan));
            ramps[panDepth].setTargetValue(read(panDepth) * 0.01f);
            ramps[panReverse].setTargetValue(read(panReverse));
            ramps[fixedPan].setTargetValue(read(fixedPan));
            ramps[voicePan].setTargetValue(read(voicePan) * 0.01f);
            for (int i = sceneOn; i < rotationMode; ++i)
                if (i != scenePath) ramps[i].setTargetValue(read(Key(i)));
            ramps[rotationAccel].setTargetValue(read(rotationAccel));
            rotation = Rotation(int(read(rotationMode)));
            clockwise = read(rotationDirection) != 0;
            turns = int(read(rotationTurns));
            restartRotation = read(rotationRestart) != 0;
            const auto group = Ensemble(int(read(multiMode)));
            if (group != Ensemble::off) multi = group;
            ramps[multiMode].setTargetValue(group == Ensemble::off ? 0.0f : 1.0f);
            voices = int(read(multiCount));
            sharedSpeed = read(multiSync) != 0;
            distribute = read(multiAuto) != 0;
            for (int i = objDAz; i < count; ++i)
                if (! isCopyPath(i)) ramps[i].setTargetValue(read(Key(i)));
            for (int i = 0; i < maxCopies; ++i)
                paths[size_t(i)] = CopyPath(int(read(Key(copyTilt(i) + 1))));
            path = int(read(scenePath));
            const auto mode = int(read(spatialMode));
            ramps[spatialMode].setTargetValue(mode != 0 ? 1.0f : 0.0f);
            ramps[orbit].setTargetValue(mode == 2 || mode == 3 ? 1.0f : 0.0f);
            ramps[vertical].setTargetValue(mode == 3 ? 1.0f : 0.0f);
            ramps[ambisonic].setTargetValue(mode == 4 ? 1.0f : 0.0f);
            ramps[azimuth].setTargetValue(read(azimuth));
            ramps[elevation].setTargetValue(read(elevation));
            ramps[neuralStereo].setTargetValue(read(neuralStereo));
            ramps[artifactGuard].setTargetValue(read(artifactGuard));
            ramps[liveMode].setTargetValue(read(liveMode));
            ramps[lfeSend].setTargetValue(read(lfeSend) * 0.01f);
            const float tilt = read(referenceTilt);
            if (tilt != lastTilt)
            {
                lastTilt = tilt;
                ramps[referenceTilt].setTargetValue(std::pow(10.0f, tilt / 40.0f));
            }
            const auto reference = read(referenceDb);
            if (reference != lastReferenceDb)
            {
                lastReferenceDb = reference;
                ramps[referenceDb].setTargetValue(std::pow(10.0f, reference * 0.1f));
            }
            for (auto k : { humanize, lowMotion, highMotion })
                ramps[k].setTargetValue(read(k) * 0.01f);
            for (int i = curve0; i <= curve7; ++i)
                ramps[i].setTargetValue(read(Key(i)) * 0.01f);
            selectedWave = Wave(int(read(shape)));
            shot = read(oneShot) > 0;
            restart = read(trigger) > 0;

            // Una rampa per profilo evita di passare dal profilo intermedio
            // durante una transizione diretta Natural -> Diffuse.
            const auto selected = int(read(character));
            for (int i = 0; i < 3; ++i)
                ramps[count + i].setTargetValue(selected == i ? 1.0f : 0.0f);
        }

        Controls next() noexcept
        {
            Controls c { step(width), step(motion), step(rate), step(depth),
                         { step(count), step(count + 1), step(count + 2) },
                         step(bassMono), step(transientPreserve), step(monoSafe), step(mix), step(outputGain) };
            c.shape = selectedWave;
            c.phaseOffset = step(phaseOffset);
            c.humanize = step(humanize);
            c.lowMotion = step(lowMotion);
            c.highMotion = step(highMotion);
            c.monoCheck = step(monoCheck);
            c.autoMode = step(autoMode);
            c.referenceMatch = step(referenceMatch);
            c.referencePower = step(referenceDb);
            c.fullAutoPan = step(fullAutoPan);
            c.panDepth = step(panDepth);
            c.panReverse = step(panReverse);
            c.fixedPan = step(fixedPan);
            c.voicePan = step(voicePan);
            auto& s = c.scene;
            s.enabled = step(sceneOn);
            s.objects = step(objectEngine);
            s.reactive = step(voiceMotion);
            s.guard = step(smartGuard);
            s.path = path;
            s.speed = step(sceneRate);
            s.size = step(sceneSize) * 0.01f;
            s.focus = step(sceneFocus) * 0.01f;
            s.doppler = step(doppler) * 0.01f;
            s.levelDrive = step(levelDrive) * 0.01f;
            s.pitchDrive = step(pitchDrive) * 0.01f;
            s.toneDrive = step(toneDrive) * 0.01f;
            s.pulseDrive = step(pulseDrive) * 0.01f;
            s.main = { step(mainAz), step(mainEl), step(mainDist) };
            s.rotation = rotation;
            s.acceleration = step(rotationAccel);
            s.clockwise = clockwise;
            s.turns = turns;
            s.restart = restartRotation;
            s.multiMix = step(multiMode);
            s.multi = s.multiMix > 0 ? multi : Ensemble::off;
            s.voices = voices;
            s.sync = sharedSpeed;
            s.distribute = distribute;
            // Il motore angolare interpola la destinazione sul cerchio.
            // La rampa lineare resta attiva per il ritorno al comportamento originale.
            if (rotation != Rotation::original) s.main.az = ramps[mainAz].getTargetValue();
            for (int i = 0; i < maxCopies; ++i)
            {
                const int k = copyBase(i);
                s.copies[size_t(i)] = { step(k), step(k+1), step(k+2), step(k+3) * 0.01f,
                                        step(k+4), step(k+5), step(k+6), step(copyTilt(i)), paths[size_t(i)] };
            }
            c.spatial = step(spatialMode);
            c.orbit = step(orbit);
            c.vertical = step(vertical);
            c.ambisonic = step(ambisonic);
            c.azimuthDeg = step(azimuth);
            c.elevationDeg = step(elevation);
            c.neuralStereo = step(neuralStereo);
            c.artifactGuard = step(artifactGuard);
            c.liveMode = step(liveMode);
            c.tiltGain = step(referenceTilt);
            c.lfeSend = step(lfeSend);
            c.oneShot = shot;
            c.trigger = restart;
            for (size_t i = 0; i < c.curve.size(); ++i)
                c.curve[i] = step(curve0 + int(i));
            return c;
        }

    private:
        float read(Key key) const noexcept
        {
            return initial != nullptr ? (*initial)[key] : raw[key]->load(std::memory_order_relaxed);
        }
        const std::array<float, count>* initial = nullptr;
        float step(int index) noexcept { return ramps[static_cast<size_t>(index)].getNextValue(); }
        std::array<std::atomic<float>*, count> raw {};
        enum { orbit = count + 3, vertical, ambisonic, numRamps };
        std::array<juce::SmoothedValue<float>, numRamps> ramps;
        Wave selectedWave = Wave::sine;
        int path = 0;
        Rotation rotation = Rotation::original;
        Ensemble multi = Ensemble::off;
        int voices = 6;
        bool sharedSpeed = true, distribute = true;
        std::array<CopyPath, maxCopies> paths {};
        int turns = 3;
        bool clockwise = false, restartRotation = false;
        float lastGainDb = -1000, lastReferenceDb = -1000, lastTilt = -1000;
        bool shot = false, restart = false;
    };
}
