#include "MixerPanel.h"
#include <QDebug>
#include <cmath>
#include <QMessageBox>
#include <QRegularExpressionValidator>

MixerPanel::MixerPanel(SynthEngine* synthEngine, QWidget* parent)
    : QWidget(parent), synth(synthEngine), tuningFrequency(440.0), octaveShift(0) {
    setupUI();
}

void MixerPanel::setupUI() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Основные контролы синтезатора
    QGroupBox* synthGroup = new QGroupBox("Synth Controls", this);
    QHBoxLayout* synthLayout = new QHBoxLayout(synthGroup);

    // Waveform selector
    synthLayout->addWidget(new QLabel("Waveform:", this));
    waveformCombo = new QComboBox(this);
    waveformCombo->addItems({"Sine", "Square", "Saw", "Triangle"});
    connect(waveformCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MixerPanel::onWaveformChanged);
    synthLayout->addWidget(waveformCombo);

    // Volume slider
    synthLayout->addWidget(new QLabel("Volume:", this));
    volumeSlider = new QSlider(Qt::Horizontal, this);
    volumeSlider->setRange(0, 100);
    volumeSlider->setValue(50);
    volumeSlider->setFixedWidth(100);
    connect(volumeSlider, &QSlider::valueChanged, this, &MixerPanel::onVolumeChanged);
    synthLayout->addWidget(volumeSlider);

    volumeLabel = new QLabel("50%", this);
    synthLayout->addWidget(volumeLabel);

    synthLayout->addStretch();

    // Группа для настройки строя и октав
    QGroupBox* tuningGroup = new QGroupBox("Tuning & Octave", this);
    QHBoxLayout* tuningLayout = new QHBoxLayout(tuningGroup);

    // Настройка строя - улучшенное поле ввода
    tuningLayout->addWidget(new QLabel("Tuning (Hz):", this));

    tuningEdit = new QLineEdit(this);
    tuningEdit->setText("440.000");
    tuningEdit->setFixedWidth(80);
    tuningEdit->setAlignment(Qt::AlignRight);
    tuningEdit->setToolTip("Enter tuning frequency (415.000 - 460.000 Hz)\nUse dot or comma as decimal separator");

    // Валидатор для Qt6 (QRegularExpressionValidator вместо QRegExpValidator)
    QRegularExpressionValidator* validator = new QRegularExpressionValidator(
        QRegularExpression("^[4][1-6][0-9][\\.,]?[0-9]{0,3}$"), this);
    tuningEdit->setValidator(validator);

    tuningLayout->addWidget(tuningEdit);

    // Кнопка применения
    QPushButton* applyBtn = new QPushButton("Apply", this);
    applyBtn->setFixedWidth(50);
    connect(applyBtn, &QPushButton::clicked, this, &MixerPanel::onTuningChanged);
    tuningLayout->addWidget(applyBtn);

    // Быстрые кнопки для стандартных строев
    QPushButton* standardBtn = new QPushButton("440", this);
    standardBtn->setFixedWidth(35);
    standardBtn->setToolTip("Modern standard tuning");
    connect(standardBtn, &QPushButton::clicked, this, [this]() {
        tuningEdit->setText("440.000");
        onTuningChanged();
    });

    QPushButton* baroqueBtn = new QPushButton("415", this);
    baroqueBtn->setFixedWidth(35);
    baroqueBtn->setToolTip("Baroque tuning");
    connect(baroqueBtn, &QPushButton::clicked, this, [this]() {
        tuningEdit->setText("415.000");
        onTuningChanged();
    });

    QPushButton* classicalBtn = new QPushButton("430", this);
    classicalBtn->setFixedWidth(35);
    classicalBtn->setToolTip("Classical tuning");
    connect(classicalBtn, &QPushButton::clicked, this, [this]() {
        tuningEdit->setText("430.000");
        onTuningChanged();
    });

    tuningLayout->addWidget(standardBtn);
    tuningLayout->addWidget(baroqueBtn);
    tuningLayout->addWidget(classicalBtn);

    // Сдвиг октав
    tuningLayout->addWidget(new QLabel("Octave:", this));
    octaveShiftCombo = new QComboBox(this);
    octaveShiftCombo->addItems({"C1", "C2", "C3", "C4", "C5", "C6", "C7"});
    octaveShiftCombo->setCurrentIndex(3); // C4 по умолчанию
    octaveShiftCombo->setToolTip("Reference octave for keyboard mapping");
    connect(octaveShiftCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MixerPanel::onOctaveShiftChanged);
    tuningLayout->addWidget(octaveShiftCombo);

    tuningLayout->addStretch();

    // ADSR контролы
    adsrArea = new ADSRArea(this);
    connect(adsrArea, &ADSRArea::envelopeChanged,
            this, &MixerPanel::onEnvelopeChanged);

    mainLayout->addWidget(synthGroup);
    mainLayout->addWidget(tuningGroup);
    mainLayout->addWidget(adsrArea);

    // Применяем начальные настройки
    synth->setVolume(0.5);
    emit tuningChanged(tuningFrequency);
    emit octaveShiftChanged(octaveShift);
}

void MixerPanel::onTuningChanged() {
    QString text = tuningEdit->text();

    // Заменяем запятую на точку для корректного преобразования
    text = text.replace(',', '.');

    // Проверяем, есть ли точка, если нет - добавляем .000
    if (!text.contains('.')) {
        text += ".000";
        tuningEdit->setText(text);
    }

    bool ok;
    double newTuning = text.toDouble(&ok);

    if (ok && newTuning >= 415.0 && newTuning <= 460.0) {
        tuningFrequency = newTuning;
        // Форматируем обратно к красивому виду
        tuningEdit->setText(QString::number(tuningFrequency, 'f', 3));
        emit tuningChanged(tuningFrequency);
        qDebug() << "Tuning changed to:" << tuningFrequency << "Hz";
    } else {
        // Возвращаем предыдущее значение если ввод некорректен
        tuningEdit->setText(QString::number(tuningFrequency, 'f', 3));
        QMessageBox::warning(this, "Invalid Tuning",
                             "Please enter a value between 415.000 and 460.000 Hz");
    }
}

void MixerPanel::onWaveformChanged(int index) {
    WaveType type = static_cast<WaveType>(index);
    synth->setWaveType(type);
    emit waveformChanged(type);
}

void MixerPanel::onVolumeChanged(int value) {
    volumeLabel->setText(QString("%1%").arg(value));
    double volume = value / 100.0;
    synth->setVolume(volume);
    emit volumeChanged(volume);
}

void MixerPanel::onEnvelopeChanged(double attack, double decay, double sustain, double release) {
    synth->setADSREnvelope(attack, decay, sustain, release);
}

void MixerPanel::onOctaveShiftChanged(int index) {
    // C1=0, C2=1, C3=2, C4=3, C5=4, C6=5, C7=6
    // Сдвиг относительно C4: C4=0, C3=-1, C5=+1 и т.д.
    octaveShift = index - 3;
    emit octaveShiftChanged(octaveShift);
    qDebug() << "Octave shift changed to:" << octaveShift << "octaves";
}
