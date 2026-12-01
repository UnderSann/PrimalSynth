#include "ADSRArea.h"
#include <QFormLayout>

ADSRArea::ADSRArea(QWidget* parent)
    : QWidget(parent)
    , attackValue(20.0)
    , decayValue(100.0)
    , sustainValue(0.7)
    , releaseValue(200.0) {

    setupUI();
}

void ADSRArea::setupUI() {
    QGroupBox* adsrGroup = new QGroupBox("ADSR Envelope", this);
    QFormLayout* formLayout = new QFormLayout(adsrGroup);


    // Attack
    attackSlider = new QSlider(Qt::Horizontal);
    attackSlider->setRange(1, 1000); // 1-1000 ms
    attackSlider->setValue(20);
    connect(attackSlider, &QSlider::valueChanged, this, &ADSRArea::onAttackChanged);
    attackLabel = new QLabel("20 ms");
    formLayout->addRow("Attack:", attackSlider);
    formLayout->addRow("", attackLabel);

    // Decay
    decaySlider = new QSlider(Qt::Horizontal);
    decaySlider->setRange(10, 2000); // 10-2000 ms
    decaySlider->setValue(100);
    connect(decaySlider, &QSlider::valueChanged, this, &ADSRArea::onDecayChanged);
    decayLabel = new QLabel("100 ms");
    formLayout->addRow("Decay:", decaySlider);
    formLayout->addRow("", decayLabel);

    // Sustain
    sustainSlider = new QSlider(Qt::Horizontal);
    sustainSlider->setRange(0, 100); // 0-100%
    sustainSlider->setValue(70);
    connect(sustainSlider, &QSlider::valueChanged, this, &ADSRArea::onSustainChanged);
    sustainLabel = new QLabel("70%");
    formLayout->addRow("Sustain:", sustainSlider);
    formLayout->addRow("", sustainLabel);

    // Release
    releaseSlider = new QSlider(Qt::Horizontal);
    releaseSlider->setRange(10, 5000); // 10-5000 ms
    releaseSlider->setValue(200);
    connect(releaseSlider, &QSlider::valueChanged, this, &ADSRArea::onReleaseChanged);
    releaseLabel = new QLabel("200 ms");
    formLayout->addRow("Release:", releaseSlider);
    formLayout->addRow("", releaseLabel);

    QHBoxLayout* mainLayout = new QHBoxLayout(this);
    mainLayout->addWidget(adsrGroup);
}

void ADSRArea::setAttack(double value) {
    attackValue = value;
    attackSlider->setValue(static_cast<int>(value));
    attackLabel->setText(QString("%1 ms").arg(static_cast<int>(value)));
}

void ADSRArea::setDecay(double value) {
    decayValue = value;
    decaySlider->setValue(static_cast<int>(value));
    decayLabel->setText(QString("%1 ms").arg(static_cast<int>(value)));
}

void ADSRArea::setSustain(double value) {
    sustainValue = value;
    sustainSlider->setValue(static_cast<int>(value * 100));
    sustainLabel->setText(QString("%1%").arg(static_cast<int>(value * 100)));
}

void ADSRArea::setRelease(double value) {
    releaseValue = value;
    releaseSlider->setValue(static_cast<int>(value));
    releaseLabel->setText(QString("%1 ms").arg(static_cast<int>(value)));
}

void ADSRArea::onAttackChanged(int value) {
    attackValue = value;
    attackLabel->setText(QString("%1 ms").arg(value));
    emit envelopeChanged(attackValue, decayValue, sustainValue, releaseValue);
}

void ADSRArea::onDecayChanged(int value) {
    decayValue = value;
    decayLabel->setText(QString("%1 ms").arg(value));
    emit envelopeChanged(attackValue, decayValue, sustainValue, releaseValue);
}

void ADSRArea::onSustainChanged(int value) {
    sustainValue = value / 100.0;
    sustainLabel->setText(QString("%1%").arg(value));
    emit envelopeChanged(attackValue, decayValue, sustainValue, releaseValue);
}

void ADSRArea::onReleaseChanged(int value) {
    releaseValue = value;
    releaseLabel->setText(QString("%1 ms").arg(value));
    emit envelopeChanged(attackValue, decayValue, sustainValue, releaseValue);
}
