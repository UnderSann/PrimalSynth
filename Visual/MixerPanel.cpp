#include "MixerPanel.h"
#include <QDebug>
#include <cmath>
#include <QMessageBox>
#include <QRegularExpressionValidator>
#include <QDataStream>
#include <QApplication>
#include <QDir>

MixerPanel::MixerPanel(SynthEngine* synthEngine, QWidget* parent)
    : QWidget(parent), synth(synthEngine), tuningFrequency(440.0), octaveShift(0) {
    setupUI();
}

void MixerPanel::setupUI() {
    setMinimumWidth(680);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 12, 4); // Справа запас под скроллбар
    mainLayout->setSpacing(8);

    // 1. Synth Controls
    QGroupBox* synthGroup = new QGroupBox("Synth Controls", this);
    synthGroup->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    QHBoxLayout* synthLayout = new QHBoxLayout(synthGroup);

    synthLayout->addWidget(new QLabel("Waveform:", this));
    waveTypeCombo = new QComboBox(this);
    waveTypeCombo->addItems({"Sine", "Square", "Saw", "Triangle", "Custom"});
    waveTypeCombo->setCurrentIndex(0);
    connect(waveTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MixerPanel::onWaveformChanged);
    synthLayout->addWidget(waveTypeCombo);

    synthLayout->addWidget(new QLabel("Volume:", this));
    volumeSlider = new QSlider(Qt::Horizontal, this);
    volumeSlider->setRange(0, 100);
    volumeSlider->setValue(50);
    volumeSlider->setFixedWidth(100);
    connect(volumeSlider, &QSlider::valueChanged, this, &MixerPanel::onVolumeChanged);
    synthLayout->addWidget(volumeSlider);

    volumeLabel = new QLabel("50%", this);
    volumeLabel->setFixedWidth(36);
    synthLayout->addWidget(volumeLabel);

    savePresetButton = new QPushButton("Save Preset", this);
    savePresetButton->setToolTip("Save current synth settings as preset");
    connect(savePresetButton, &QPushButton::clicked, this, &MixerPanel::onSavePresetClicked);
    synthLayout->addWidget(savePresetButton);

    loadPresetButton = new QPushButton("Load Preset", this);
    loadPresetButton->setToolTip("Load synth settings from preset");
    connect(loadPresetButton, &QPushButton::clicked, this, &MixerPanel::onLoadPresetClicked);
    synthLayout->addWidget(loadPresetButton);

    synthLayout->addStretch();
    mainLayout->addWidget(synthGroup);

    // 2. Wave Editor
    waveEditor = new WaveEditor(this);
    waveEditor->setMinimumHeight(260);
    waveEditor->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    connect(waveEditor, &WaveEditor::waveformChanged, this, [this](const QVector<float>& waveform) {
        if (waveTypeCombo->currentIndex() == 4) {
            synth->setCustomWaveform(waveform);
        }
    });
    connect(waveEditor, &WaveEditor::waveTypeChanged, this, [this](int waveType) {
        if (waveType == 4 && waveTypeCombo->currentIndex() != 4) {
            waveTypeCombo->setCurrentIndex(4);
            synth->setCustomWaveform(waveEditor->getWaveform());
        }
    });
    mainLayout->addWidget(waveEditor);

    // 3. Tuning & Octave
    QGroupBox* tuningGroup = new QGroupBox("Tuning & Octave", this);
    tuningGroup->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    QHBoxLayout* tuningLayout = new QHBoxLayout(tuningGroup);

    tuningLayout->addWidget(new QLabel("Tuning (Hz):", this));

    tuningSlider = new QSlider(Qt::Horizontal, this);
    tuningSlider->setRange(4150, 4650);
    tuningSlider->setValue(4400);
    tuningSlider->setFixedWidth(120);
    tuningSlider->setToolTip("Adjust tuning frequency (415.0 - 465.0 Hz)");
    connect(tuningSlider, &QSlider::valueChanged, this, &MixerPanel::onTuningSliderChanged);
    tuningLayout->addWidget(tuningSlider);

    tuningEdit = new QLineEdit(this);
    tuningEdit->setText("440.0");
    tuningEdit->setFixedWidth(60);
    tuningEdit->setAlignment(Qt::AlignRight);
    tuningEdit->setToolTip("Enter tuning frequency (415.0 - 465.0 Hz)");
    connect(tuningEdit, &QLineEdit::editingFinished, this, &MixerPanel::onTuningEditChanged);
    tuningLayout->addWidget(tuningEdit);

    auto addTuningBtn = [this, tuningLayout](const QString& text, double freq, const QString& tip) {
        QPushButton* btn = new QPushButton(text, this);
        btn->setFixedWidth(36);
        btn->setToolTip(tip);
        connect(btn, &QPushButton::clicked, this, [this, freq]() { setTuningFrequency(freq); });
        tuningLayout->addWidget(btn);
    };

    addTuningBtn("415", 415.0, "Baroque tuning (415 Hz)");
    addTuningBtn("430", 430.0, "Classical tuning (430 Hz)");
    addTuningBtn("440", 440.0, "Modern standard tuning (440 Hz)");
    addTuningBtn("450", 450.0, "Tuning (450 Hz)");
    addTuningBtn("465", 465.0, "Tuning (465 Hz)");

    tuningLayout->addWidget(new QLabel("Octave:", this));
    octaveShiftCombo = new QComboBox(this);
    octaveShiftCombo->addItems({"C1", "C2", "C3", "C4", "C5", "C6", "C7"});
    octaveShiftCombo->setCurrentIndex(3);
    octaveShiftCombo->setToolTip("Reference octave for keyboard mapping");
    connect(octaveShiftCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MixerPanel::onOctaveShiftChanged);
    tuningLayout->addWidget(octaveShiftCombo);

    tuningLayout->addStretch();
    mainLayout->addWidget(tuningGroup);

    // 4. ADSR
    adsrArea = new ADSRArea(this);
    adsrArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(adsrArea, &ADSRArea::envelopeChanged,
            this, &MixerPanel::onEnvelopeChanged);
    mainLayout->addWidget(adsrArea);

    // 5. LFO Modulation
    QGroupBox* lfoGroup = new QGroupBox("LFO Modulation", this);
    lfoGroup->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    QHBoxLayout* lfoLayout = new QHBoxLayout(lfoGroup);

    lfoLayout->addWidget(new QLabel("LFO Rate:", this));
    lfoRateSlider = new QSlider(Qt::Horizontal, this);
    lfoRateSlider->setRange(0, 1000);
    lfoRateSlider->setValue(732);
    lfoRateSlider->setFixedWidth(180);
    lfoRateSlider->setToolTip("LFO frequency (0.001 - 20.000 Hz)");
    connect(lfoRateSlider, &QSlider::valueChanged, this, &MixerPanel::onLFORateChanged);
    lfoLayout->addWidget(lfoRateSlider);

    lfoRateLabel = new QLabel("5.000 Hz", this);
    lfoRateLabel->setFixedWidth(65);
    lfoLayout->addWidget(lfoRateLabel);

    lfoLayout->addWidget(new QLabel("LFO Depth:", this));
    lfoDepthSlider = new QSlider(Qt::Horizontal, this);
    lfoDepthSlider->setRange(0, 100);
    lfoDepthSlider->setValue(0);
    lfoDepthSlider->setFixedWidth(120);
    lfoDepthSlider->setToolTip("LFO modulation depth (0 - 50%)");
    connect(lfoDepthSlider, &QSlider::valueChanged, this, &MixerPanel::onLFODepthChanged);
    lfoLayout->addWidget(lfoDepthSlider);

    lfoDepthLabel = new QLabel("0.0%", this);
    lfoDepthLabel->setFixedWidth(45);
    lfoLayout->addWidget(lfoDepthLabel);

    lfoLayout->addStretch();
    mainLayout->addWidget(lfoGroup);

    // Пружина снизу, чтобы боксы не растягивались на высоком экране
    mainLayout->addStretch();

    // Начальные настройки
    synth->setVolume(0.5);
    synth->setWaveType(WaveType::Sine);
    emit tuningChanged(tuningFrequency);
    emit octaveShiftChanged(octaveShift);
    emit requestKeyboardFocus();

    waveEditor->setCurrentWaveType(0);
    waveEditor->show();
}

void MixerPanel::onLFORateChanged(int value) {
    double normalized = value / 1000.0;
    double rate;

    if (value == 0) {
        rate = 0.001;
    } else {
        rate = 0.001 * std::pow(20000.0, normalized);
    }

    rate = std::clamp(rate, 0.001, 20.0);

    QString rateText = QString("%1 Hz").arg(rate, 0, 'f', 3);

    lfoRateLabel->setText(rateText);
    synth->setLFORate(rate);
    emit lfoRateChanged(rate);
    emit requestKeyboardFocus();

    qDebug() << "LFO Rate:" << rate << "Hz (slider value:" << value << ")";
}

void MixerPanel::onLFODepthChanged(int value) {
    double depth = value / 200.0;
    lfoDepthLabel->setText(QString("%1%").arg(value / 2.0, 0, 'f', 1));
    synth->setLFODepth(depth);
    emit lfoDepthChanged(depth);
    emit requestKeyboardFocus();

    qDebug() << "LFO Depth:" << (depth * 100) << "%";
}

void MixerPanel::onTuningSliderChanged(int value) {
    double frequency = value / 10.0;
    setTuningFrequency(frequency);
}

void MixerPanel::onTuningEditChanged() {
    QString text = tuningEdit->text();
    text = text.replace(',', '.');

    bool ok;
    double frequency = text.toDouble(&ok);

    if (!ok) {
        frequency = tuningFrequency;
    }

    setTuningFrequency(frequency);
}

void MixerPanel::setTuningFrequency(double frequency) {
    if (qFuzzyCompare(tuningFrequency, frequency)) {
        return;
    }
    if (frequency < 415.0) frequency = 415.0;
    if (frequency > 465.0) frequency = 465.0;

    tuningFrequency = frequency;

    tuningSlider->setValue(static_cast<int>(frequency * 10));
    tuningEdit->setText(QString::number(frequency, 'f', 1));

    synth->setTuningFrequency(tuningFrequency);
    emit tuningChanged(tuningFrequency);
    emit requestKeyboardFocus();

    qDebug() << "Tuning changed to:" << tuningFrequency << "Hz";
}

void MixerPanel::onSavePresetClicked() {
    ensurePresetsDirectoryExists();

    QString fileName = QFileDialog::getSaveFileName(this,
                                                    "Save Synth Preset",
                                                    getPresetsDirectory() + "/synth_preset.synth",
                                                    "Synth Presets (*.synth)");

    if (!fileName.isEmpty()) {
        if (!fileName.endsWith(".synth", Qt::CaseInsensitive)) {
            fileName += ".synth";
        }

        if (!saveSynthPreset(fileName)) {
            QMessageBox::warning(this, "Error", "Failed to save synth preset.");
        }
    }
}

void MixerPanel::onLoadPresetClicked() {
    ensurePresetsDirectoryExists();

    QString fileName = QFileDialog::getOpenFileName(this,
                                                    "Load Synth Preset",
                                                    getPresetsDirectory(),
                                                    "Synth Presets (*.synth)");

    if (!fileName.isEmpty()) {
        if (!loadSynthPreset(fileName)) {
            QMessageBox::warning(this, "Error",
                                 "Failed to load synth preset. File may be corrupted or incompatible.");
        }
    }
}

QString MixerPanel::getPresetsDirectory() const {
    return QApplication::applicationDirPath() + "/SynthPresets";
}

void MixerPanel::ensurePresetsDirectoryExists() const {
    QDir presetsDir(getPresetsDirectory());
    if (!presetsDir.exists()) {
        presetsDir.mkpath(".");
    }
}

bool MixerPanel::saveSynthPreset(const QString& filename) {
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly)) {
        qDebug() << "Cannot open file for writing:" << filename;
        return false;
    }

    QDataStream out(&file);
    out.setVersion(QDataStream::Qt_6_0);

    out << Constants::Preset::FILE_TYPE;
    out << Constants::Preset::FILE_VERSION;

    QVector<QPointF> wavePoints = waveEditor->getWaveformPoints();
    out << quint32(wavePoints.size());
    for (const QPointF& point : wavePoints) {
        out << point.x() << point.y();
    }

    out << adsrArea->getAttack();
    out << adsrArea->getDecay();
    out << adsrArea->getSustain();
    out << adsrArea->getRelease();

    out << quint32(waveTypeCombo->currentIndex());
    out << volumeSlider->value();

    out << synth->getLFORate();
    out << synth->getLFODepth();

    file.close();
    return true;
}

bool MixerPanel::loadSynthPreset(const QString& filename) {
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Cannot open file for reading:" << filename;
        return false;
    }

    QDataStream in(&file);
    in.setVersion(QDataStream::Qt_6_0);

    quint32 magic;
    in >> magic;
    if (magic != Constants::Preset::FILE_TYPE) {
        qDebug() << "Invalid file format - wrong file type";
        file.close();
        return false;
    }

    quint16 version;
    in >> version;
    if (version != Constants::Preset::FILE_VERSION) {
        qDebug() << "Unsupported file version:" << version;
        file.close();
        return false;
    }

    quint32 wavePointCount;
    in >> wavePointCount;

    if (wavePointCount < 2 || wavePointCount > 1000) {
        qDebug() << "Invalid wave point count:" << wavePointCount;
        file.close();
        return false;
    }

    QVector<QPointF> wavePoints;
    wavePoints.reserve(wavePointCount);

    for (quint32 i = 0; i < wavePointCount; ++i) {
        double x, y;
        in >> x >> y;

        if (x < 0.0 || x > 1.0 || y < -1.0 || y > 1.0) {
            qDebug() << "Invalid wave point coordinates:" << x << y;
            file.close();
            return false;
        }

        wavePoints.append(QPointF(x, y));
    }

    if (wavePoints.first().x() != 0.0 || wavePoints.last().x() != 1.0) {
        qDebug() << "First point must have X=0.0, last point must have X=1.0";
        file.close();
        return false;
    }

    double attack, decay, sustain, release;
    in >> attack >> decay >> sustain >> release;

    if (attack < 1 || attack > 1000 || decay < 10 || decay > 2000 ||
        sustain < 0 || sustain > 1 || release < 10 || release > 5000) {
        qDebug() << "Invalid ADSR values";
        file.close();
        return false;
    }

    quint32 waveType;
    in >> waveType;

    if (waveType > 4) {
        qDebug() << "Invalid wave type:" << waveType;
        file.close();
        return false;
    }

    int volume;
    in >> volume;

    if (volume < 0 || volume > 100) {
        qDebug() << "Invalid volume:" << volume;
        file.close();
        return false;
    }

    waveEditor->setWaveformPoints(wavePoints);
    adsrArea->setAttack(attack);
    adsrArea->setDecay(decay);
    adsrArea->setSustain(sustain);
    adsrArea->setRelease(release);
    waveTypeCombo->setCurrentIndex(waveType);
    volumeSlider->setValue(volume);

    double lfoRate = -1, lfoDepth = -1;
    in >> lfoRate >> lfoDepth;

    if (lfoRate < 0.001 || lfoRate > 20.0 || lfoDepth < 0.0 || lfoDepth > 0.5) {
        lfoRate = Constants::DEFAULT_LFO_RATE;
        lfoDepth = Constants::DEFAULT_LFO_DEPTH;
    }

    synth->setLFORate(lfoRate);
    synth->setLFODepth(lfoDepth);
    double normalized = std::log(lfoRate / 0.001) / std::log(20000.0);
    int rateSliderValue = static_cast<int>(normalized * 1000);
    lfoRateSlider->setValue(rateSliderValue);

    int depthSliderValue = static_cast<int>(lfoDepth * 200);
    lfoDepthSlider->setValue(depthSliderValue);

    onLFORateChanged(rateSliderValue);
    onLFODepthChanged(depthSliderValue);

    file.close();
    return true;
}

void MixerPanel::onWaveformChanged(int index) {
    synth->setWaveType(static_cast<WaveType>(index));
    waveEditor->setCurrentWaveType(index);

    if (index == 4) {
        synth->setCustomWaveform(waveEditor->getWaveform());
    } else {
        synth->setCustomWaveform(QVector<float>());
    }

    emit requestKeyboardFocus();
    emit waveformChanged(index);
}

void MixerPanel::onVolumeChanged(int value) {
    volumeLabel->setText(QString("%1%").arg(value));

    double normalized = value / 100.0;
    double volume = 3.0 * normalized * normalized - 2.0 * normalized * normalized * normalized;

    synth->setVolume(volume);
    qDebug() << "Volume (S-curve):" << volume;
    emit requestKeyboardFocus();
    emit volumeChanged(volume);
}

void MixerPanel::onEnvelopeChanged(double attack, double decay, double sustain, double release) {
    synth->setADSREnvelope(attack, decay, sustain, release);
}

void MixerPanel::onOctaveShiftChanged(int index) {
    octaveShift = index - 3;
    emit requestKeyboardFocus();
    emit octaveShiftChanged(octaveShift);
    qDebug() << "Octave shift changed to:" << octaveShift << "octaves";
}
