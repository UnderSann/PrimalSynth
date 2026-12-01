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
    , nextNoteId(1)
    , running(false)
    , pitchBend(0.0)
    , pitchBendRange(2.0) // 2 полутона по умолчанию
    , sustainPedalActive(false)
    , expression(1.0)

    //LFOO!!!!!!
    , lfoRate(Constants::DEFAULT_LFO_RATE)      // Инициализация LFO
    , lfoDepth(Constants::DEFAULT_LFO_DEPTH)    // Инициализация LFO
    {

    voices.resize(POLYPHONY_VOICES);

    for (Voice& voice : voices) {
        voice.setWaveType(currentWaveType);

        //LFO НОВОЕ
        voice.setModulation(lfoRate, lfoDepth);
    }

    qDebug() << "SynthEngine:" << voices.size() << "voices created";
}

SynthEngine::~SynthEngine() {
    stop();
}

//Новые LFO ПРиколы
void SynthEngine::setLFORate(double rate) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    lfoRate = clamp(rate, 0.001, Constants::MAX_LFO_RATE);

    for (Voice& voice : voices) {
        voice.setModulation(lfoRate, lfoDepth);
    }

    qDebug() << "LFO Rate set to:" << lfoRate << "Hz";
}

void SynthEngine::setLFODepth(double depth) {
    std::lock_guard<std::mutex> lock(voiceMutex);
    lfoDepth = clamp(depth, 0.0, Constants::MAX_LFO_DEPTH);

    for (Voice& voice : voices) {
        voice.setModulation(lfoRate, lfoDepth);
    }

    qDebug() << "LFO Depth set to:" << lfoDepth;
}


//Участок MIDI функций
void SynthEngine::handleMidiNoteOn(int note, int velocity) {
    int keyIndex = note - 21;

    if (keyIndex >= 0 && keyIndex < 88) {
        double frequency = tuningFrequency  * std::pow(2.0, (note - 69) / 12.0);
        double normalizedVelocity = velocity / 127.0;
        noteOn(keyIndex, frequency, normalizedVelocity);
        qDebug() << "MIDI Note On:" << note << "velocity:" << velocity << "-> keyIndex:" << keyIndex << "freq:" << frequency;
    }
}

void SynthEngine::handleMidiNoteOff(int note) {
    int keyIndex = note - 21;
    if (keyIndex >= 0 && keyIndex < 88) {
        noteOff(keyIndex);
        qDebug() << "MIDI Note Off:" << note << "-> keyIndex:" << keyIndex;
    }
}

void SynthEngine::handlePitchBend(double value) {
    // value от -8192 до +8192, нормализуем до -1.0 - +1.0

    double normalizedValue = clamp(value / 8192.0, -1.0, 1.0);

    if (pitchBend != normalizedValue) {
        pitchBend = normalizedValue;
        updatePitchBendForAllNotes();
        qDebug() << "Pitch bend:" << pitchBend;
    }
}
void SynthEngine::handleSustainPedal(bool pressed) {
    if (sustainPedalActive != pressed) {
        sustainPedalActive = pressed;

        if (!pressed) {
            // Отпускаем педаль - ВСЕ sustained ноты переводим в нормальный release
            std::lock_guard<std::mutex> lock(voiceMutex);
            for (int keyIndex : sustainedNotes) {
                Voice* voice = findVoiceByKeyIndex(keyIndex);
                if (voice && voice->isActive()) {
                    voice->noteOff();
                    qDebug() << "Sustained note forced to normal release:" << keyIndex;
                }
            }
            qDebug() << "Sustain pedal released";
        } else {
            qDebug() << "Sustain pedal pressed";
        }
    }
}


void SynthEngine::handleModulation(double value) {
    double normalizedValue = value / 127.0;
    double modRate = 5.0; // 5 Hz
    double modDepth = normalizedValue * 0.1; // до 10% глубины

    std::lock_guard<std::mutex> lock(voiceMutex);
    for (Voice& voice : voices) {
        if (voice.isActive()) {
            voice.setModulation(modRate, modDepth);
        }
    }

    qDebug() << "Modulation:" << normalizedValue;
}

void SynthEngine::handleExpression(double value) {
    expression = clamp(value / 127.0, 0.0, 1.0);
    // Применяем expression к громкости
    double effectiveVolume = masterVolume * expression;
    setVolume(effectiveVolume);
    qDebug() << "Expression:" << expression;
}

void SynthEngine::handleControlChange(int controller, int value) {
    switch (controller) {
    case 1:  // Modulation Wheel
        handleModulation(value);
        break;
    case 7:  // Channel Volume
        setVolume(value / 127.0);
        break;
    case 11: // Expression
        handleExpression(value);
        break;
    case 64: // Sustain Pedal
        handleSustainPedal(value >= 64);
        break;
    default:
        qDebug() << "Control Change - Controller:" << controller << "Value:" << value;
        break;
    }
}

void SynthEngine::updatePitchBendForAllNotes() {
    std::lock_guard<std::mutex> lock(voiceMutex);

    for (std::pair<const int, Voice*>&  pair  : activeNotes) {
        Voice* noteVoice = pair.second;
        if (noteVoice->isActive()) {
            double bendFactor = std::pow(2.0, (pitchBend * pitchBendRange) / 12.0);
            double bentFrequency = noteVoice->getBaseFrequency() * bendFactor;
            noteVoice->updateFrequency(bentFrequency);
        }
    }
}
//Далее Базовые функции класса
void SynthEngine::updateActiveNotesFrequencies(const std::function<double(int)>& frequencyProvider) {
    std::lock_guard<std::mutex> lock(voiceMutex);

    for (std::pair<const int, Voice*>&  pair  : activeNotes) {
        int keyIndex = pair.first;
        Voice* noteVoice = pair.second;
        double newFrequency = frequencyProvider(keyIndex);
        if (newFrequency > 0 && noteVoice->isActive()) {
            noteVoice->setFrequency(newFrequency);
            // Учитываем pitch bend при обновлении
            double bendFactor = std::pow(2.0, (pitchBend * pitchBendRange) / 12.0);
            double bentFrequency = newFrequency * bendFactor;
            noteVoice->updateFrequency(bentFrequency);
        }
    }
}

void SynthEngine::silenceAllVoices() {
    std::lock_guard<std::mutex> lock(voiceMutex);
    activeNotes.clear();
    sustainedNotes.clear();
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
    std::map<int, Voice*>::iterator it = activeNotes.find(keyIndex);
    if (it != activeNotes.end()) {
        return it->second;
    }
    return nullptr;
}

void SynthEngine::noteOn(int keyIndex, double frequency, double velocity) {
    std::lock_guard<std::mutex> lock(voiceMutex);

    Voice* existingVoice = findVoiceByKeyIndex(keyIndex);
    if (existingVoice) {
        existingVoice->noteOn(frequency, nextNoteId++, velocity);
        activeNotes[keyIndex] = existingVoice;
        return;
    }

    Voice* voice = findFreeVoice();
    if (voice) {
        // Освобождаем голос если он уже играет другую ноту
        for (std::map<int, Voice*>::iterator it = activeNotes.begin(); it != activeNotes.end(); ) {
            if (it->second == voice) {
                it = activeNotes.erase(it);
            } else {
                ++it;
            }
        }

        voice->noteOn(frequency, nextNoteId++, velocity);
        activeNotes[keyIndex] = voice;

        // Учитываем pitch bend для новой ноты
        if (pitchBend != 0.0) {
            double bendFactor = std::pow(2.0, (pitchBend * pitchBendRange) / 12.0);
            double bentFrequency = frequency * bendFactor;
            voice->updateFrequency(bentFrequency);
        }
    }
}

void SynthEngine::noteOff(int keyIndex) {
    std::lock_guard<std::mutex> lock(voiceMutex);

    Voice* voice = findVoiceByKeyIndex(keyIndex);
    if (!voice) return;

    if (sustainPedalActive) {
        // При нажатой педали - добавляем в sustained
        sustainedNotes.insert(keyIndex);

        // ВСЕГДА начинаем затухание, независимо от текущей фазы envelope
        voice->startSustainDecay();

        qDebug() << "Note sustained with decay - Key:" << keyIndex
                 << "Envelope state:" << voice->getEnvelopeState();
    } else {
        // Нормальное отключение
        voice->noteOff();
        activeNotes.erase(keyIndex);
        sustainedNotes.erase(keyIndex);
        qDebug() << "Note released normally:" << keyIndex;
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
    masterVolume = clamp(safeVolume, 0.0, Constants::MASTER_MAX_LEVEL);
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

    // Проверка наличия аудиоустройств
    if (dac.getDeviceCount() < 1) {
        throw std::runtime_error("No audio devices found");
    }

    silenceAllVoices();  // Гарантируем чистый старт

    // Настройка параметров аудиопотока
    RtAudio::StreamParameters parameters;
    parameters.deviceId = dac.getDefaultOutputDevice();  // Устройство по умолчанию
    parameters.nChannels = 1;                            // Моно звук
    parameters.firstChannel = 0;

    unsigned int bufferFrames = BUFFER_FRAMES;  // 256 сэмплов

    try {
        RtAudio::StreamOptions options;
        options.flags = RTAUDIO_SCHEDULE_REALTIME;  // Приоритет реального времени
        options.numberOfBuffers = 4;                // Буферизация для стабильности
        options.priority = 1;                       // Высокий приоритет

        // Открываем аудиопоток с callback функцией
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

    const double VOLUME_LIMIT=0.99;

    SynthEngine* engine = static_cast<SynthEngine*>(userData);
    double* buffer = static_cast<double*>(outputBuffer);

    if (status & RTAUDIO_INPUT_OVERFLOW) {
        return 1;
    }

    std::lock_guard<std::mutex> lock(engine->voiceMutex);

    // Очищаем буфер
    std::fill(buffer, buffer + nBufferFrames, 0.0);

    // Удаляем полностью затухшие ноты из sustainedNotes
    std::set<int>::iterator it = engine->sustainedNotes.begin();
    while (it != engine->sustainedNotes.end()) {
        int keyIndex = *it;
        Voice* voice = engine->findVoiceByKeyIndex(keyIndex);
        if (!voice || !voice->isActive()) {
            // Нота полностью затухла - удаляем из всех коллекций
            engine->activeNotes.erase(keyIndex);
            it = engine->sustainedNotes.erase(it);
        } else {
            ++it;
        }
    }

    bool anyActive = false;
    double peak = 0.0;

    // Миксинг
    for (Voice& voice : engine->voices) {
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

            // Мягкий клиппинг
            if (buffer[i] > VOLUME_LIMIT) {
                buffer[i] = VOLUME_LIMIT;
            }
            if (buffer[i] < -VOLUME_LIMIT) {
                buffer[i] = -VOLUME_LIMIT;
            }
        }
    }
    return 0;
}
