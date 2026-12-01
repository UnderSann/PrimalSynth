#ifndef ADSRAREA_H
#define ADSRAREA_H

#include <QWidget>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSlider>
#include <QDial>

class ADSRArea : public QWidget {
    Q_OBJECT
public:
    explicit ADSRArea(QWidget* parent = nullptr);

    double getAttack() const { return attackValue; }
    double getDecay() const { return decayValue; }
    double getSustain() const { return sustainValue; }
    double getRelease() const { return releaseValue; }

signals:
    void envelopeChanged(double attack, double decay, double sustain, double release);

private slots:
    void onAttackChanged(int value);
    void onDecayChanged(int value);
    void onSustainChanged(int value);
    void onReleaseChanged(int value);

private:
    void setupUI();

    QSlider* attackSlider;
    QSlider* decaySlider;
    QSlider* sustainSlider;
    QSlider* releaseSlider;

    QLabel* attackLabel;
    QLabel* decayLabel;
    QLabel* sustainLabel;
    QLabel* releaseLabel;

    double attackValue;
    double decayValue;
    double sustainValue;
    double releaseValue;
};

#endif // ADSRAREA_H
