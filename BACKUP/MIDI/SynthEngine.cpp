#include "SynthEngine.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include <QDebug>

template<typename T>
T clamp(const T& value, const T& low, const T& high) {
    return (value < low) ? low : ((value > high) ? high : value);
}

using namespace Constants;

SynthEngine::SynthEngine()
    : currentWaveType(WaveType::Sine)
    , masterVolume(0.3)
    , nextNoteId(1) {

    voices.resize(POLYPHONY_VOICES);

    for (auto& voice : voices) {
        voice.setWaveType(currentWaveType);
    }

    std::cout << "SynthEngine: " << voices.size() << " voices created" << std::endl;
}

SynthEngine::~SynthEngine() {
    stop();
}
void SynthEngine::handleMidiNoteOn(int note, int velocity)
{
    // Конвертируем MIDI note (0-127) в наш keyIndex (0-87)
    // MIDI note 21 = A0 (наш индекс 0), MIDI note 108 = C8 (наш индекс 87)
    int keyIndex = note - 21;

    if (keyIndex >= 0 && keyIndex < 88) {
        double frequency = 440.0 * std::pow(2.0, (note - 69) / 12.0);
        noteOn(keyIndex, frequency);
        qDebug() << "MIDI Note On:" << note << "velocity:" << velocity << "-> keyIndex:" << keyIndex << "freq:" << frequency;
    }
}

void SynthEngine::handleMidiNoteOff(int note)
{
    int keyIndex = note - 21;
    if (keyIndex >= 0 && keyIndex < 88) {
        noteOff(keyIndex);
        qDebug() << "MIDI Note Off:" << note << "-> keyIndex:" << keyIndex;
    }
}
void SynthEngine::updateActiveNotesFrequencies(const std::function<double(int)>& frequencyProvider) {
    std::lock_guard<std::mutex> lock(voiceMutex);

    for (auto& [keyIndex, voice] : activeNotes) {
        double newFrequency = frequencyProvider(keyIndex);
        if (newFrequency > 0 && voice->isActive()) {
            voice->updateFrequency(newFrequency);
            //qDebug() << "Updated frequency for key" << keyIndex << "to" << newFrequency << "Hz";
        }
    }
}
void SynthEngine::silenceAllVoices() {
    std::lock_guard<std::mutex> lock(voiceMutex);
    activeNotes.clear();
    for (auto& voice : voices) {
        voice.noteOff();
    }
}

Voice* SynthEngine::findFreeVoice() {
    for (auto& voice : voices) {
        if (!voice.isActive()) {
            return &voice;
        }
    }

    Voice* bestCandidate = nullptr;
    double minAmplitude = 1.0;

    for (auto& voice : voices) {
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
    auto it = activeNotes.find(keyIndex);
    if (it != activeNotes.end()) {
        return it->second;
    }
    return nullptr;
}

void SynthEngine::noteOn(int keyIndex, double frequency) {
    if (frequency < 20.0 || frequency > 10000.0) return;

    std::lock_guard<std::mutex> lock(voiceMutex);

    Voice* existingVoice = findVoiceByKeyIndex(keyIndex);
    if (existingVoice) {
        existingVoice->retrigger(frequency, nextNoteId++);
        return;
    }

    Voice* voice = findFreeVoice();
    if (voice) {
        // Освобождаем голос если он уже играет другую ноту
        for (auto it = activeNotes.begin(); it != activeNotes.end(); ) {
            if (it->second == voice) {
                it = activeNotes.erase(it);
            } else {
                ++it;
            }
        }

        voice->noteOn(frequency, nextNoteId++);
        activeNotes[keyIndex] = voice;
    }
}

void SynthEngine::noteOff(int keyIndex) {
    std::lock_guard<std::mutex> lock(voiceMutex);

    Voice* voice = findVoiceByKeyIndex(keyIndex);
    if (voice) {
        voice->noteOff();
        activeNotes.erase(keyIndex);
    }
}

// Остальные методы без изменений...
void SynthEngine::setWaveType(WaveType type) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    currentWaveType = type;
    for (auto& voice : voices) {
        voice.setWaveType(type);
    }
}

void SynthEngine::setVolume(double volume) {
    double safeVolume = std::pow(volume, 1.5);
    masterVolume = clamp(safeVolume, 0.0, Constants::MASTER_MAX_LEVEL);
}

void SynthEngine::setADSREnvelope(double attack, double decay, double sustain, double release) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    for (auto& voice : voices) {
        voice.setADSREnvelope(attack, decay, sustain, release);
    }
}

void SynthEngine::setCustomWaveform(const QVector<float>& waveform) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    for (auto& voice : voices) {
        voice.setCustomWaveform(waveform);
    }
}

void SynthEngine::setCustomWaveformForVoice(int voiceIndex, const QVector<float>& waveform) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    if (voiceIndex >= 0 && static_cast<size_t>(voiceIndex) < voices.size()) {
        voices[voiceIndex].setCustomWaveform(waveform);
    }
}

// Audio callback и start/stop без изменений...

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

    std::lock_guard<std::mutex> lock(engine->voiceMutex);

    // Очищаем буфер
    std::fill(buffer, buffer + nBufferFrames, 0.0);

    bool anyActive = false;
    double peak = 0.0;

    // Простой и чистый миксинг без нормализации
    for (auto& voice : engine->voices) {
        if (voice.isActive()) {
            anyActive = true;
            for (unsigned int i = 0; i < nBufferFrames; i++) {
                double sample = voice.process();
                buffer[i] += sample;

                // Отслеживаем пик для защиты
                double absSample = std::abs(buffer[i]);
                if (absSample > peak) {
                    peak = absSample;
                }
            }
        }
    }

    // Применяем громкость и защиту от клиппинга
    if (anyActive) {
        for (unsigned int i = 0; i < nBufferFrames; i++) {
            // Применяем мастер-громкость
            buffer[i] *= engine->masterVolume;

            // Мягкий клиппинг только если действительно необходимо
            if (buffer[i] > 0.99) {
                buffer[i] = 0.99;
            }
            if (buffer[i] < -0.99) {
                buffer[i] = -0.99;
            }
        }
    }

    return 0;
}
