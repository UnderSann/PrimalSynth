#ifndef ADSRENVELOPE_H
#define ADSRENVELOPE_H

class ADSREnvelope {
public:
    enum State {
        IDLE = 0,
        ATTACK,
        DECAY,
        SUSTAIN,
        SUSTAIN_DECAY,
        RELEASE
    };

    ADSREnvelope();

    bool isInReleasePhase() const {
        return state == RELEASE;
    }

    bool isInSustainDecayPhase() const {
        return state == SUSTAIN_DECAY;
    }

    State getState() const {
        return state;
    }

    void noteOn();
    void noteOff();
    void startSustainDecay();

    void setSampleRate(double sampleRate);
    void setParameters(double attackMs, double decayMs, double sustainLevel, double releaseMs);
    double process();
    bool isActive() const { return state != IDLE; }
    double getCurrentLevel() const { return currentLevel; }

private:
    void recalculateRates();

    State state;
    double sampleRate;
    double currentLevel;

    double attackTime;
    double decayTime;
    double sustainLevel;
    double releaseTime;

    double attackRate;
    double decayRate;
    double releaseRate;
    double sustainDecayRate;
    double releaseStartLevel;
};

#endif // ADSRENVELOPE_H
