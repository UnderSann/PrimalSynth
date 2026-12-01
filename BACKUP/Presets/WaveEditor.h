#ifndef WAVEEDITOR_H
#define WAVEEDITOR_H

#include <QWidget>
#include <QVector>
#include <QPointF>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>

class WaveEditor : public QWidget {
    Q_OBJECT

public:
    explicit WaveEditor(QWidget* parent = nullptr);
    void setCurrentWaveType(int waveType);
    QVector<QPointF> getWaveformPoints() const { return controlPoints; }
    void setWaveformPoints(const QVector<QPointF>& points);
    QVector<float> getWaveform() const { return waveform; }  // ДОБАВЛЕНО
    void setWaveform(const QVector<float>& newWaveform);     // ДОБАВЛЕНО

private slots:
    void onResetClicked();
    void onSavePresetClicked();
    void onLoadPresetClicked();

private:
    void setupControls();
    QRect getDrawArea() const;
    void generateStandardWave(int waveType);
    void updateWaveformFromPoints();
    float interpolateAt(double x);

    // Методы для работы с пресетами
    bool saveWavePreset(const QString& filename);
    bool loadWavePreset(const QString& filename);
    QString getPresetsDirectory() const;
    void ensurePresetsDirectoryExists() const;

    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

    void addControlPoint(const QPoint& pos);
    void moveControlPoint(int index, const QPoint& pos);
    void removeControlPoint(int index);
    int findControlPointNear(const QPoint& pos) const;
    QPointF widgetToWave(const QPoint& pos) const;
    QPoint waveToWidget(const QPointF& point) const;

    QVector<QPointF> controlPoints;
    QVector<QPointF> customWavePoints;
    QVector<float> waveform;

    QGroupBox* controlsGroup;
    QPushButton* resetButton;


    int currentWaveType = 0;
    int selectedPoint = -1;
    bool isDragging = false;
    const int pointRadius = 6;
    const int samplesCount = 512;

signals:
    void waveformChanged(const QVector<float>& waveform);
    void waveTypeChanged(int waveType);
};

#endif // WAVEEDITOR_H
