#ifndef VOICE_H
#define VOICE_H

#include "Oscillator.h"
#include "ADSREnvelope.h"
#include "Constants.h"
#include <cmath>

class Voice {
public:
    Voice();

    void noteOn(double freq, unsigned long id);
    void noteOff();
    double process();

    bool isActive() const { return envelope.isActive() || lastOutput > 0.0001; }
    double getAmplitude() const { return envelope.getCurrentLevel(); }
    unsigned long getNoteId() const { return noteId; }
    double getFrequency() const { return frequency; }

    void setWaveType(WaveType type) { oscillator.setWaveType(type); }
    void setADSREnvelope(double attack, double decay, double sustain, double release);
    void setPhaseSmoothing(double smoothing) { oscillator.setPhaseSmoothing(smoothing); } // Новая функция!

private:
    Oscillator oscillator;
    ADSREnvelope envelope;
    double frequency;
    unsigned long noteId;
    double lastOutput;
    double smoothingFactor;
};

#endif // VOICE_H
