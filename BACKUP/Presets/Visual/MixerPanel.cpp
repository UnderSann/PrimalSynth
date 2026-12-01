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
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Основные контролы синтезатора
    QGroupBox* synthGroup = new QGroupBox("Synth Controls", this);
    QHBoxLayout* synthLayout = new QHBoxLayout(synthGroup);

    // Waveform selector с пользовательской опцией
    synthLayout->addWidget(new QLabel("Waveform:", this));
    waveTypeCombo = new QComboBox(this);
    waveTypeCombo->addItems({"Sine", "Square", "Saw", "Triangle", "Custom"});
    waveTypeCombo->setCurrentIndex(0); // Синус по умолчанию
    connect(waveTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MixerPanel::onWaveformChanged);
    synthLayout->addWidget(waveTypeCombo);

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

    // Кнопки сохранения/загрузки пресетов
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

    // Wave Editor - добавляем в основную компоновку
    waveEditor = new WaveEditor(this);

    // Подключаем сигналы wave editor
    connect(waveEditor, &WaveEditor::waveformChanged, this, [this](const QVector<float>& waveform) {
        // Применяем custom waveform только если выбран Custom режим
        if (waveTypeCombo->currentIndex() == 4) {
            synth->setCustomWaveform(waveform);
        }
    });

    // Подключаем сигнал смены типа волны из редактора (при начале редактирования)
    connect(waveEditor, &WaveEditor::waveTypeChanged, this, [this](int waveType) {
        // Автоматически переключаем на Custom при начале редактирования
        if (waveType == 4 && waveTypeCombo->currentIndex() != 4) {
            waveTypeCombo->setCurrentIndex(4);
            synth->setCustomWaveform(waveEditor->getWaveform());
        }
    });

    mainLayout->addWidget(waveEditor);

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

    mainLayout->addWidget(tuningGroup);

    // ADSR контролы
    adsrArea = new ADSRArea(this);
    connect(adsrArea, &ADSRArea::envelopeChanged,
            this, &MixerPanel::onEnvelopeChanged);

    mainLayout->addWidget(adsrArea);

    // Применяем начальные настройки
    synth->setVolume(0.5);
    synth->setWaveType(WaveType::Sine); // Синус по умолчанию
    emit tuningChanged(tuningFrequency);
    emit octaveShiftChanged(octaveShift);
    // ВОЗВРАЩАЕМ ФОКУС НА КЛАВИАТУРУ
    emit requestKeyboardFocus();
    // Инициализируем wave editor с текущим типом волны
    waveEditor->setCurrentWaveType(0); // Начинаем с синусоиды
    waveEditor->show(); // Всегда показываем редактор
}

void MixerPanel::onSavePresetClicked() {
    // Гарантируем что папка существует
    ensurePresetsDirectoryExists();

    QString fileName = QFileDialog::getSaveFileName(this,
                                                    "Save Synth Preset",
                                                    getPresetsDirectory() + "/synth_preset.synth",
                                                    "Synth Presets (*.synth)");

    if (!fileName.isEmpty()) {
        // Добавляем расширение если его нет
        if (!fileName.endsWith(".synth", Qt::CaseInsensitive)) {
            fileName += ".synth";
        }

        if (saveSynthPreset(fileName)) {
            // Без сообщения об успехе
        } else {
            QMessageBox::warning(this, "Error", "Failed to save synth preset.");
        }
    }
}

void MixerPanel::onLoadPresetClicked() {
    // Гарантируем что папка существует
    ensurePresetsDirectoryExists();

    QString fileName = QFileDialog::getOpenFileName(this,
                                                    "Load Synth Preset",
                                                    getPresetsDirectory(),
                                                    "Synth Presets (*.synth)");

    if (!fileName.isEmpty()) {
        if (loadSynthPreset(fileName)) {
            // Без сообщения об успехе
        } else {
            QMessageBox::warning(this, "Error",
                                 "Failed to load synth preset. File may be corrupted or incompatible.");
        }
    }
}

QString MixerPanel::getPresetsDirectory() const {
    // Создаем папку SynthPresets рядом с исполняемым файлом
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

    // Записываем заголовок файла для проверки совместимости
    out << quint32(0x53594E54); // "SYNT" в hex

    // Записываем версию формата
    out << quint16(1);

    // Сохраняем настройки волны (всегда сохраняем текущие точки)
    QVector<QPointF> wavePoints = waveEditor->getWaveformPoints();
    out << quint32(wavePoints.size());
    for (const QPointF& point : wavePoints) {
        out << point.x() << point.y();
    }

    // Сохраняем ADSR настройки
    out << adsrArea->getAttack();
    out << adsrArea->getDecay();
    out << adsrArea->getSustain();
    out << adsrArea->getRelease();

    // Сохраняем тип волны
    out << quint32(waveTypeCombo->currentIndex());

    // Сохраняем громкость
    out << volumeSlider->value();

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

    // Проверяем заголовок файла
    quint32 magic;
    in >> magic;
    if (magic != 0x53594E54) { // "SYNT"
        qDebug() << "Invalid file format - wrong magic number";
        file.close();
        return false;
    }

    // Проверяем версию
    quint16 version;
    in >> version;
    if (version != 1) {
        qDebug() << "Unsupported file version:" << version;
        file.close();
        return false;
    }

    // Читаем точки волны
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

        // Проверяем валидность координат
        if (x < 0.0 || x > 1.0 || y < -1.0 || y > 1.0) {
            qDebug() << "Invalid wave point coordinates:" << x << y;
            file.close();
            return false;
        }

        wavePoints.append(QPointF(x, y));
    }

    // Проверяем что первая точка имеет X=0, последняя X=1
    if (wavePoints.first().x() != 0.0 || wavePoints.last().x() != 1.0) {
        qDebug() << "First point must have X=0.0, last point must have X=1.0";
        file.close();
        return false;
    }

    // Читаем ADSR настройки
    double attack, decay, sustain, release;
    in >> attack >> decay >> sustain >> release;

    // Проверяем валидность ADSR значений
    if (attack < 1 || attack > 1000 || decay < 10 || decay > 2000 ||
        sustain < 0 || sustain > 1 || release < 10 || release > 5000) {
        qDebug() << "Invalid ADSR values";
        file.close();
        return false;
    }

    // Читаем тип волны
    quint32 waveType;
    in >> waveType;

    if (waveType > 4) { // Максимальный индекс волны
        qDebug() << "Invalid wave type:" << waveType;
        file.close();
        return false;
    }

    // Читаем громкость
    int volume;
    in >> volume;

    if (volume < 0 || volume > 100) {
        qDebug() << "Invalid volume:" << volume;
        file.close();
        return false;
    }

    // Применяем все настройки
    waveEditor->setWaveformPoints(wavePoints);
    adsrArea->setAttack(attack);
    adsrArea->setDecay(decay);
    adsrArea->setSustain(sustain);
    adsrArea->setRelease(release);
    waveTypeCombo->setCurrentIndex(waveType);
    volumeSlider->setValue(volume);

    file.close();
    return true;
}

// Остальные методы остаются без изменений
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
        // ВОЗВРАЩАЕМ ФОКУС НА КЛАВИАТУРУ
        emit requestKeyboardFocus();
        qDebug() << "Tuning changed to:" << tuningFrequency << "Hz";
    } else {
        // Возвращаем предыдущее значение если ввод некорректен
        tuningEdit->setText(QString::number(tuningFrequency, 'f', 3));
        QMessageBox::warning(this, "Invalid Tuning",
                             "Please enter a value between 415.000 and 460.000 Hz");
    }
}

void MixerPanel::onWaveformChanged(int index) {
    // Просто передаем индекс, не конвертируем в WaveType
    synth->setWaveType(static_cast<WaveType>(index));
    waveEditor->setCurrentWaveType(index);

    if (index == 4) {  // Custom = индекс 4
        synth->setCustomWaveform(waveEditor->getWaveform());
    } else {
        synth->setCustomWaveform(QVector<float>());
    }

    emit requestKeyboardFocus();
    emit waveformChanged(index);  // Передаем индекс
}

void MixerPanel::onVolumeChanged(int value) {
    volumeLabel->setText(QString("%1%").arg(value));
    double volume = value / 100.0;
    synth->setVolume(volume);
    // ВОЗВРАЩАЕМ ФОКУС НА КЛАВИАТУРУ
    emit requestKeyboardFocus();
    emit volumeChanged(volume);
}

void MixerPanel::onEnvelopeChanged(double attack, double decay, double sustain, double release) {
    synth->setADSREnvelope(attack, decay, sustain, release);
}

void MixerPanel::onOctaveShiftChanged(int index) {
    // C1=0, C2=1, C3=2, C4=3, C5=4, C6=5, C7=6
    // Сдвиг относительно C4: C4=0, C3=-1, C5=+1 и т.д.
    octaveShift = index - 3;
    emit requestKeyboardFocus();
    emit octaveShiftChanged(octaveShift);
    qDebug() << "Octave shift changed to:" << octaveShift << "octaves";
}
