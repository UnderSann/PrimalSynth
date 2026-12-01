#ifndef ADSRArea_H
#define ADSRArea_H

#include <QWidget>
#include <QSlider>
#include <QLabel>
#include <QGroupBox>
#include <QFormLayout>

class ADSRArea : public QWidget {
    Q_OBJECT

public:
    explicit ADSRArea(QWidget* parent = nullptr);

    // Методы для получения текущих значений
    double getAttack() const { return attackValue; }
    double getDecay() const { return decayValue; }
    double getSustain() const { return sustainValue; }
    double getRelease() const { return releaseValue; }

    // Методы для установки значений
    void setAttack(double value);
    void setDecay(double value);
    void setSustain(double value);
    void setRelease(double value);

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

signals:
    void envelopeChanged(double attack, double decay, double sustain, double release);
};

#endif // ADSRArea_H
