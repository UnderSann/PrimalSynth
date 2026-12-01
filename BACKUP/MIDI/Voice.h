#ifndef VOICE_H
#define VOICE_H

#include "Oscillator.h"
#include "ADSREnvelope.h"
#include "Params/Constants.h"
#include <QVector>

class Voice {
public:
    Voice();

    void noteOn(double freq, unsigned long id);
    void noteOff();
    void retrigger(double freq, unsigned long id);
    void updateFrequency(double newFreq);

    double process();
    bool isActive() const { return envelope.isActive(); }
    double getAmplitude() const { return envelope.getCurrentLevel(); } // Используем существующий метод!
    double getFrequency() const { return frequency; }

    void setWaveType(WaveType type) { oscillator.setWaveType(type); }
    void setCustomWaveform(const QVector<float>& waveform) { oscillator.setCustomWaveform(waveform); }
    void setADSREnvelope(double attack, double decay, double sustain, double release);

private:
    double calculateFrequencyCompensation(double freq);

    Oscillator oscillator;
    ADSREnvelope envelope;
    double frequency;
    unsigned long noteId;
    bool wasActive;
};
#endif // VOICE_H
