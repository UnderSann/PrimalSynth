#include "MultiVoiceDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QScrollArea>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QRegularExpression>
#include <QApplication>
#include <QAbstractSpinBox>
#include <cmath>
#include <algorithm>

MultiVoiceDialog::MultiVoiceDialog(const QVector<VoiceLayerConfig>& initialLayers,
                                   bool syncWithMain,
                                   QWidget* parent)
    : QDialog(parent)
    , m_layers(initialLayers)
{
    setWindowTitle("Многоголосый режим и гармоники");
    resize(960, 720);
    setMinimumSize(820, 580);
    setModal(false);

    if (m_layers.isEmpty()) {
        VoiceLayerConfig base;
        base.name = harmonicLabel(1);
        m_layers.append(base);
    }

    setupUI();

    bool isSingle = (m_layers.size() <= 1);
    {
        QSignalBlocker b1(m_singleVoiceCheck);
        QSignalBlocker b2(m_harmonicCountSpin);
        QSignalBlocker b3(m_syncWithMainCheck);
        m_singleVoiceCheck->setChecked(isSingle);
        m_syncWithMainCheck->setChecked(syncWithMain);
        if (!isSingle) {
            m_lastHarmonicCount = m_layers.size();
            m_harmonicCountSpin->setValue(m_layers.size());
        }
    }

    m_harmonicCountSpin->setEnabled(!isSingle);
    m_regenerateButton->setEnabled(!isSingle);

    rebuildList();
    m_voiceList->setCurrentRow(0);
    loadLayerToEditor(0);
}

QString MultiVoiceDialog::harmonicLabel(int n) {
    static const char* notes[] = {
        "C · Основной",
        "C · Октава",
        "G · Квинта",
        "C · 2 окт.",
        "E · Б. терция",
        "G · Квинта",
        "Bb · М. септима",
        "C · 3 окт.",
        "D · Б. секунда",
        "E · Б. терция",
        "F# · Ув. кварта",
        "G · Квинта",
        "Ab · М. секста",
        "Bb · М. септима",
        "B · Б. септима",
        "C · 4 окт."
    };
    if (n >= 1 && n <= 16) {
        return QString("#%1 (%2x · %3)").arg(n).arg(n).arg(notes[n - 1]);
    }
    return QString("Голос #%1").arg(n);
}

QString MultiVoiceDialog::makeUniqueName(const QString& rawBase) const {
    QString base = rawBase.trimmed();
    base.remove(QRegularExpression("\\s*\\((?:копия|\\d+)\\)$"));
    if (base.isEmpty()) {
        base = "Голос";
    }

    auto exists = [this](const QString& candidate) {
        for (const auto& layer : m_layers) {
            if (layer.name.compare(candidate, Qt::CaseInsensitive) == 0) {
                return true;
            }
        }
        return false;
    };

    if (!exists(base)) {
        return base;
    }

    int num = 2;
    while (exists(QString("%1 (%2)").arg(base).arg(num))) {
        num++;
    }
    return QString("%1 (%2)").arg(base).arg(num);
}

bool MultiVoiceDialog::confirmOverwriteIfEdited(const QString& actionDescription) {
    if (!m_hasCustomEdits) {
        return true;
    }

    auto reply = QMessageBox::warning(
        this,
        "Изменение всех голосов",
        QString("Вы внесли изменения в голоса.\n%1 перезапишет текущие настройки всех голосов.\n\nПродолжить?")
            .arg(actionDescription),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
        );
    return (reply == QMessageBox::Yes);
}

void MultiVoiceDialog::setupUI() {
    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->setSpacing(8);

    // 1. Верхняя панель: режим, число гармоник, синхронизация с главной волной
    QGroupBox* modeGroup = new QGroupBox("Режим синтеза", this);
    QHBoxLayout* modeLayout = new QHBoxLayout(modeGroup);

    m_singleVoiceCheck = new QCheckBox("Одноголосый", modeGroup);
    m_singleVoiceCheck->setChecked(true);
    m_singleVoiceCheck->setToolTip("Снимите галочку, чтобы включить многоголосый гармонический режим");
    connect(m_singleVoiceCheck, &QCheckBox::toggled, this, &MultiVoiceDialog::onSingleVoiceToggled);
    modeLayout->addWidget(m_singleVoiceCheck);

    modeLayout->addSpacing(12);
    modeLayout->addWidget(new QLabel("Гармоник (N):", modeGroup));

    m_harmonicCountSpin = new QSpinBox(modeGroup);
    m_harmonicCountSpin->setRange(2, Constants::MAX_HARMONIC_VOICES);
    m_harmonicCountSpin->setValue(m_lastHarmonicCount);
    connect(m_harmonicCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MultiVoiceDialog::onHarmonicCountChanged);
    modeLayout->addWidget(m_harmonicCountSpin);

    m_regenerateButton = new QPushButton("Сбросить в гармоники", modeGroup);
    m_regenerateButton->setToolTip("Пересоздать N классических гармоник на основе базовой волны (#1)");
    connect(m_regenerateButton, &QPushButton::clicked, this, &MultiVoiceDialog::onRegenerateHarmonicsClicked);
    modeLayout->addWidget(m_regenerateButton);

    modeLayout->addSpacing(12);
    m_syncWithMainCheck = new QCheckBox("Синхронизировать с главной", modeGroup);
    m_syncWithMainCheck->setToolTip("Все голоса в реальном времени повторяют форму волны главного звука");
    connect(m_syncWithMainCheck, &QCheckBox::toggled, this, &MultiVoiceDialog::onSyncWithMainToggled);
    modeLayout->addWidget(m_syncWithMainCheck);

    modeLayout->addStretch();
    rootLayout->addWidget(modeGroup);

    // 2. Основная часть: слева список голосов, справа редактор выбранного голоса
    QHBoxLayout* contentLayout = new QHBoxLayout();

    // --- Левая колонка: список голосов ---
    QGroupBox* listGroup = new QGroupBox("Голоса (слои)", this);
    listGroup->setFixedWidth(260);
    QVBoxLayout* listLayout = new QVBoxLayout(listGroup);

    m_voiceList = new QListWidget(listGroup);
    m_voiceList->installEventFilter(this);
    connect(m_voiceList, &QListWidget::currentRowChanged, this, &MultiVoiceDialog::onVoiceSelected);
    connect(m_voiceList, &QListWidget::itemChanged, this, &MultiVoiceDialog::onVoiceItemChanged);
    listLayout->addWidget(m_voiceList);

    QHBoxLayout* listBtnRow1 = new QHBoxLayout();
    m_addVoiceButton = new QPushButton("+ Добавить", listGroup);
    m_cloneVoiceButton = new QPushButton("Клонировать", listGroup);
    m_cloneVoiceButton->setToolTip("Создать точную копию выбранного голоса с уникальным именем");
    connect(m_addVoiceButton, &QPushButton::clicked, this, &MultiVoiceDialog::onAddVoiceClicked);
    connect(m_cloneVoiceButton, &QPushButton::clicked, this, &MultiVoiceDialog::onCloneVoiceClicked);
    listBtnRow1->addWidget(m_addVoiceButton);
    listBtnRow1->addWidget(m_cloneVoiceButton);
    listLayout->addLayout(listBtnRow1);

    m_removeVoiceButton = new QPushButton("Удалить выбранный", listGroup);
    connect(m_removeVoiceButton, &QPushButton::clicked, this, &MultiVoiceDialog::onRemoveVoiceClicked);
    listLayout->addWidget(m_removeVoiceButton);

    contentLayout->addWidget(listGroup);

    // --- Правая колонка: прокручиваемый редактор выбранного голоса ---
    QScrollArea* editorScroll = new QScrollArea(this);
    editorScroll->setWidgetResizable(true);
    editorScroll->setFrameShape(QFrame::NoFrame);

    QWidget* editorContainer = new QWidget(editorScroll);
    QVBoxLayout* editorLayout = new QVBoxLayout(editorContainer);
    editorLayout->setContentsMargins(4, 0, 8, 4);
    editorLayout->setSpacing(8);

    // Основные параметры слоя
    QGroupBox* basicGroup = new QGroupBox("Параметры выбранного голоса", editorContainer);
    QVBoxLayout* basicVLayout = new QVBoxLayout(basicGroup);

    // Строка 1: Вкл + Имя
    QHBoxLayout* nameRow = new QHBoxLayout();
    m_layerEnabledCheck = new QCheckBox("Вкл", basicGroup);
    connect(m_layerEnabledCheck, &QCheckBox::toggled, this, &MultiVoiceDialog::onLayerEnabledToggled);
    nameRow->addWidget(m_layerEnabledCheck);

    nameRow->addSpacing(8);
    nameRow->addWidget(new QLabel("Имя:", basicGroup));
    m_voiceNameEdit = new QLineEdit(basicGroup);
    m_voiceNameEdit->setPlaceholderText("Название голоса...");
    connect(m_voiceNameEdit, &QLineEdit::textEdited, this, &MultiVoiceDialog::onVoiceNameEdited);
    nameRow->addWidget(m_voiceNameEdit, 1);
    basicVLayout->addLayout(nameRow);

    // Строка 2: Волна + Вставить главную + Громкость
    QHBoxLayout* waveRow = new QHBoxLayout();
    waveRow->addWidget(new QLabel("Волна:", basicGroup));

    m_waveTypeCombo = new QComboBox(basicGroup);
    m_waveTypeCombo->addItems({"Sine", "Square", "Saw", "Triangle", "Custom"});
    connect(m_waveTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MultiVoiceDialog::onLayerWaveTypeChanged);
    waveRow->addWidget(m_waveTypeCombo);

    m_copyMainWaveButton = new QPushButton("Вставить главную волну", basicGroup);
    m_copyMainWaveButton->setToolTip("Скопировать форму волны из главного звука (#1) в этот голос");
    connect(m_copyMainWaveButton, &QPushButton::clicked, this, &MultiVoiceDialog::onCopyMainWaveClicked);
    waveRow->addWidget(m_copyMainWaveButton);

    waveRow->addSpacing(8);
    waveRow->addWidget(new QLabel("Громкость:", basicGroup));

    m_volumeSlider = new QSlider(Qt::Horizontal, basicGroup);
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setFixedWidth(110);
    connect(m_volumeSlider, &QSlider::valueChanged, this, &MultiVoiceDialog::onLayerVolumeChanged);
    waveRow->addWidget(m_volumeSlider);

    m_volumeLabel = new QLabel("100%", basicGroup);
    m_volumeLabel->setFixedWidth(38);
    waveRow->addWidget(m_volumeLabel);

    waveRow->addStretch();
    basicVLayout->addLayout(waveRow);
    editorLayout->addWidget(basicGroup);

    // Настройка частоты
    QGroupBox* freqGroup = new QGroupBox("Настройка частоты голоса", editorContainer);
    QVBoxLayout* freqMainLayout = new QVBoxLayout(freqGroup);

    QHBoxLayout* freqRow1 = new QHBoxLayout();
    freqRow1->addWidget(new QLabel("Множитель (x):", freqGroup));
    m_ratioSpin = new QDoubleSpinBox(freqGroup);
    m_ratioSpin->setRange(0.125, 32.0);
    m_ratioSpin->setDecimals(3);
    m_ratioSpin->setSingleStep(0.1);
    m_ratioSpin->setValue(1.0);
    connect(m_ratioSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MultiVoiceDialog::onLayerFreqChanged);
    freqRow1->addWidget(m_ratioSpin);

    freqRow1->addSpacing(10);
    freqRow1->addWidget(new QLabel("Полутона:", freqGroup));
    m_semitonesSpin = new QSpinBox(freqGroup);
    m_semitonesSpin->setRange(-36, 36);
    m_semitonesSpin->setValue(0);
    connect(m_semitonesSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MultiVoiceDialog::onLayerFreqChanged);
    freqRow1->addWidget(m_semitonesSpin);

    freqRow1->addSpacing(10);
    freqRow1->addWidget(new QLabel("Центы:", freqGroup));
    m_centsSpin = new QDoubleSpinBox(freqGroup);
    m_centsSpin->setRange(-100.0, 100.0);
    m_centsSpin->setDecimals(1);
    m_centsSpin->setSingleStep(1.0);
    m_centsSpin->setValue(0.0);
    connect(m_centsSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MultiVoiceDialog::onLayerFreqChanged);
    freqRow1->addWidget(m_centsSpin);

    freqRow1->addStretch();
    freqMainLayout->addLayout(freqRow1);

    QHBoxLayout* freqRow2 = new QHBoxLayout();
    freqRow2->addWidget(new QLabel("Быстро:", freqGroup));
    auto addQuickRatio = [this, freqGroup, freqRow2](const QString& text, double ratio) {
        QPushButton* btn = new QPushButton(text, freqGroup);
        btn->setFixedWidth(44);
        connect(btn, &QPushButton::clicked, this, [this, ratio]() {
            m_ratioSpin->setValue(ratio);
            m_semitonesSpin->setValue(0);
            m_centsSpin->setValue(0.0);
            m_freqOffsetSpin->setValue(0.0);
        });
        freqRow2->addWidget(btn);
    };
    addQuickRatio("0.5x", 0.5);
    addQuickRatio("1x", 1.0);
    addQuickRatio("2x", 2.0);
    addQuickRatio("3x", 3.0);
    addQuickRatio("4x", 4.0);
    addQuickRatio("5x", 5.0);
    addQuickRatio("6x", 6.0);
    addQuickRatio("7x", 7.0);
    freqRow2->addStretch();
    freqMainLayout->addLayout(freqRow2);

    // Строка 3: Линейный сдвиг по частоте в Гц (+ / - Гц)
    QHBoxLayout* freqRow3 = new QHBoxLayout();
    freqRow3->addWidget(new QLabel("Сдвиг (Гц):", freqGroup));

    m_freqOffsetSpin = new QDoubleSpinBox(freqGroup);
    m_freqOffsetSpin->setRange(-5000.0, 5000.0);
    m_freqOffsetSpin->setDecimals(2);
    m_freqOffsetSpin->setSingleStep(1.0);
    m_freqOffsetSpin->setSuffix(" Гц");
    m_freqOffsetSpin->setValue(0.0);
    m_freqOffsetSpin->setFixedWidth(125);
    m_freqOffsetSpin->setToolTip("Линейное отклонение в Герцах (+ или - Гц от частоты нажатой ноты)");
    connect(m_freqOffsetSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &MultiVoiceDialog::onLayerFreqChanged);
    freqRow3->addWidget(m_freqOffsetSpin);

    freqRow3->addSpacing(12);
    m_freqSummaryLabel = new QLabel("Итого: 1.000x", freqGroup);
    m_freqSummaryLabel->setStyleSheet("color: gray; font-style: italic;");
    freqRow3->addWidget(m_freqSummaryLabel);
    freqRow3->addStretch();
    freqMainLayout->addLayout(freqRow3);

    editorLayout->addWidget(freqGroup);

    // Редактор волны
    m_waveEditor = new WaveEditor(editorContainer);
    m_waveEditor->setMinimumHeight(230);
    m_waveEditor->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(m_waveEditor, &WaveEditor::waveformChanged, this, [this](const QVector<float>& waveform) {
        if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) return;
        m_layers[m_selectedIndex].customWaveform = waveform;
        m_layers[m_selectedIndex].customWavePoints = m_waveEditor->getWaveformPoints();
        m_hasCustomEdits = true;
        if (m_layers[m_selectedIndex].waveType == WaveType::Custom) {
            if (m_selectedIndex == 0 && m_syncWithMainCheck->isChecked()) {
                propagateMainWaveToAll();
            }
            emitLayers();
        }
    });
    connect(m_waveEditor, &WaveEditor::waveTypeChanged, this, [this](int waveType) {
        if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) return;
        if (waveType == 4 && m_waveTypeCombo->currentIndex() != 4) {
            QSignalBlocker b(m_waveTypeCombo);
            m_waveTypeCombo->setCurrentIndex(4);
            m_layers[m_selectedIndex].waveType = WaveType::Custom;
            m_layers[m_selectedIndex].customWaveform = m_waveEditor->getWaveform();
            m_layers[m_selectedIndex].customWavePoints = m_waveEditor->getWaveformPoints();
            m_hasCustomEdits = true;
            if (m_selectedIndex == 0 && m_syncWithMainCheck->isChecked()) {
                propagateMainWaveToAll();
            }
            emitLayers();
        }
    });
    editorLayout->addWidget(m_waveEditor);

    // ADSR
    m_adsrArea = new ADSRArea(editorContainer);
    m_adsrArea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    connect(m_adsrArea, &ADSRArea::envelopeChanged, this, &MultiVoiceDialog::onLayerEnvelopeChanged);
    editorLayout->addWidget(m_adsrArea);

    // LFO
    QGroupBox* lfoGroup = new QGroupBox("LFO выбранного голоса", editorContainer);
    QHBoxLayout* lfoLayout = new QHBoxLayout(lfoGroup);

    lfoLayout->addWidget(new QLabel("LFO Rate:", lfoGroup));
    m_lfoRateSlider = new QSlider(Qt::Horizontal, lfoGroup);
    m_lfoRateSlider->setRange(0, 1000);
    m_lfoRateSlider->setFixedWidth(150);
    connect(m_lfoRateSlider, &QSlider::valueChanged, this, &MultiVoiceDialog::onLayerLFORateChanged);
    lfoLayout->addWidget(m_lfoRateSlider);

    m_lfoRateLabel = new QLabel("5.000 Hz", lfoGroup);
    m_lfoRateLabel->setFixedWidth(65);
    lfoLayout->addWidget(m_lfoRateLabel);

    lfoLayout->addWidget(new QLabel("LFO Depth:", lfoGroup));
    m_lfoDepthSlider = new QSlider(Qt::Horizontal, lfoGroup);
    m_lfoDepthSlider->setRange(0, 100);
    m_lfoDepthSlider->setFixedWidth(110);
    connect(m_lfoDepthSlider, &QSlider::valueChanged, this, &MultiVoiceDialog::onLayerLFODepthChanged);
    lfoLayout->addWidget(m_lfoDepthSlider);

    m_lfoDepthLabel = new QLabel("0.0%", lfoGroup);
    m_lfoDepthLabel->setFixedWidth(45);
    lfoLayout->addWidget(m_lfoDepthLabel);

    lfoLayout->addStretch();
    editorLayout->addWidget(lfoGroup);
    editorLayout->addStretch();

    editorScroll->setWidget(editorContainer);
    contentLayout->addWidget(editorScroll, 1);

    rootLayout->addLayout(contentLayout, 1);

    // Отключаем срабатывание кнопок по Enter во всём окне
    for (QPushButton* btn : findChildren<QPushButton*>()) {
        btn->setAutoDefault(false);
        btn->setDefault(false);
    }
}

void MultiVoiceDialog::propagateMainWaveToAll() {
    if (m_layers.size() <= 1) return;
    for (int i = 1; i < m_layers.size(); ++i) {
        m_layers[i].waveType = m_layers[0].waveType;
        m_layers[i].customWaveform = m_layers[0].customWaveform;
        m_layers[i].customWavePoints = m_layers[0].customWavePoints;
    }
}

void MultiVoiceDialog::syncBaseLayer(const VoiceLayerConfig& baseLayer) {
    if (m_layers.isEmpty()) return;
    m_layers[0].waveType = baseLayer.waveType;
    m_layers[0].customWaveform = baseLayer.customWaveform;
    m_layers[0].customWavePoints = baseLayer.customWavePoints;
    m_layers[0].attackMs = baseLayer.attackMs;
    m_layers[0].decayMs = baseLayer.decayMs;
    m_layers[0].sustain = baseLayer.sustain;
    m_layers[0].releaseMs = baseLayer.releaseMs;
    m_layers[0].lfoRate = baseLayer.lfoRate;
    m_layers[0].lfoDepth = baseLayer.lfoDepth;

    if (m_syncWithMainCheck->isChecked()) {
        propagateMainWaveToAll();
        loadLayerToEditor(m_selectedIndex);
    } else if (m_selectedIndex == 0) {
        loadLayerToEditor(0);
    }
}

void MultiVoiceDialog::generateClassicHarmonics(int count) {
    count = std::clamp(count, 1, Constants::MAX_HARMONIC_VOICES);
    VoiceLayerConfig base = m_layers.isEmpty() ? VoiceLayerConfig{} : m_layers[0];
    base.enabled = true;
    base.freqRatio = 1.0;
    base.semitones = 0;
    base.cents = 0.0;
    base.freqOffsetHz = 0.0;
    base.volume = 1.0;
    base.name = harmonicLabel(1);

    m_layers.clear();
    m_layers.append(base);

    for (int n = 2; n <= count; ++n) {
        VoiceLayerConfig h = base;
        h.name = harmonicLabel(n);
        h.freqRatio = static_cast<double>(n);
        h.volume = 1.0 / static_cast<double>(n);
        h.semitones = 0;
        h.cents = 0.0;
        h.freqOffsetHz = 0.0;
        h.enabled = true;
        m_layers.append(h);
    }

    m_hasCustomEdits = false;
    m_lastHarmonicCount = m_layers.size();

    rebuildList();
    m_selectedIndex = std::clamp(m_selectedIndex, 0, static_cast<int>(m_layers.size()) - 1);
    m_voiceList->setCurrentRow(m_selectedIndex);
    loadLayerToEditor(m_selectedIndex);
    emitLayers();
}

void MultiVoiceDialog::rebuildList() {
    QSignalBlocker b(m_voiceList);
    int prevRow = m_selectedIndex;
    m_voiceList->clear();

    for (int i = 0; i < m_layers.size(); ++i) {
        const VoiceLayerConfig& cfg = m_layers[i];
        QString text = QString("%1  (%2%)")
                           .arg(cfg.name)
                           .arg(static_cast<int>(std::round(cfg.volume * 100.0)));
        QListWidgetItem* item = new QListWidgetItem(text, m_voiceList);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(cfg.enabled ? Qt::Checked : Qt::Unchecked);
    }

    if (prevRow >= 0 && prevRow < m_voiceList->count()) {
        m_voiceList->setCurrentRow(prevRow);
    }

    bool canAddMore = m_layers.size() < Constants::MAX_HARMONIC_VOICES;
    bool multi = !m_singleVoiceCheck->isChecked();
    m_addVoiceButton->setEnabled(multi && canAddMore);
    m_cloneVoiceButton->setEnabled(canAddMore && !m_layers.isEmpty());
    m_removeVoiceButton->setEnabled(multi && m_layers.size() > 1);
}

void MultiVoiceDialog::loadLayerToEditor(int index) {
    if (index < 0 || index >= m_layers.size()) return;
    const VoiceLayerConfig& cfg = m_layers[index];

    m_copyMainWaveButton->setEnabled(index > 0);

    {
        QSignalBlocker b0(m_voiceNameEdit);
        QSignalBlocker b1(m_layerEnabledCheck);
        QSignalBlocker b2(m_waveTypeCombo);
        QSignalBlocker b3(m_volumeSlider);
        QSignalBlocker b4(m_ratioSpin);
        QSignalBlocker b5(m_semitonesSpin);
        QSignalBlocker b6(m_centsSpin);
        QSignalBlocker b7(m_waveEditor);
        QSignalBlocker b8(m_adsrArea);
        QSignalBlocker b9(m_lfoRateSlider);
        QSignalBlocker b10(m_lfoDepthSlider);
        QSignalBlocker b11(m_freqOffsetSpin);

        m_voiceNameEdit->setText(cfg.name);
        m_layerEnabledCheck->setChecked(cfg.enabled);
        m_waveTypeCombo->setCurrentIndex(static_cast<int>(cfg.waveType));

        int volPct = static_cast<int>(std::round(cfg.volume * 100.0));
        m_volumeSlider->setValue(volPct);
        m_volumeLabel->setText(QString("%1%").arg(volPct));

        m_ratioSpin->setValue(cfg.freqRatio);
        m_semitonesSpin->setValue(cfg.semitones);
        m_centsSpin->setValue(cfg.cents);
        m_freqOffsetSpin->setValue(cfg.freqOffsetHz);

        if (cfg.waveType == WaveType::Custom && cfg.customWavePoints.size() >= 2) {
            m_waveEditor->setWaveformPoints(cfg.customWavePoints);
        } else {
            m_waveEditor->setCurrentWaveType(static_cast<int>(cfg.waveType));
            if (cfg.waveType == WaveType::Custom && !cfg.customWaveform.isEmpty()) {
                m_waveEditor->setWaveform(cfg.customWaveform);
            }
        }

        m_adsrArea->setAttack(cfg.attackMs);
        m_adsrArea->setDecay(cfg.decayMs);
        m_adsrArea->setSustain(cfg.sustain);
        m_adsrArea->setRelease(cfg.releaseMs);

        double clampedRate = std::clamp(cfg.lfoRate, 0.001, Constants::MAX_LFO_RATE);
        double normRate = std::log(clampedRate / 0.001) / std::log(20000.0);
        int rateVal = std::clamp(static_cast<int>(normRate * 1000.0), 0, 1000);
        m_lfoRateSlider->setValue(rateVal);
        m_lfoRateLabel->setText(QString("%1 Hz").arg(clampedRate, 0, 'f', 3));

        int depthVal = std::clamp(static_cast<int>(std::round(cfg.lfoDepth * 200.0)), 0, 100);
        m_lfoDepthSlider->setValue(depthVal);
        m_lfoDepthLabel->setText(QString("%1%").arg(depthVal / 2.0, 0, 'f', 1));
    }

    updateFreqSummaryLabel();
}

void MultiVoiceDialog::updateFreqSummaryLabel() {
    if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) return;
    const VoiceLayerConfig& cfg = m_layers[m_selectedIndex];
    double mult = cfg.computedFreqMultiplier();
    double totalSemitones = 12.0 * std::log2(std::max(0.001, mult));

    QString summary = QString("Итого: %1x (%2%3 пт)")
                          .arg(mult, 0, 'f', 3)
                          .arg(totalSemitones >= 0.0 ? "+" : "")
                          .arg(totalSemitones, 0, 'f', 2);

    if (std::abs(cfg.freqOffsetHz) > 0.001) {
        summary += QString(" %1 %2 Гц")
                       .arg(cfg.freqOffsetHz >= 0.0 ? "+" : "-")
                       .arg(std::abs(cfg.freqOffsetHz), 0, 'f', 2);
    }
    m_freqSummaryLabel->setText(summary);
}

void MultiVoiceDialog::emitLayers() {
    emit layersChanged(m_layers);
}

void MultiVoiceDialog::onSingleVoiceToggled(bool checked) {
    if (checked) {
        if (m_layers.size() > 1 && !confirmOverwriteIfEdited("Переключение в одноголосый режим")) {
            QSignalBlocker b(m_singleVoiceCheck);
            m_singleVoiceCheck->setChecked(false);
            return;
        }
        m_harmonicCountSpin->setEnabled(false);
        m_regenerateButton->setEnabled(false);

        if (m_layers.size() > 1) {
            m_lastHarmonicCount = m_layers.size();
            m_layers.resize(1);
            m_layers[0].enabled = true;
            m_selectedIndex = 0;
            m_hasCustomEdits = false;
            rebuildList();
            m_voiceList->setCurrentRow(0);
            loadLayerToEditor(0);
            emitLayers();
        }
    } else {
        m_harmonicCountSpin->setEnabled(true);
        m_regenerateButton->setEnabled(true);
        int count = std::clamp(m_harmonicCountSpin->value(), 2, Constants::MAX_HARMONIC_VOICES);
        generateClassicHarmonics(count);
    }
}

void MultiVoiceDialog::onHarmonicCountChanged(int count) {
    if (m_singleVoiceCheck->isChecked()) {
        m_lastHarmonicCount = count;
        return;
    }

    if (!confirmOverwriteIfEdited("Изменение количества гармоник")) {
        QSignalBlocker b(m_harmonicCountSpin);
        m_harmonicCountSpin->setValue(m_lastHarmonicCount);
        return;
    }

    m_lastHarmonicCount = count;
    generateClassicHarmonics(count);
}

void MultiVoiceDialog::onRegenerateHarmonicsClicked() {
    if (m_singleVoiceCheck->isChecked()) return;

    if (!confirmOverwriteIfEdited("Сброс в классические гармоники")) {
        return;
    }
    generateClassicHarmonics(m_harmonicCountSpin->value());
}

void MultiVoiceDialog::onSyncWithMainToggled(bool checked) {
    if (checked && m_layers.size() > 1) {
        propagateMainWaveToAll();
        loadLayerToEditor(m_selectedIndex);
        emitLayers();
    }
    emit syncWithMainChanged(checked);
}

void MultiVoiceDialog::onAddVoiceClicked() {
    if (m_layers.size() >= Constants::MAX_HARMONIC_VOICES) return;

    int nextNum = m_layers.size() + 1;
    VoiceLayerConfig newLayer = m_layers[0];
    newLayer.name = makeUniqueName(QString("Голос #%1").arg(nextNum));
    newLayer.freqRatio = static_cast<double>(nextNum);
    newLayer.volume = std::max(0.1, 1.0 / static_cast<double>(nextNum));
    newLayer.semitones = 0;
    newLayer.cents = 0.0;
    newLayer.freqOffsetHz = 0.0;
    newLayer.enabled = true;

    m_layers.append(newLayer);
    m_selectedIndex = m_layers.size() - 1;
    m_hasCustomEdits = true;
    m_lastHarmonicCount = m_layers.size();

    {
        QSignalBlocker b(m_harmonicCountSpin);
        m_harmonicCountSpin->setValue(m_layers.size());
    }

    rebuildList();
    m_voiceList->setCurrentRow(m_selectedIndex);
    loadLayerToEditor(m_selectedIndex);
    emitLayers();
}

void MultiVoiceDialog::onCloneVoiceClicked() {
    if (m_layers.size() >= Constants::MAX_HARMONIC_VOICES ||
        m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) {
        return;
    }

    VoiceLayerConfig cloned = m_layers[m_selectedIndex];
    cloned.name = makeUniqueName(cloned.name);

    int insertPos = m_selectedIndex + 1;
    m_layers.insert(insertPos, cloned);
    m_selectedIndex = insertPos;
    m_hasCustomEdits = true;
    m_lastHarmonicCount = m_layers.size();

    if (m_singleVoiceCheck->isChecked()) {
        QSignalBlocker b(m_singleVoiceCheck);
        m_singleVoiceCheck->setChecked(false);
        m_harmonicCountSpin->setEnabled(true);
        m_regenerateButton->setEnabled(true);
    }

    {
        QSignalBlocker b(m_harmonicCountSpin);
        m_harmonicCountSpin->setValue(m_layers.size());
    }

    rebuildList();
    m_voiceList->setCurrentRow(m_selectedIndex);
    loadLayerToEditor(m_selectedIndex);
    emitLayers();
}

void MultiVoiceDialog::onRemoveVoiceClicked() {
    if (m_layers.size() <= 1 || m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) return;

    m_layers.removeAt(m_selectedIndex);
    m_selectedIndex = std::clamp(m_selectedIndex, 0, static_cast<int>(m_layers.size()) - 1);
    m_hasCustomEdits = true;
    m_lastHarmonicCount = m_layers.size();

    if (m_layers.size() == 1) {
        QSignalBlocker b(m_singleVoiceCheck);
        m_singleVoiceCheck->setChecked(true);
        m_harmonicCountSpin->setEnabled(false);
        m_regenerateButton->setEnabled(false);
    } else {
        QSignalBlocker b(m_harmonicCountSpin);
        m_harmonicCountSpin->setValue(m_layers.size());
    }

    rebuildList();
    m_voiceList->setCurrentRow(m_selectedIndex);
    loadLayerToEditor(m_selectedIndex);
    emitLayers();
}

void MultiVoiceDialog::onVoiceSelected(int row) {
    if (row < 0 || row >= m_layers.size()) return;
    m_selectedIndex = row;
    loadLayerToEditor(row);
}

void MultiVoiceDialog::onVoiceItemChanged(QListWidgetItem* item) {
    int row = m_voiceList->row(item);
    if (row < 0 || row >= m_layers.size()) return;

    bool checked = (item->checkState() == Qt::Checked);
    if (m_layers[row].enabled == checked) return;

    m_layers[row].enabled = checked;
    m_hasCustomEdits = true;

    if (row == m_selectedIndex) {
        QSignalBlocker b(m_layerEnabledCheck);
        m_layerEnabledCheck->setChecked(checked);
    }
    emitLayers();
}

void MultiVoiceDialog::onVoiceNameEdited(const QString& text) {
    if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) return;
    QString trimmed = text.trimmed();
    m_layers[m_selectedIndex].name = trimmed.isEmpty() ? QString("Голос #%1").arg(m_selectedIndex + 1) : trimmed;
    m_hasCustomEdits = true;
    rebuildList();
    emitLayers();
}

void MultiVoiceDialog::onLayerEnabledToggled(bool checked) {
    if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) return;
    m_layers[m_selectedIndex].enabled = checked;
    m_hasCustomEdits = true;

    if (QListWidgetItem* item = m_voiceList->item(m_selectedIndex)) {
        QSignalBlocker b(m_voiceList);
        item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    }
    emitLayers();
}

void MultiVoiceDialog::onLayerWaveTypeChanged(int index) {
    if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) return;
    m_layers[m_selectedIndex].waveType = static_cast<WaveType>(index);
    {
        QSignalBlocker b(m_waveEditor);
        m_waveEditor->setCurrentWaveType(index);
    }
    if (index == 4) {
        m_layers[m_selectedIndex].customWaveform = m_waveEditor->getWaveform();
        m_layers[m_selectedIndex].customWavePoints = m_waveEditor->getWaveformPoints();
    } else {
        m_layers[m_selectedIndex].customWaveform.clear();
        m_layers[m_selectedIndex].customWavePoints.clear();
    }
    m_hasCustomEdits = true;

    if (m_selectedIndex == 0 && m_syncWithMainCheck->isChecked()) {
        propagateMainWaveToAll();
    }
    emitLayers();
}

void MultiVoiceDialog::onCopyMainWaveClicked() {
    if (m_selectedIndex <= 0 || m_selectedIndex >= m_layers.size()) return;

    m_layers[m_selectedIndex].waveType = m_layers[0].waveType;
    m_layers[m_selectedIndex].customWaveform = m_layers[0].customWaveform;
    m_layers[m_selectedIndex].customWavePoints = m_layers[0].customWavePoints;
    m_hasCustomEdits = true;

    loadLayerToEditor(m_selectedIndex);
    emitLayers();
}

void MultiVoiceDialog::onLayerVolumeChanged(int value) {
    if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) return;
    m_volumeLabel->setText(QString("%1%").arg(value));
    m_layers[m_selectedIndex].volume = value / 100.0;
    m_hasCustomEdits = true;
    rebuildList();
    emitLayers();
}

void MultiVoiceDialog::onLayerFreqChanged() {
    if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) return;
    m_layers[m_selectedIndex].freqRatio = m_ratioSpin->value();
    m_layers[m_selectedIndex].semitones = m_semitonesSpin->value();
    m_layers[m_selectedIndex].cents = m_centsSpin->value();
    m_layers[m_selectedIndex].freqOffsetHz = m_freqOffsetSpin->value();
    m_hasCustomEdits = true;
    updateFreqSummaryLabel();
    emitLayers();
}

void MultiVoiceDialog::onLayerEnvelopeChanged(double attack, double decay, double sustain, double release) {
    if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) return;
    m_layers[m_selectedIndex].attackMs = attack;
    m_layers[m_selectedIndex].decayMs = decay;
    m_layers[m_selectedIndex].sustain = sustain;
    m_layers[m_selectedIndex].releaseMs = release;
    m_hasCustomEdits = true;
    emitLayers();
}

void MultiVoiceDialog::onLayerLFORateChanged(int value) {
    if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) return;
    double normalized = value / 1000.0;
    double rate = (value == 0) ? 0.001 : 0.001 * std::pow(20000.0, normalized);
    rate = std::clamp(rate, 0.001, Constants::MAX_LFO_RATE);
    m_lfoRateLabel->setText(QString("%1 Hz").arg(rate, 0, 'f', 3));
    m_layers[m_selectedIndex].lfoRate = rate;
    m_hasCustomEdits = true;
    emitLayers();
}

void MultiVoiceDialog::onLayerLFODepthChanged(int value) {
    if (m_selectedIndex < 0 || m_selectedIndex >= m_layers.size()) return;
    double depth = value / 200.0;
    m_lfoDepthLabel->setText(QString("%1%").arg(value / 2.0, 0, 'f', 1));
    m_layers[m_selectedIndex].lfoDepth = depth;
    m_hasCustomEdits = true;
    emitLayers();
}

bool MultiVoiceDialog::eventFilter(QObject* obj, QEvent* event) {
    if (obj == m_voiceList && (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease)) {
        QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
        int key = keyEvent->key();
        if (key == Qt::Key_Up || key == Qt::Key_Down || key == Qt::Key_Escape) {
            return QDialog::eventFilter(obj, event);
        }
        if (!keyEvent->isAutoRepeat()) {
            if (event->type() == QEvent::KeyPress) {
                emit forwardKeyPress(keyEvent->nativeScanCode());
            } else {
                emit forwardKeyRelease(keyEvent->nativeScanCode());
            }
        }
        return true;
    }
    return QDialog::eventFilter(obj, event);
}

void MultiVoiceDialog::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        event->accept();
        return;
    }
    QWidget* focused = QApplication::focusWidget();
    if (qobject_cast<QLineEdit*>(focused) || qobject_cast<QAbstractSpinBox*>(focused) ||
        event->key() == Qt::Key_Escape) {
        QDialog::keyPressEvent(event);
        return;
    }
    if (!event->isAutoRepeat()) {
        emit forwardKeyPress(event->nativeScanCode());
    }
    event->accept();
}

void MultiVoiceDialog::keyReleaseEvent(QKeyEvent* event) {
    QWidget* focused = QApplication::focusWidget();
    if (qobject_cast<QLineEdit*>(focused) || qobject_cast<QAbstractSpinBox*>(focused) ||
        event->key() == Qt::Key_Escape) {
        QDialog::keyReleaseEvent(event);
        return;
    }
    if (!event->isAutoRepeat()) {
        emit forwardKeyRelease(event->nativeScanCode());
    }
    event->accept();
}
