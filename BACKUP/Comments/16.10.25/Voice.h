#ifndef VOICE_H
#define VOICE_H

#include "Oscillator.h"
#include "ADSREnvelope.h"
#include "Constants.h"
#include <cmath>

class Voice {
public:
    Voice();
    void retrigger(double freq, unsigned long id) {
        frequency = freq;
        noteId = id;
        // Не сбрасываем осциллятор, только огибающую
        envelope.noteOn();
        wasActive = true;
    }
    void noteOn(double freq, unsigned long id);
    void noteOff();
    double process();

    bool isActive() const { return envelope.isActive(); }
    double getAmplitude() const { return envelope.getCurrentLevel(); }
    unsigned long getNoteId() const { return noteId; }
    double getFrequency() const { return frequency; }

    void setWaveType(WaveType type) { oscillator.setWaveType(type); }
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
