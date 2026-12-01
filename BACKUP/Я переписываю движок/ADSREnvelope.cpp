#include "ADSREnvelope.h"
#include <algorithm>
#include <cmath>
#include <QDebug>

template<typename T>
T clamp(const T& value, const T& low, const T& high) {
    return (value < low) ? low : ((value > high) ? high : value);
}

ADSREnvelope::ADSREnvelope()
    : state(IDLE)
    , sampleRate(44100.0)
    , currentLevel(0.0)
    , attackTime(0.05)
    , decayTime(0.1)
    , sustainLevel(0.7)
    , releaseTime(0.2)
    , attackRate(0.0)
    , decayRate(0.0)
    , releaseRate(0.0)
    , sustainDecayRate(0.0)
    , releaseStartLevel(0.0) {
    recalculateRates();
}

void ADSREnvelope::recalculateRates() {
    double minAttackTime = 0.002;
    double actualAttackTime = std::max(attackTime, minAttackTime);

    if (actualAttackTime > 0.0) {
        attackRate = 1.0 / (actualAttackTime * sampleRate);
    } else {
        attackRate = 1.0;
    }

    if (decayTime > 0.0) {
        decayRate = (1.0 - sustainLevel) / (decayTime * sampleRate);
    } else {
        decayRate = 1.0 - sustainLevel;
    }

    if (releaseTime > 0.0) {
        releaseRate = sustainLevel / (releaseTime * sampleRate);
    } else {
        releaseRate = sustainLevel;
    }

    double sustainDecayTime = 1.0;
    sustainDecayRate = sustainLevel / (sustainDecayTime * sampleRate);
}

void ADSREnvelope::noteOn() {
    if (state == IDLE || state == RELEASE || state == SUSTAIN_DECAY) {
        state = ATTACK;
        if (currentLevel < 0.001) currentLevel = 0.001;
    }
}

void ADSREnvelope::noteOff() {
    if (state != IDLE && state != RELEASE) {
        state = RELEASE;
        releaseStartLevel = currentLevel;
        if (releaseTime > 0.0) {
            releaseRate = currentLevel / (releaseTime * sampleRate);
        } else {
            releaseRate = currentLevel;
        }
    }
}

void ADSREnvelope::startSustainDecay() {
    // ВСЕГДА начинаем затухание из любого состояния кроме IDLE и RELEASE
    if (state != IDLE && state != RELEASE && state != SUSTAIN_DECAY) {
        state = SUSTAIN_DECAY;
        qDebug() << "Starting sustain decay from state:" << state;
    }
}

void ADSREnvelope::setSampleRate(double sr) {
    sampleRate = sr;
    recalculateRates();
}

void ADSREnvelope::setParameters(double attackMs, double decayMs, double sustainLvl, double releaseMs) {
    attackTime = std::max(attackMs / 1000.0, 0.002);
    decayTime = std::max(decayMs / 1000.0, 0.001);
    sustainLevel = clamp(sustainLvl, 0.0, 1.0);
    releaseTime = std::max(releaseMs / 1000.0, 0.001);

    recalculateRates();
}

double ADSREnvelope::process() {
    switch (state) {
    case ATTACK:
        currentLevel += attackRate;
        if (currentLevel >= 1.0) {
            currentLevel = 1.0;
            state = DECAY;
        }
        break;

    case DECAY:
        currentLevel -= decayRate;
        if (currentLevel <= sustainLevel) {
            currentLevel = sustainLevel;
            state = SUSTAIN;
        }
        break;

    case SUSTAIN:
        currentLevel = sustainLevel;
        break;

    case SUSTAIN_DECAY:
        currentLevel -= sustainDecayRate;
        if (currentLevel <= 0.0) {
            currentLevel = 0.0;
            state = IDLE;
        }
        break;

    case RELEASE:
        currentLevel -= releaseRate;
        if (currentLevel <= 0.0) {
            currentLevel = 0.0;
            state = IDLE;
        }
        break;

    case IDLE:
        currentLevel = 0.0;
        break;
    }

    return currentLevel;
}
