#ifndef SYNTHENGINE_H
#define SYNTHENGINE_H

#include "Voice.h"
#include "Params/Constants.h"
#include <RtAudio.h>
#include <QVector>
#include <QPointF>
#include <mutex>
#include <atomic>
#include <array>
#include <vector>
#include <functional>

class SynthEngine {
private:
    std::vector<Voice> voices;
    std::array<Voice*, Constants::TOTAL_NOTES> activeNotes;
    std::array<bool, Constants::TOTAL_NOTES> sustainedNotes;
    std::mutex voiceMutex;

    QVector<VoiceLayerConfig> layerConfigs;
    bool syncAllWavesWithMain = false;

    WaveType currentWaveType;
    std::atomic<double> masterVolume;
    unsigned long nextNoteId;

    bool running;
    RtAudio dac;

    // MIDI параметры
    double pitchBend;          // -1.0 до +1.0
    double pitchBendRange;     // в полутонах (обычно 2)
    bool sustainPedalActive;
    double expression;         // 0.0 - 1.0

    // LFO параметры (базовый слой)
    double lfoRate;
    double lfoDepth;

    double tuningFrequency = 440.0;
    double limiterGain = 1.0;

public:
    SynthEngine();
    ~SynthEngine();

    static constexpr int INDEX_A0 = 21;

    void setTuningFrequency(double freq) { tuningFrequency = freq; }
    double getTuningFrequency() const { return tuningFrequency; }

    void start();
    void stop();

    void noteOn(int keyIndex, double frequency, double velocity = 1.0);
    void noteOff(int keyIndex);
    void silenceAllVoices();

    // Многоголосая конфигурация
    void setVoiceLayers(const QVector<VoiceLayerConfig>& configs);
    QVector<VoiceLayerConfig> getVoiceLayers() const;
    void setSyncAllWavesWithMain(bool enabled);
    bool isSyncAllWavesWithMain() const { return syncAllWavesWithMain; }

    void setWaveType(WaveType type);
    void setVolume(double volume);
    void setADSREnvelope(double attack, double decay, double sustain, double release);
    void setCustomWaveform(const QVector<float>& waveform,
                           const QVector<QPointF>& points = QVector<QPointF>());

    void updateActiveNotesFrequencies(const std::function<double(int)>& frequencyProvider);

    // MIDI обработка
    void handleMidiNoteOn(int note, int velocity);
    void handleMidiNoteOff(int note);
    void handlePitchBend(double value);
    void handleSustainPedal(bool pressed);
    void handleModulation(double value);
    void handleExpression(double value);
    void handleControlChange(int controller, int value);

    void setPitchBendRange(double semitones) { pitchBendRange = semitones; }

    // LFO управление
    void setLFORate(double rate);
    void setLFODepth(double depth);
    double getLFORate() const { return lfoRate; }
    double getLFODepth() const { return lfoDepth; }

private:
    Voice* findFreeVoice();
    Voice* findVoiceByKeyIndex(int keyIndex);
    void updatePitchBendForAllNotes();

    static int audioCallback(void *outputBuffer, void *inputBuffer,
                             unsigned int nBufferFrames, double streamTime,
                             RtAudioStreamStatus status, void *userData);
};

#endif // SYNTHENGINE_H
