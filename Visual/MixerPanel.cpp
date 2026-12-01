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
    synthGroup->setMinimumWidth(700);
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
    waveEditor->setMinimumWidth(700);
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
    tuningGroup->setMinimumWidth(700);
    QHBoxLayout* tuningLayout = new QHBoxLayout(tuningGroup);
    //tuningLayout->addStretch();
    tuningLayout->addWidget(new QLabel("Tuning (Hz):", this));

    // Крутилка для точной настройки
    tuningSlider = new QSlider(Qt::Horizontal, this);
    tuningSlider->setRange(4150, 4650); // 415.0 - 460.0 Hz с шагом 0.1
    tuningSlider->setValue(4400); // 440.0 Hz по умолчанию
    tuningSlider->setFixedWidth(120);
    tuningSlider->setToolTip("Adjust tuning frequency (415.0 - 465.0 Hz)");

    connect(tuningSlider, &QSlider::valueChanged, this, &MixerPanel::onTuningSliderChanged);

    tuningLayout->addWidget(tuningSlider);

    // Поле ввода для точного значения
    tuningEdit = new QLineEdit(this);
    tuningEdit->setText("440.0");
    tuningEdit->setFixedWidth(60);
    tuningEdit->setAlignment(Qt::AlignRight);
    tuningEdit->setToolTip("Enter tuning frequency (415.0 - 460.0 Hz)");


    connect(tuningEdit, &QLineEdit::editingFinished, this, &MixerPanel::onTuningEditChanged);
    tuningLayout->addWidget(tuningEdit);

    // Быстрые кнопки для стандартных строев
    QPushButton* baroqueBtn = new QPushButton("415", this);
    baroqueBtn->setFixedWidth(35);
    baroqueBtn->setToolTip("Baroque tuning (415 Hz)");
    connect(baroqueBtn, &QPushButton::clicked, this, [this]() {
        setTuningFrequency(415.0);
    });

    QPushButton* classicalBtn = new QPushButton("430", this);
    classicalBtn->setFixedWidth(35);
    classicalBtn->setToolTip("Classical tuning (430 Hz)");
    connect(classicalBtn, &QPushButton::clicked, this, [this]() {
        setTuningFrequency(430.0);
    });

    QPushButton* standardBtn = new QPushButton("440", this);
    standardBtn->setFixedWidth(35);
    standardBtn->setToolTip("Modern standard tuning (440 Hz)");
    connect(standardBtn, &QPushButton::clicked, this, [this]() {
        setTuningFrequency(440.0);
    });

    QPushButton* upperBaroqueBtn = new QPushButton("465", this);
    upperBaroqueBtn->setFixedWidth(35);
    upperBaroqueBtn->setToolTip("Tuning (465 Hz)");
    connect(upperBaroqueBtn, &QPushButton::clicked, this, [this]() {
        setTuningFrequency(465.0);
    });
    QPushButton* upperClassicalBtn = new QPushButton("450", this);
    upperClassicalBtn->setFixedWidth(35);
    upperClassicalBtn->setToolTip("Tuning (450 Hz)");
    connect(upperClassicalBtn, &QPushButton::clicked, this, [this]() {
        setTuningFrequency(450.0);
    });
    tuningLayout->addWidget(baroqueBtn);
    tuningLayout->addWidget(classicalBtn);
    tuningLayout->addWidget(standardBtn);
    tuningLayout->addWidget(upperClassicalBtn);
    tuningLayout->addWidget(upperBaroqueBtn);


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
    adsrArea->setMinimumWidth(700);
    mainLayout->addWidget(adsrArea);

    // Применяем начальные настройки
    synth->setVolume(0.5);
    synth->setWaveType(WaveType::Sine); // Синус по умолчанию
    emit tuningChanged(tuningFrequency);
    emit octaveShiftChanged(octaveShift);

    emit requestKeyboardFocus();

    waveEditor->setCurrentWaveType(0); // Начинаем с синусоиды
    waveEditor->show(); // Всегда показываем редактор


/***
 * LFO
 * */
    // Группа для LFO!!!!!!!!!!!
    QGroupBox* lfoGroup = new QGroupBox("LFO Modulation", this);
    lfoGroup->setMinimumWidth(700);
    QHBoxLayout* lfoLayout = new QHBoxLayout(lfoGroup);

    // LFO Rate
    lfoLayout->addWidget(new QLabel("LFO Rate:", this));
    lfoRateSlider = new QSlider(Qt::Horizontal, this);
    lfoRateSlider->setRange(0, 1000); // 0-1000 для логарифмической шкалы
    lfoRateSlider->setValue(732); // 5.0 Hz по умолчанию (логарифмическая позиция)
    lfoRateSlider->setFixedWidth(200);
    lfoRateSlider->setToolTip("LFO frequency (0.000 - 20.000 Hz)");
    connect(lfoRateSlider, &QSlider::valueChanged, this, &MixerPanel::onLFORateChanged);
    lfoLayout->addWidget(lfoRateSlider);

    lfoRateLabel = new QLabel("5.000 Hz", this);
    lfoLayout->addWidget(lfoRateLabel);

    // LFO Depth
    lfoLayout->addWidget(new QLabel("LFO Depth:", this));
    lfoDepthSlider = new QSlider(Qt::Horizontal, this);
    lfoDepthSlider->setRange(0, 100); // 0% to 50%
    lfoDepthSlider->setValue(0); // 0% по умолчанию
    lfoDepthSlider->setFixedWidth(120);
    lfoDepthSlider->setToolTip("LFO modulation depth (0 - 50%)");
    connect(lfoDepthSlider, &QSlider::valueChanged, this, &MixerPanel::onLFODepthChanged);
    lfoLayout->addWidget(lfoDepthSlider);

    lfoDepthLabel = new QLabel("0%", this);
    lfoLayout->addWidget(lfoDepthLabel);

    lfoLayout->addStretch();
    mainLayout->addWidget(lfoGroup);

}
// MixerPanel.cpp
void MixerPanel::onLFORateChanged(int value) {
    // Логарифмическое преобразование: 0-1000 -> 0.001-20.000 Hz
    double normalized = value / 1000.0; // 0.0 - 1.0
    double rate;

    if (value == 0) {
        rate = 0.001; // Минимальное значение
    } else {
        // Экспоненциальная шкала для лучшего контроля низких частот
        rate = 0.001 * std::pow(20000.0, normalized); // 0.001 * (20000^normalized)
    }

    // Ограничиваем диапазон
    rate = std::clamp(rate, 0.001, 20.0);

    // Форматируем строку в зависимости от величины
    QString rateText;
    if (rate < 0.01) {
        rateText = QString("%1 Hz").arg(rate, 0, 'f', 3); // 0.001
    } else if (rate < 0.1) {
        rateText = QString("%1 Hz").arg(rate, 0, 'f', 3); // 0.010
    } else if (rate < 1.0) {
        rateText = QString("%1 Hz").arg(rate, 0, 'f', 3); // 0.100
    } else if (rate < 10.0) {
        rateText = QString("%1 Hz").arg(rate, 0, 'f', 3); // 1.000
    } else {
        rateText = QString("%1 Hz").arg(rate, 0, 'f', 3); // 10.000
    }

    lfoRateLabel->setText(rateText);
    synth->setLFORate(rate);
    emit lfoRateChanged(rate);
    emit requestKeyboardFocus();

    qDebug() << "LFO Rate:" << rate << "Hz (slider value:" << value << ")";
}

void MixerPanel::onLFODepthChanged(int value) {
    double depth = value / 200.0; // Преобразуем в 0.0 - 0.5 (0% - 50%)
    lfoDepthLabel->setText(QString("%1%").arg(value / 2.0, 0, 'f', 1)); // Показываем 0.0-50.0%
    synth->setLFODepth(depth);
    emit lfoDepthChanged(depth);
    emit requestKeyboardFocus();

    qDebug() << "LFO Depth:" << (depth * 100) << "%";
}
/*
Конец LFO
*/


void MixerPanel::onTuningSliderChanged(int value) {
    double frequency = value / 10.0;
    setTuningFrequency(frequency);
}

void MixerPanel::onTuningEditChanged() {
    QString text = tuningEdit->text();

    // Заменяем запятую на точку для корректного преобразования
    text = text.replace(',', '.');

    bool ok;
    double frequency = text.toDouble(&ok);

    if (!ok) {
        // Если преобразование не удалось, используем текущее значение
        frequency = tuningFrequency;
    }

    setTuningFrequency(frequency);
    // После создания всех виджетов установите политику размера

}

void MixerPanel::setTuningFrequency(double frequency) {
    if (qFuzzyCompare(tuningFrequency, frequency)) {
        return;
    }
    // Ограничиваем частоту без вывода ошибок
    if (frequency < 415.0) frequency = 415.0;
    if (frequency > 465.0) frequency = 465.0;

    tuningFrequency = frequency;

    // Обновляем UI
    tuningSlider->setValue(static_cast<int>(frequency * 10));
    tuningEdit->setText(QString::number(frequency, 'f', 1));

    synth->setTuningFrequency(tuningFrequency);

    // Отправляем сигнал (PianoKeyboard будет подключен к этому сигналу)
    emit tuningChanged(tuningFrequency);

    // Возвращаем фокус на клавиатуру
    emit requestKeyboardFocus();

    qDebug() << "Tuning changed to:" << tuningFrequency << "Hz";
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
        } else {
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
        if (loadSynthPreset(fileName)) {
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
    out << Constants::Preset::FILE_TYPE;

    // Записываем версию формата
    out << Constants::Preset::FILE_VERSION;

    // Сохраняем настройки волны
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

    // Сохраняем LFO настройки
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

    // Проверяем заголовок файла
    quint32 magic;
    in >> magic;
    if (magic != Constants::Preset::FILE_TYPE) {
        qDebug() << "Invalid file format - wrong file type";
        file.close();
        return false;
    }

    // Проверяем версию
    quint16 version;
    in >> version;
    if (version != Constants::Preset::FILE_VERSION) {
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

    if (waveType > 4) {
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

    
    waveEditor->setWaveformPoints(wavePoints);
    adsrArea->setAttack(attack);
    adsrArea->setDecay(decay);
    adsrArea->setSustain(sustain);
    adsrArea->setRelease(release);
    waveTypeCombo->setCurrentIndex(waveType);
    volumeSlider->setValue(volume);





    /*
     * LFO начало
     */
    double lfoRate=-1, lfoDepth=-1;
    in >> lfoRate >> lfoDepth;

    // Проверяем валидность LFO значений
    if (lfoRate < 0.001 || lfoRate > 20.0 || lfoDepth < 0.0 || lfoDepth > 0.5) {
        lfoRate=Constants::DEFAULT_LFO_RATE;
        lfoDepth=Constants::DEFAULT_LFO_DEPTH;
    }

    // Применяем LFO настройки
    synth->setLFORate(lfoRate);
    synth->setLFODepth(lfoDepth);
    double normalized = std::log(lfoRate / 0.001) / std::log(20000.0);
    int rateSliderValue = static_cast<int>(normalized * 1000);
    lfoRateSlider->setValue(rateSliderValue);

    // Правильное преобразование для LFO Depth (линейная шкала)
    int depthSliderValue = static_cast<int>(lfoDepth * 200);
    lfoDepthSlider->setValue(depthSliderValue);

    // Обновляем метки
    onLFORateChanged(rateSliderValue);
    onLFODepthChanged(depthSliderValue);

    /*
     * LFO Конец
     */
    file.close();
    return true;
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

    double normalized = value / 100.0;
    // S-образная кривая - медленно начинается, быстро в середине, медленно заканчивается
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
    // C1=0, C2=1, C3=2, C4=3, C5=4, C6=5, C7=6
    // Сдвиг относительно C4: C4=0, C3=-1, C5=+1 и т.д.
    octaveShift = index - 3;
    emit requestKeyboardFocus();
    emit octaveShiftChanged(octaveShift);
    qDebug() << "Octave shift changed to:" << octaveShift << "octaves";
}
