#include "SynthEngine.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include <QDebug>

using namespace Constants;

SynthEngine::SynthEngine()
    : currentWaveType(WaveType::Sine)
    , masterVolume(0.3)
    , nextNoteId(1)
    , running(false)
    , pitchBend(0.0)
    , pitchBendRange(2.0)
    , sustainPedalActive(false)
    , expression(1.0)
    , lfoRate(Constants::DEFAULT_LFO_RATE)
    , lfoDepth(Constants::DEFAULT_LFO_DEPTH)
{
    activeNotes.fill(nullptr);
    sustainedNotes.fill(false);

    voices.resize(POLYPHONY_VOICES);
    for (Voice& voice : voices) {
        voice.setWaveType(currentWaveType);
        voice.setModulation(lfoRate, lfoDepth);
    }

    qDebug() << "SynthEngine:" << voices.size() << "voices created";
}

SynthEngine::~SynthEngine() {
    stop();
}

void SynthEngine::setLFORate(double rate) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    lfoRate = std::clamp(rate, 0.001, Constants::MAX_LFO_RATE);

    for (Voice& voice : voices) {
        voice.setModulation(lfoRate, lfoDepth);
    }
}

void SynthEngine::setLFODepth(double depth) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    lfoDepth = std::clamp(depth, 0.0, Constants::MAX_LFO_DEPTH);

    for (Voice& voice : voices) {
        voice.setModulation(lfoRate, lfoDepth);
    }
}

void SynthEngine::handleMidiNoteOn(int note, int velocity) {
    int keyIndex = note - INDEX_A0;

    if (keyIndex >= 0 && keyIndex < TOTAL_NOTES) {
        double frequency = tuningFrequency * std::pow(2.0, (note - 69) / 12.0);
        double normalizedVelocity = velocity / 127.0;
        noteOn(keyIndex, frequency, normalizedVelocity);
    }
}

void SynthEngine::handleMidiNoteOff(int note) {
    int keyIndex = note - INDEX_A0;
    if (keyIndex >= 0 && keyIndex < TOTAL_NOTES) {
        noteOff(keyIndex);
    }
}

void SynthEngine::handlePitchBend(double value) {
    double normalizedValue = std::clamp(value / 8192.0, -1.0, 1.0);

    if (pitchBend != normalizedValue) {
        pitchBend = normalizedValue;
        updatePitchBendForAllNotes();
    }
}

void SynthEngine::handleSustainPedal(bool pressed) {
    if (sustainPedalActive != pressed) {
        sustainPedalActive = pressed;

        if (!pressed) {
            std::lock_guard<std::mutex> lock(voiceMutex);
            for (int i = 0; i < TOTAL_NOTES; ++i) {
                if (sustainedNotes[i]) {
                    Voice* voice = activeNotes[i];
                    if (voice && voice->isActive()) {
                        voice->noteOff();
                    }
                    activeNotes[i] = nullptr;
                    sustainedNotes[i] = false;
                }
            }
        }
    }
}

void SynthEngine::handleModulation(double value) {
    double normalizedValue = value / 127.0;
    double modRate = 5.0;
    double modDepth = normalizedValue * 0.1;

    std::lock_guard<std::mutex> lock(voiceMutex);
    for (Voice& voice : voices) {
        if (voice.isActive()) {
            voice.setModulation(modRate, modDepth);
        }
    }
}

void SynthEngine::handleExpression(double value) {
    expression = std::clamp(value / 127.0, 0.0, 1.0);
    double effectiveVolume = masterVolume.load(std::memory_order_relaxed) * expression;
    setVolume(effectiveVolume);
}

void SynthEngine::handleControlChange(int controller, int value) {
    switch (controller) {
    case 1:
        handleModulation(value);
        break;
    case 7:
        setVolume(value / 127.0);
        break;
    case 11:
        handleExpression(value);
        break;
    case 64:
        handleSustainPedal(value >= 64);
        break;
    default:
        break;
    }
}

void SynthEngine::updatePitchBendForAllNotes() {
    std::lock_guard<std::mutex> lock(voiceMutex);
    double bendFactor = std::pow(2.0, (pitchBend * pitchBendRange) / 12.0);

    for (Voice* noteVoice : activeNotes) {
        if (noteVoice && noteVoice->isActive()) {
            noteVoice->updateFrequency(noteVoice->getBaseFrequency() * bendFactor);
        }
    }
}

void SynthEngine::updateActiveNotesFrequencies(const std::function<double(int)>& frequencyProvider) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    double bendFactor = std::pow(2.0, (pitchBend * pitchBendRange) / 12.0);

    for (int i = 0; i < TOTAL_NOTES; ++i) {
        Voice* noteVoice = activeNotes[i];
        if (noteVoice && noteVoice->isActive()) {
            double newFrequency = frequencyProvider(i);
            if (newFrequency > 0.0) {
                noteVoice->setBaseFrequency(newFrequency);
                noteVoice->updateFrequency(newFrequency * bendFactor);
            }
        }
    }
}

void SynthEngine::silenceAllVoices() {
    std::lock_guard<std::mutex> lock(voiceMutex);
    activeNotes.fill(nullptr);
    sustainedNotes.fill(false);
    for (Voice& voice : voices) {
        voice.noteOff();
    }
}

Voice* SynthEngine::findFreeVoice() {
    for (Voice& voice : voices) {
        if (!voice.isActive()) {
            return &voice;
        }
    }

    Voice* bestCandidate = nullptr;
    double minAmplitude = 1.0;

    for (Voice& voice : voices) {
        if (voice.getAmplitude() < Constants::VOICE_STEAL_THRESHOLD) {
            return &voice;
        }
        if (voice.getAmplitude() < minAmplitude) {
            minAmplitude = voice.getAmplitude();
            bestCandidate = &voice;
        }
    }

    return bestCandidate;
}

Voice* SynthEngine::findVoiceByKeyIndex(int keyIndex) {
    if (keyIndex >= 0 && keyIndex < TOTAL_NOTES) {
        return activeNotes[keyIndex];
    }
    return nullptr;
}

void SynthEngine::noteOn(int keyIndex, double frequency, double velocity) {
    if (keyIndex < 0 || keyIndex >= TOTAL_NOTES) return;

    std::lock_guard<std::mutex> lock(voiceMutex);

    Voice* existingVoice = activeNotes[keyIndex];
    if (existingVoice) {
        existingVoice->noteOn(frequency, nextNoteId++, velocity);
        sustainedNotes[keyIndex] = false;
        return;
    }

    Voice* voice = findFreeVoice();
    if (voice) {
        // Отвязываем голос, если он ранее был привязан к другой клавише
        for (int i = 0; i < TOTAL_NOTES; ++i) {
            if (activeNotes[i] == voice) {
                activeNotes[i] = nullptr;
                sustainedNotes[i] = false;
            }
        }

        voice->noteOn(frequency, nextNoteId++, velocity);
        activeNotes[keyIndex] = voice;
        sustainedNotes[keyIndex] = false;

        if (pitchBend != 0.0) {
            double bendFactor = std::pow(2.0, (pitchBend * pitchBendRange) / 12.0);
            voice->updateFrequency(frequency * bendFactor);
        }
    }
}

void SynthEngine::noteOff(int keyIndex) {
    if (keyIndex < 0 || keyIndex >= TOTAL_NOTES) return;

    std::lock_guard<std::mutex> lock(voiceMutex);

    Voice* voice = activeNotes[keyIndex];
    if (!voice) return;

    if (sustainPedalActive) {
        sustainedNotes[keyIndex] = true;
        voice->startSustainDecay();
    } else {
        voice->noteOff();
        activeNotes[keyIndex] = nullptr;
        sustainedNotes[keyIndex] = false;
    }
}

void SynthEngine::setWaveType(WaveType type) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    currentWaveType = type;
    for (Voice& voice : voices) {
        voice.setWaveType(type);
    }
}

void SynthEngine::setVolume(double volume) {
    double safeVolume = std::pow(volume, 1.5);
    masterVolume.store(std::clamp(safeVolume, 0.0, Constants::MASTER_MAX_LEVEL),
                       std::memory_order_relaxed);
}

void SynthEngine::setADSREnvelope(double attack, double decay, double sustain, double release) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    for (Voice& voice : voices) {
        voice.setADSREnvelope(attack, decay, sustain, release);
    }
}

void SynthEngine::setCustomWaveform(const QVector<float>& waveform) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    for (Voice& voice : voices) {
        voice.setCustomWaveform(waveform);
    }
}

void SynthEngine::start() {
    if (running) return;

    if (dac.getDeviceCount() < 1) {
        throw std::runtime_error("No audio devices found");
    }

    silenceAllVoices();

    RtAudio::StreamParameters parameters;
    parameters.deviceId = dac.getDefaultOutputDevice();
    parameters.nChannels = 1;
    parameters.firstChannel = 0;

    unsigned int bufferFrames = BUFFER_FRAMES;

    try {
        RtAudio::StreamOptions options;
        options.flags = RTAUDIO_SCHEDULE_REALTIME;
        options.numberOfBuffers = 4;
        options.priority = 1;

        dac.openStream(&parameters, nullptr, RTAUDIO_FLOAT64,
                       SAMPLE_RATE, &bufferFrames,
                       &SynthEngine::audioCallback, this, &options);
        dac.startStream();
        running = true;
        std::cout << "Audio stream started successfully" << std::endl;
    } catch (...) {
        throw std::runtime_error("Failed to start audio stream");
    }
}

void SynthEngine::stop() {
    if (!running) return;

    try {
        silenceAllVoices();

        if (dac.isStreamRunning()) {
            dac.stopStream();
        }
        if (dac.isStreamOpen()) {
            dac.closeStream();
        }
        running = false;
        std::cout << "Audio stream stopped" << std::endl;
    } catch (...) {
        std::cerr << "Error stopping stream" << std::endl;
        running = false;
    }
}

int SynthEngine::audioCallback(void *outputBuffer, void *inputBuffer,
                               unsigned int nBufferFrames, double streamTime,
                               RtAudioStreamStatus status, void *userData) {
    (void)inputBuffer;
    (void)streamTime;

    SynthEngine* engine = static_cast<SynthEngine*>(userData);
    double* buffer = static_cast<double*>(outputBuffer);

    if (status & RTAUDIO_INPUT_OVERFLOW) {
        return 1;
    }

    std::fill(buffer, buffer + nBufferFrames, 0.0);

    // Не блокируем аудио-поток, если UI-поток в эту микросекунду держит мьютекс
    std::unique_lock<std::mutex> lock(engine->voiceMutex, std::try_to_lock);
    if (!lock.owns_lock()) {
        return 0;
    }

    bool anyActive = false;

    for (Voice& voice : engine->voices) {
        if (voice.isActive()) {
            anyActive = true;
            for (unsigned int i = 0; i < nBufferFrames; ++i) {
                buffer[i] += voice.process();
            }
        }
    }

    if (anyActive) {
        const double vol = engine->masterVolume.load(std::memory_order_relaxed);
        for (unsigned int i = 0; i < nBufferFrames; ++i) {
            buffer[i] = std::tanh(buffer[i] * vol);
        }
    }

    return 0;
}
