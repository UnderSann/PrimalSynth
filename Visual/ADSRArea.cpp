#include "ADSRArea.h"
#include <QGridLayout>
#include <QVBoxLayout>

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
    QGridLayout* grid = new QGridLayout(adsrGroup);

    // Attack
    attackSlider = new QSlider(Qt::Horizontal);
    attackSlider->setRange(1, 1000);
    attackSlider->setValue(20);
    connect(attackSlider, &QSlider::valueChanged, this, &ADSRArea::onAttackChanged);
    attackLabel = new QLabel("20 ms");
    attackLabel->setFixedWidth(60);
    attackLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    grid->addWidget(new QLabel("Attack:"), 0, 0);
    grid->addWidget(attackSlider, 0, 1);
    grid->addWidget(attackLabel, 0, 2);

    // Decay
    decaySlider = new QSlider(Qt::Horizontal);
    decaySlider->setRange(10, 2000);
    decaySlider->setValue(100);
    connect(decaySlider, &QSlider::valueChanged, this, &ADSRArea::onDecayChanged);
    decayLabel = new QLabel("100 ms");
    decayLabel->setFixedWidth(60);
    decayLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    grid->addWidget(new QLabel("Decay:"), 1, 0);
    grid->addWidget(decaySlider, 1, 1);
    grid->addWidget(decayLabel, 1, 2);

    // Sustain
    sustainSlider = new QSlider(Qt::Horizontal);
    sustainSlider->setRange(0, 100);
    sustainSlider->setValue(70);
    connect(sustainSlider, &QSlider::valueChanged, this, &ADSRArea::onSustainChanged);
    sustainLabel = new QLabel("70%");
    sustainLabel->setFixedWidth(60);
    sustainLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    grid->addWidget(new QLabel("Sustain:"), 2, 0);
    grid->addWidget(sustainSlider, 2, 1);
    grid->addWidget(sustainLabel, 2, 2);

    // Release
    releaseSlider = new QSlider(Qt::Horizontal);
    releaseSlider->setRange(10, 5000);
    releaseSlider->setValue(200);
    connect(releaseSlider, &QSlider::valueChanged, this, &ADSRArea::onReleaseChanged);
    releaseLabel = new QLabel("200 ms");
    releaseLabel->setFixedWidth(60);
    releaseLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    grid->addWidget(new QLabel("Release:"), 3, 0);
    grid->addWidget(releaseSlider, 3, 1);
    grid->addWidget(releaseLabel, 3, 2);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0); // Выравниваем вровень с остальными GroupBox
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
