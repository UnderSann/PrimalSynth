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
    double process();
    bool isActive() const { return envelope.isActive() || wasActive; }
    double getFrequency() const { return frequency; }
    double getAmplitude() const { return envelope.getCurrentLevel(); }

    void setWaveType(WaveType type) { oscillator.setWaveType(type); }
    void setADSREnvelope(double attack, double decay, double sustain, double release);
    void setCustomWaveform(const QVector<float>& waveform) { oscillator.setCustomWaveform(waveform); } // Р”РћР‘РђР’Р›РЇР•Рњ Р­РўРћРў РњР•РўРћР”

private:
    double calculateFrequencyCompensation(double freq);

    Oscillator oscillator;
    ADSREnvelope envelope;
    double frequency;
    unsigned long noteId;
    bool wasActive;
};

#endif // VOICE_H
