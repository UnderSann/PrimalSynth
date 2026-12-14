#ifndef MULTIVOICEDIALOG_H
#define MULTIVOICEDIALOG_H

#include <QDialog>
#include <QCheckBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QLineEdit>
#include <QSlider>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QKeyEvent>
#include <QEvent>
#include <QVector>
#include "Voice.h"
#include "WaveEditor.h"
#include "ADSRArea.h"

class MultiVoiceDialog : public QDialog {
    Q_OBJECT

public:
    explicit MultiVoiceDialog(const QVector<VoiceLayerConfig>& initialLayers,
                              bool syncWithMain,
                              QWidget* parent = nullptr);

    void syncBaseLayer(const VoiceLayerConfig& baseLayer);

signals:
    void layersChanged(const QVector<VoiceLayerConfig>& layers);
    void syncWithMainChanged(bool enabled);
    void forwardKeyPress(int scancode);
    void forwardKeyRelease(int scancode);

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private slots:
    void onSingleVoiceToggled(bool checked);
    void onHarmonicCountChanged(int count);
    void onRegenerateHarmonicsClicked();
    void onSyncWithMainToggled(bool checked);
    void onAddVoiceClicked();
    void onCloneVoiceClicked();
    void onRemoveVoiceClicked();
    void onVoiceSelected(int row);
    void onVoiceItemChanged(QListWidgetItem* item);

    void onVoiceNameEdited(const QString& text);
    void onLayerEnabledToggled(bool checked);
    void onLayerWaveTypeChanged(int index);
    void onCopyMainWaveClicked();
    void onLayerVolumeChanged(int value);
    void onLayerFreqChanged();
    void onLayerEnvelopeChanged(double attack, double decay, double sustain, double release);
    void onLayerLFORateChanged(int value);
    void onLayerLFODepthChanged(int value);

private:
    void setupUI();
    void generateClassicHarmonics(int count);
    void propagateMainWaveToAll();
    void rebuildList();
    void loadLayerToEditor(int index);
    void updateFreqSummaryLabel();
    void emitLayers();
    bool confirmOverwriteIfEdited(const QString& actionDescription);
    QString makeUniqueName(const QString& baseName) const;
    static QString harmonicLabel(int n);

    QVector<VoiceLayerConfig> m_layers;
    int m_selectedIndex = 0;
    int m_lastHarmonicCount = 8;
    bool m_hasCustomEdits = false;

    // Верхняя панель режима
    QCheckBox* m_singleVoiceCheck;
    QSpinBox* m_harmonicCountSpin;
    QPushButton* m_regenerateButton;
    QCheckBox* m_syncWithMainCheck;

    // Левая колонка: список голосов
    QListWidget* m_voiceList;
    QPushButton* m_addVoiceButton;
    QPushButton* m_cloneVoiceButton;
    QPushButton* m_removeVoiceButton;

    // Правая колонка: редактор выбранного голоса
    QLineEdit* m_voiceNameEdit;
    QCheckBox* m_layerEnabledCheck;
    QComboBox* m_waveTypeCombo;
    QPushButton* m_copyMainWaveButton;
    QSlider* m_volumeSlider;
    QLabel* m_volumeLabel;

    QDoubleSpinBox* m_ratioSpin;
    QSpinBox* m_semitonesSpin;
    QDoubleSpinBox* m_centsSpin;
    QDoubleSpinBox* m_freqOffsetSpin;
    QLabel* m_freqSummaryLabel;

    WaveEditor* m_waveEditor;
    ADSRArea* m_adsrArea;

    QSlider* m_lfoRateSlider;
    QLabel* m_lfoRateLabel;
    QSlider* m_lfoDepthSlider;
    QLabel* m_lfoDepthLabel;
};

#endif // MULTIVOICEDIALOG_H
