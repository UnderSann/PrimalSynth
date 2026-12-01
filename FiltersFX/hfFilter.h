#ifndef HFFILTER_H
#define HFFILTER_H

class hfFilter {
private:
    double cutoff;
    double resonance;
    double sampleRate;
    double buf0, buf1;

public:
    hfFilter() : cutoff(1.0), resonance(0.0), sampleRate(44100.0), buf0(0.0), buf1(0.0) {}

    void setCutoff(double cut) {
        cutoff = (cut < 0.01) ? 0.01 : ((cut > 0.99) ? 0.99 : cut);
    }
    void setResonance(double res) {
        resonance = (res < 0.0) ? 0.0 : ((res > 0.99) ? 0.99 : res);
    }
    void setSampleRate(double sr) { sampleRate = sr; }

    double getCutoff() const { return cutoff; }
    double getResonance() const { return resonance; }

    double process(double input) {
        // Простой high-pass фильтр
        double f = cutoff * 0.5;
        input -= buf1 * resonance;
        buf0 = buf0 + f * (input - buf0);
        buf1 = buf1 + f * (buf0 - buf1);

        return input - buf1; // High-pass output
    }

    void reset() {
        buf0 = buf1 = 0.0;
    }
};

#endif // HFFILTER_H
