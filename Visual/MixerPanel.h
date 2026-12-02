#ifndef MIXERPANEL_H
#define MIXERPANEL_H

#include <QWidget>
#include <QComboBox>
#include <QSlider>
#include <QLabel>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QByteArray>
#include "SynthEngine.h"
#include "ADSRArea.h"
#include "WaveEditor.h"
#include "Constants.h"

class MixerPanel : public QWidget {
    Q_OBJECT
public:
    explicit MixerPanel(SynthEngine* synthEngine, QWidget* parent = nullptr);

    double getTuningFrequency() const { return tuningFrequency; }
    int getOctaveShift() const { return octaveShift; }

    // Сериализация и путь к локальным пресетам (для облачной синхронизации)
    QByteArray serializePreset() const;
    bool deserializePreset(const QByteArray& data);
    QString getPresetsDirectory() const;

signals:
    void waveformChanged(int type);
    void volumeChanged(double volume);
    void tuningChanged(double frequency);
    void octaveShiftChanged(int shift);
    void requestKeyboardFocus();

    void lfoRateChanged(double rate);
    void lfoDepthChanged(double depth);

private slots:
    void onWaveformChanged(int index);
    void onVolumeChanged(int value);
    void onEnvelopeChanged(double attack, double decay, double sustain, double release);
    void onOctaveShiftChanged(int index);
    void onTuningSliderChanged(int value);
    void onTuningEditChanged();
    void onSavePresetClicked();
    void onLoadPresetClicked();

    void onLFORateChanged(int value);
    void onLFODepthChanged(int value);

private:
    void setupUI();
    void setTuningFrequency(double frequency);
    void ensurePresetsDirectoryExists() const;
    bool saveSynthPreset(const QString& filename);
    bool loadSynthPreset(const QString& filename);

    SynthEngine* synth;
    QComboBox* waveTypeCombo;
    QSlider* volumeSlider;
    QLabel* volumeLabel;
    ADSRArea* adsrArea;

    QComboBox* octaveShiftCombo;
    QSlider* tuningSlider;
    QLineEdit* tuningEdit;
    double tuningFrequency;
    int octaveShift;

    WaveEditor* waveEditor;

    QPushButton* savePresetButton;
    QPushButton* loadPresetButton;

    QSlider* lfoRateSlider;
    QSlider* lfoDepthSlider;
    QLabel* lfoRateLabel;
    QLabel* lfoDepthLabel;
};

#endif // MIXERPANEL_H
