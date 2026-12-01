#ifndef SYNTHENGINE_H
#define SYNTHENGINE_H

#include <vector>
#include <mutex>
#include <unordered_map>
#include "AudioLibs/rtaudio/RtAudio.h"
#include "Voice.h"
#include "Params/Constants.h"

class SynthEngine {
public:
    SynthEngine();
    ~SynthEngine();

    void noteOn(int keyIndex, double frequency);
    void noteOff(int keyIndex);
    void setWaveType(WaveType type);
    void setVolume(double volume);
    void setADSREnvelope(double attack, double decay, double sustain, double release);
    void setCustomWaveform(const QVector<float>& waveform);
    void setCustomWaveformForVoice(int voiceIndex, const QVector<float>& waveform);

    // ДОБАВЛЯЕМ метод для обновления частот активных нот
    void updateActiveNotesFrequencies(const std::function<double(int)>& frequencyProvider);

    void start();
    void stop();
    void silenceAllVoices();
public slots:
    void handleMidiNoteOn(int note, int velocity);
    void handleMidiNoteOff(int note);
private:
    struct NoteInfo {
        Voice* voice;
        double velocity;
        double expression;
        int channel;
        bool sostenuto;
    };

    std::map<int, NoteInfo> activeNotes; // keyIndex -> NoteInfo
    double globalExpression[16]; // per-channel expression
    std::vector<Voice> voices;
    std::unordered_map<int, Voice*> activeNotes; // keyIndex -> Voice*
    std::mutex voiceMutex;
    WaveType currentWaveType;
    double masterVolume;
    unsigned long nextNoteId;
    bool running = false;
    RtAudio dac;

    Voice* findFreeVoice();
    Voice* findVoiceByKeyIndex(int keyIndex);
    static int audioCallback(void *outputBuffer, void *inputBuffer,
                             unsigned int nBufferFrames, double streamTime,
                             RtAudioStreamStatus status, void *userData);
};

#endif // SYNTHENGINE_H
