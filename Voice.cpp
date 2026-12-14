#include "Voice.h"
#include <cmath>

Voice::Voice()
    : frequency(0.0)
    , baseFrequency(0.0)
    , cachedFreqCompensation(1.0)
    , layerNormGain(1.0)
    , noteId(0)
    , wasActive(false)
    , velocity(1.0)
    , layerCount(1) {

    for (VoiceLayer& layer : layers) {
        layer.enabled = false;
        layer.freqMultiplier = 1.0;
        layer.freqOffsetHz = 0.0;
        layer.volume = 1.0;
        layer.envelope.setSampleRate(Constants::SAMPLE_RATE);
        layer.envelope.setParameters(
            Constants::DEFAULT_ATTACK_MS,
            Constants::DEFAULT_DECAY_MS,
            Constants::DEFAULT_SUSTAIN,
            Constants::DEFAULT_RELEASE_MS
            );
        layer.lfo.setParameters(0.0, 0.0);
    }

    layers[0].enabled = true;
    recalculateNormGain();
}

void Voice::recalculateNormGain() {
    double totalVol = 0.0;
    for (int i = 0; i < layerCount; ++i) {
        if (layers[i].enabled) {
            totalVol += layers[i].volume;
        }
    }
    layerNormGain = (totalVol > 1.0) ? (1.0 / totalVol) : 1.0;
}

void Voice::setLayerConfigs(const QVector<VoiceLayerConfig>& configs) {
    if (configs.isEmpty()) return;

    int newCount = std::clamp(static_cast<int>(configs.size()), 1, Constants::MAX_HARMONIC_VOICES);
    layerCount = newCount;

    for (int i = 0; i < newCount; ++i) {
        const VoiceLayerConfig& cfg = configs[i];
        VoiceLayer& layer = layers[i];

        layer.enabled = cfg.enabled;
        layer.freqMultiplier = std::max(0.05, cfg.computedFreqMultiplier());
        layer.freqOffsetHz = std::clamp(cfg.freqOffsetHz, -5000.0, 5000.0);
        layer.volume = std::clamp(cfg.volume, 0.0, 1.0);

        layer.oscillator.setWaveType(cfg.waveType);
        if (cfg.waveType == WaveType::Custom && !cfg.customWaveform.isEmpty()) {
            layer.oscillator.setCustomWaveform(cfg.customWaveform);
        } else {
            layer.oscillator.setCustomWaveform(QVector<float>());
        }

        layer.envelope.setSampleRate(Constants::SAMPLE_RATE);
        layer.envelope.setParameters(cfg.attackMs, cfg.decayMs, cfg.sustain, cfg.releaseMs);
        layer.lfo.setParameters(cfg.lfoRate, cfg.lfoDepth);
    }

    for (int i = newCount; i < Constants::MAX_HARMONIC_VOICES; ++i) {
        layers[i].enabled = false;
        layers[i].envelope.noteOff();
    }

    recalculateNormGain();
}

void Voice::noteOn(double freq, unsigned long id, double vel) {
    frequency = freq;
    baseFrequency = freq;
    cachedFreqCompensation = calculateFrequencyCompensation(baseFrequency);
    noteId = id;
    velocity = std::clamp(vel, 0.0, 1.0);
    wasActive = true;

    for (int i = 0; i < layerCount; ++i) {
        if (layers[i].enabled) {
            layers[i].envelope.noteOn();
        }
    }
}

void Voice::noteOff() {
    for (int i = 0; i < layerCount; ++i) {
        layers[i].envelope.noteOff();
    }
}

void Voice::startSustainDecay() {
    for (int i = 0; i < layerCount; ++i) {
        if (layers[i].enabled) {
            layers[i].envelope.startSustainDecay();
        }
    }
}

void Voice::updateFrequency(double newFreq) {
    if (isActive()) {
        frequency = newFreq;
    }
}

void Voice::setBaseFrequency(double freq) {
    baseFrequency = freq;
    cachedFreqCompensation = calculateFrequencyCompensation(baseFrequency);
}

bool Voice::isActive() const {
    for (int i = 0; i < layerCount; ++i) {
        if (layers[i].enabled && layers[i].envelope.isActive()) {
            return true;
        }
    }
    return false;
}

double Voice::getAmplitude() const {
    double maxAmp = 0.0;
    for (int i = 0; i < layerCount; ++i) {
        if (layers[i].enabled) {
            double amp = layers[i].envelope.getCurrentLevel();
            if (amp > maxAmp) maxAmp = amp;
        }
    }
    return maxAmp;
}

double Voice::process() {
    constexpr double NYQUIST_SAFE_LIMIT = 20000.0;

    double sum = 0.0;
    bool anyLayerActive = false;

    for (int i = 0; i < layerCount; ++i) {
        VoiceLayer& layer = layers[i];
        if (!layer.enabled || !layer.envelope.isActive()) {
            continue;
        }

        anyLayerActive = true;
        double amplitude = layer.envelope.process();

        double layerFreq = (frequency * layer.freqMultiplier) + layer.freqOffsetHz;

        if (layer.lfo.depth > 0.0) {
            double modulation = layer.lfo.process();
            layerFreq *= (1.0 + modulation);
        }

        if (layerFreq <= 0.0 || layerFreq >= NYQUIST_SAFE_LIMIT) {
            continue;
        }

        double sample = layer.oscillator.process(layerFreq);
        sum += sample * amplitude * layer.volume;
    }

    if (!anyLayerActive) {
        if (wasActive) {
            wasActive = false;
            frequency = 0.0;
            baseFrequency = 0.0;
            cachedFreqCompensation = 1.0;
        }
        return 0.0;
    }

    return sum * velocity * cachedFreqCompensation * layerNormGain;
}

double Voice::calculateFrequencyCompensation(double freq) {
    constexpr double REFERENCE_FREQ = 440.0;
    constexpr double COMPENSATION_FACTOR = 0.5;

    if (freq <= REFERENCE_FREQ) {
        return 1.0;
    }
    return 1.0 / std::pow(freq / REFERENCE_FREQ, COMPENSATION_FACTOR);
}

void Voice::setADSREnvelope(double attack, double decay, double sustain, double release) {
    layers[0].envelope.setParameters(attack, decay, sustain, release);
}

void Voice::setWaveType(WaveType type) {
    layers[0].oscillator.setWaveType(type);
}

void Voice::setCustomWaveform(const QVector<float>& waveform) {
    layers[0].oscillator.setCustomWaveform(waveform);
}

void Voice::setModulation(double rate, double depth) {
    layers[0].lfo.setParameters(rate, depth);
}
