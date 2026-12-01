#ifndef ADSRENVELOPE_H
#define ADSRENVELOPE_H

class ADSREnvelope {
public:
    enum State {
        IDLE = 0,
        ATTACK,
        DECAY,
        SUSTAIN,
        RELEASE
    };

    ADSREnvelope();

    void noteOn();
    void noteOff();
    void setSampleRate(double sampleRate);
    void setParameters(double attackMs, double decayMs, double sustainLevel, double releaseMs);

    double process();
    bool isActive() const { return state != IDLE; }
    State getState() const { return state; }
    double getCurrentLevel() const { return currentLevel; }

private:
    void recalculateRates();

    State state;
    double sampleRate;
    double currentLevel;

    // Параметры ADSR в секундах
    double attackTime;
    double decayTime;
    double sustainLevel;
    double releaseTime;

    // Расчетные значения (изменения за семпл)
    double attackRate;
    double decayRate;
    double releaseRate;
    double releaseStartLevel;
};

#endif // ADSRENVELOPE_H
