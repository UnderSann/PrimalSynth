#ifndef SYNTHENGINE_H
#define SYNTHENGINE_H

#include "RtAudio.h"
#include "Voice.h"
#include "Constants.h"
#include <vector>
#include <mutex>
#include <atomic>

class SynthEngine {
public:
    SynthEngine();
    ~SynthEngine();

    void start();
    void stop();

    void noteOn(double frequency);
    void noteOff(double frequency);
    void setWaveType(WaveType type);
    void setVolume(double volume);
    void setADSREnvelope(double attack, double decay, double sustain, double release);

    // Новые методы для пользовательских волн
    void setCustomWaveform(const QVector<float>& waveform);
    void setCustomWaveformForVoice(int voiceIndex, const QVector<float>& waveform);

    bool isRunning() const { return running; }

private:
    static int audioCallback(void *outputBuffer, void *inputBuffer,
                             unsigned int nBufferFrames, double streamTime,
                             RtAudioStreamStatus status, void *userData);

    Voice* findFreeVoice();
    Voice* findVoiceByFrequency(double frequency);
    void silenceAllVoices();

    RtAudio dac;
    std::vector<Voice> voices;
    std::mutex voiceMutex;
    WaveType currentWaveType;
    double masterVolume;
    std::atomic<bool> running{false};
    unsigned long nextNoteId;
};

#endif // SYNTHENGINE_H
