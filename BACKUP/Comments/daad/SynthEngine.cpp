#include "SynthEngine.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <cmath>

// Убедитесь, что clamp определен только один раз
template<typename T>
static T clamp(const T& value, const T& low, const T& high) {
    return (value < low) ? low : ((value > high) ? high : value);
}

using namespace Constants;

SynthEngine::SynthEngine()
    : currentWaveType(WaveType::Sine)
    , masterVolume(0.3)
    , nextNoteId(1) {

    voices.resize(POLYPHONY_VOICES);

    // Инициализируем все голоса
    for (auto& voice : voices) {
        voice.setWaveType(currentWaveType);
    }

    std::cout << "SynthEngine: " << voices.size() << " voices created" << std::endl;
}

SynthEngine::~SynthEngine() {
    stop();
}

void SynthEngine::silenceAllVoices() {
    std::lock_guard<std::mutex> lock(voiceMutex);
    for (auto& voice : voices) {
        voice.noteOff();
    }
}

Voice* SynthEngine::findFreeVoice() {
    // Сначала ищем полностью свободные голоса
    for (auto& voice : voices) {
        if (!voice.isActive()) {
            return &voice;
        }
    }

    // Если нет свободных, ищем голоса в релизе с низкой амплитудой
    Voice* bestCandidate = nullptr;
    double minAmplitude = 0.1; // Порог для "тихих" голосов

    for (auto& voice : voices) {
        double amp = voice.getAmplitude();
        if (amp < minAmplitude) {
            minAmplitude = amp;
            bestCandidate = &voice;
        }
    }

    // Если нашли тихий голос, используем его
    if (bestCandidate && minAmplitude < 0.05) {
        return bestCandidate;
    }

    // Если все голоса громкие, используем самый старый/тихий
    return &voices[0]; // Простая стратегия - всегда первый голос
}

// ДОБАВЬТЕ ЭТУ ФУНКЦИЮ - она отсутствовала!
Voice* SynthEngine::findVoiceByFrequency(double frequency) {
    const double TOLERANCE = 0.1;

    for (auto& voice : voices) {
        if (voice.isActive()) {
            double diff = std::abs(voice.getFrequency() - frequency);
            if (diff < TOLERANCE) {
                return &voice;
            }
        }
    }
    return nullptr;
}

void SynthEngine::noteOn(double frequency) {
    if (frequency < 20.0 || frequency > 10000.0) return;

    std::lock_guard<std::mutex> lock(voiceMutex);

    // Проверяем, не играет ли уже эта нота (retrigger prevention)
    Voice* existingVoice = findVoiceByFrequency(frequency);
    if (existingVoice && existingVoice->isActive()) {
        // Если нота уже играет, не перезапускаем, а просто обновляем ID
        // Это предотвращает щелчки при быстрых повторных нажатиях
        existingVoice->noteOn(frequency, nextNoteId++);
        return;
    }

    // Ищем свободный голос
    Voice* voice = findFreeVoice();
    if (voice) {
        voice->noteOn(frequency, nextNoteId++);
    }
}

void SynthEngine::noteOff(double frequency) {
    std::lock_guard<std::mutex> lock(voiceMutex);

    Voice* voice = findVoiceByFrequency(frequency);
    if (voice) {
        voice->noteOff();
    }
}

void SynthEngine::setWaveType(WaveType type) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    currentWaveType = type;

    for (auto& voice : voices) {
        voice.setWaveType(type);
    }
}

void SynthEngine::setVolume(double volume) {
    masterVolume = clamp(volume, 0.0, 1.0);
}

void SynthEngine::setADSREnvelope(double attack, double decay, double sustain, double release) {
    std::lock_guard<std::mutex> lock(voiceMutex);

    for (auto& voice : voices) {
        voice.setADSREnvelope(attack, decay, sustain, release);
    }
}

void SynthEngine::start() {
    if (running) return;

    if (dac.getDeviceCount() < 1) {
        throw std::runtime_error("No audio devices found");
    }

    // Сначала заглушаем все голоса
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

    // Немедленно выходим если статус ошибки
    if (status & RTAUDIO_INPUT_OVERFLOW) {
        return 1;
    }

    std::lock_guard<std::mutex> lock(engine->voiceMutex);

    // Очищаем буфер
    std::fill(buffer, buffer + nBufferFrames, 0.0);

    bool anyActive = false;

    // Обрабатываем все голоса и микшируем
    for (auto& voice : engine->voices) {
        if (voice.isActive()) {
            anyActive = true;
            for (unsigned int i = 0; i < nBufferFrames; i++) {
                double sample = voice.process();
                buffer[i] += sample;
            }
        }
    }

    // Применяем мастер громкость и защиту от клиппинга
    if (anyActive) {
        for (unsigned int i = 0; i < nBufferFrames; i++) {
            buffer[i] *= engine->masterVolume;

            // Мягкое ограничение
            if (buffer[i] > 0.9) buffer[i] = 0.9 + (buffer[i] - 0.9) * 0.1;
            if (buffer[i] < -0.9) buffer[i] = -0.9 + (buffer[i] + 0.9) * 0.1;
        }
    }

    return 0;
}
