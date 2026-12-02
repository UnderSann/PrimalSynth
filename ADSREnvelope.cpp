#include "ADSREnvelope.h"
#include <algorithm>
#include <cmath>

ADSREnvelope::ADSREnvelope()
    : state(IDLE)
    , sampleRate(44100.0)
    , currentLevel(0.0)
    , attackTime(0.05)
    , decayTime(0.1)
    , sustainLevel(0.7)
    , releaseTime(0.2)
    , attackCoeff(0.0)
    , decayCoeff(0.0)
    , releaseCoeff(0.0)
    , sustainDecayCoeff(0.0) {
    recalculateRates();
}

double ADSREnvelope::calcExpCoeff(double timeSec) const {
    if (timeSec <= 0.0005 || sampleRate <= 0.0) {
        return 0.0;
    }
    // Коэффициент однополюсного экспоненциального фильтра (достигает ~99% за timeSec)
    return std::exp(-4.6 / (timeSec * sampleRate));
}

void ADSREnvelope::recalculateRates() {
    double actualAttackTime = std::max(attackTime, 0.002);
    attackCoeff = calcExpCoeff(actualAttackTime);
    decayCoeff = calcExpCoeff(decayTime);
    releaseCoeff = calcExpCoeff(releaseTime);
    sustainDecayCoeff = calcExpCoeff(1.0);
}

void ADSREnvelope::noteOn() {
    if (state == IDLE || state == RELEASE || state == SUSTAIN_DECAY) {
        state = ATTACK;
    }
}

void ADSREnvelope::noteOff() {
    if (state != IDLE && state != RELEASE) {
        state = RELEASE;
    }
}

void ADSREnvelope::startSustainDecay() {
    if (state != IDLE && state != RELEASE && state != SUSTAIN_DECAY) {
        state = SUSTAIN_DECAY;
    }
}

void ADSREnvelope::setSampleRate(double sr) {
    sampleRate = sr;
    recalculateRates();
}

void ADSREnvelope::setParameters(double attackMs, double decayMs, double sustainLvl, double releaseMs) {
    attackTime = std::max(attackMs / 1000.0, 0.002);
    decayTime = std::max(decayMs / 1000.0, 0.001);
    sustainLevel = std::clamp(sustainLvl, 0.0, 1.0);
    releaseTime = std::max(releaseMs / 1000.0, 0.001);

    recalculateRates();
}

double ADSREnvelope::process() {
    constexpr double EPSILON = 0.0005;
    constexpr double ATTACK_TARGET = 1.05; // Небольшой запас, чтобы экспонента плавно пересекла 1.0

    switch (state) {
    case ATTACK:
        currentLevel = ATTACK_TARGET + (currentLevel - ATTACK_TARGET) * attackCoeff;
        if (currentLevel >= 1.0) {
            currentLevel = 1.0;
            state = DECAY;
        }
        break;

    case DECAY:
        currentLevel = sustainLevel + (currentLevel - sustainLevel) * decayCoeff;
        if (currentLevel <= sustainLevel + EPSILON) {
            currentLevel = sustainLevel;
            state = SUSTAIN;
        }
        break;

    case SUSTAIN:
        currentLevel = sustainLevel;
        break;

    case SUSTAIN_DECAY:
        currentLevel *= sustainDecayCoeff;
        if (currentLevel <= EPSILON) {
            currentLevel = 0.0;
            state = IDLE;
        }
        break;

    case RELEASE:
        currentLevel *= releaseCoeff;
        if (currentLevel <= EPSILON) {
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
