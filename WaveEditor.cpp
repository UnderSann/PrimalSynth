#include "WaveEditor.h"
#include <QPainter>
#include <QMouseEvent>
#include <QPainterPath>
#include <algorithm>
#include <cmath>
#include <QDebug>
#include <QDataStream>
#include <QApplication>

WaveEditor::WaveEditor(QWidget* parent) : QWidget(parent) {
    setMinimumSize(500, 300);
    setFocusPolicy(Qt::StrongFocus);

    setupControls();

    // Инициализируем все типы волн
    generateStandardWave(0); // Начинаем с синуса
    customWavePoints = controlPoints; // Сохраняем начальную кастомную волну
}

void WaveEditor::setupControls() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // Основная область рисования
    mainLayout->addStretch();

    // Группа управления
    controlsGroup = new QGroupBox("Wave Controls", this);
    QHBoxLayout* controlsLayout = new QHBoxLayout(controlsGroup);

    // Кнопка сброса
    resetButton = new QPushButton("Reset to Default", this);
    resetButton->setAutoDefault(false);
    resetButton->setDefault(false);
    resetButton->setToolTip("Reset current wave to default shape");
    connect(resetButton, &QPushButton::clicked, this, &WaveEditor::onResetClicked);
    controlsLayout->addWidget(resetButton);

    controlsLayout->addStretch();

    mainLayout->addWidget(controlsGroup);
}

void WaveEditor::setWaveformPoints(const QVector<QPointF>& points) {
    if (points.size() < 2) {
        qDebug() << "Invalid points count for waveform";
        return;
    }

    // Проверяем валидность точек
    for (const QPointF& point : points) {
        if (point.x() < 0.0 || point.x() > 1.0 || point.y() < -1.0 || point.y() > 1.0) {
            qDebug() << "Invalid point in waveform:" << point;
            return;
        }
    }

    controlPoints = points;
    customWavePoints = points;

    // Переключаемся на Custom режим
    if (currentWaveType != 4) {
        currentWaveType = 4;
        emit waveTypeChanged(4);
    }

    updateWaveformFromPoints();
    update();
}

void WaveEditor::setWaveform(const QVector<float>& newWaveform) {
    waveform = newWaveform;
    update();
}

QRect WaveEditor::getDrawArea() const {
    int drawHeight = height() - controlsGroup->height() - 20;
    if (drawHeight < 100) drawHeight = 100;
    return QRect(0, 0, width(), drawHeight);
}

void WaveEditor::setCurrentWaveType(int waveType) {
    if (currentWaveType == 4 && waveType != 4) {
        customWavePoints = controlPoints;
    }

    currentWaveType = waveType;

    if (waveType == 4) {
        controlPoints = customWavePoints;
    } else {
        generateStandardWave(waveType);
    }

    updateWaveformFromPoints();
    update();
}

void WaveEditor::generateStandardWave(int waveType) {
    controlPoints.clear();

    switch (waveType) {
    case 0: // Sine
        for (int i = 0; i <= 64; i++) {
            double x = i / 64.0;
            double y = std::sin(2 * M_PI * x);
            controlPoints << QPointF(x, y);
        }
        break;
    case 1: // Square
        controlPoints << QPointF(0.0, 0.8)
                      << QPointF(0.49, 0.8)
                      << QPointF(0.5, -0.8)
                      << QPointF(1.0, -0.8);
        break;
    case 2: // Saw
        controlPoints << QPointF(0.0, -0.8)
                      << QPointF(0.999, 0.8)
                      << QPointF(1.0, -0.8);
        break;
    case 3: // Triangle
        controlPoints << QPointF(0.0, 0.0)
                      << QPointF(0.25, 0.9)
                      << QPointF(0.75, -0.9)
                      << QPointF(1.0, 0.0);
        break;
    case 4: // Custom - стандартная синусоида
        controlPoints << QPointF(0.0, 0.0)
                      << QPointF(0.25, 1.0)
                      << QPointF(0.5, 0.0)
                      << QPointF(0.75, -1.0)
                      << QPointF(1.0, 0.0);
        break;
    }
}

void WaveEditor::onResetClicked() {
    generateStandardWave(currentWaveType);

    if (currentWaveType == 4) {
        customWavePoints = controlPoints;
    }

    updateWaveformFromPoints();
    emit waveformChanged(waveform);
    update();
}

void WaveEditor::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QRect drawArea = getDrawArea();

    painter.fillRect(drawArea, QColor(25, 25, 35));

    painter.setPen(QPen(QColor(50, 50, 60), 1));
    int centerY = drawArea.center().y();

    for (int i = 0; i <= 4; i++) {
        int y = drawArea.top() + drawArea.height() * i / 4;
        painter.drawLine(drawArea.left(), y, drawArea.right(), y);
    }

    for (int i = 0; i <= 8; i++) {
        int x = drawArea.left() + drawArea.width() * i / 8;
        painter.drawLine(x, drawArea.top(), x, drawArea.bottom());
    }

    painter.setPen(QPen(QColor(80, 80, 100), 2));
    painter.drawLine(drawArea.left(), centerY, drawArea.right(), centerY);

    if (!waveform.isEmpty()) {
        QColor waveColor = (currentWaveType == 4) ?
                               QColor(200, 100, 255) :
                               QColor(0, 200, 255);

        painter.setPen(QPen(waveColor, 3));

        QPainterPath path;
        QPointF firstPoint(0.0, waveform[0]);
        QPoint startPos = waveToWidget(firstPoint);
        path.moveTo(startPos);

        for (int i = 1; i < waveform.size(); i++) {
            QPointF wavePoint(double(i) / (waveform.size() - 1), waveform[i]);
            QPoint widgetPos = waveToWidget(wavePoint);
            path.lineTo(widgetPos);
        }

        painter.drawPath(path);
    }

    if (currentWaveType == 4) {
        painter.setPen(QPen(Qt::white, 2));

        for (int i = 0; i < controlPoints.size(); i++) {
            const QPointF& point = controlPoints[i];
            QPoint widgetPos = waveToWidget(point);

            if (i == 0 || i == controlPoints.size() - 1) {
                painter.setBrush(QColor(100, 200, 100));
            } else {
                painter.setBrush(QColor(255, 100, 100));
            }

            painter.drawEllipse(widgetPos, pointRadius, pointRadius);
        }

        if (selectedPoint >= 0 && selectedPoint < controlPoints.size()) {
            painter.setBrush(QColor(255, 200, 50));
            QPoint widgetPos = waveToWidget(controlPoints[selectedPoint]);
            painter.drawEllipse(widgetPos, pointRadius + 2, pointRadius + 2);
        }
    }

    QString waveNames[] = {"Sine", "Square", "Saw", "Triangle", "Custom"};
    painter.setPen(Qt::white);
    QFont font = painter.font();
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(10, 20, QString("Wave: %1").arg(waveNames[currentWaveType]));

    painter.setPen(QColor(150, 150, 150));
    font.setBold(false);
    font.setPointSize(8);
    painter.setFont(font);
    painter.drawText(10, drawArea.bottom() - 10,
                     QString("Points: %1, Samples: %2").arg(controlPoints.size()).arg(waveform.size()));
}

void WaveEditor::mousePressEvent(QMouseEvent* event) {
    QRect drawArea = getDrawArea();

    if (!drawArea.contains(event->pos())) {
        QWidget::mousePressEvent(event);
        return;
    }

    if (event->button() == Qt::LeftButton && currentWaveType != 4) {
        customWavePoints = controlPoints;
        currentWaveType = 4;
        emit waveTypeChanged(4);
        update();
        return;
    }

    if (currentWaveType == 4) {
        if (event->button() == Qt::LeftButton) {
            int pointIndex = findControlPointNear(event->pos());

            if (pointIndex >= 0) {
                selectedPoint = pointIndex;
                isDragging = true;
            } else {
                addControlPoint(event->pos());
            }

            update();
        } else if (event->button() == Qt::RightButton) {
            int pointIndex = findControlPointNear(event->pos());
            if (pointIndex >= 0 && controlPoints.size() > 2) {
                if (pointIndex != 0 && pointIndex != controlPoints.size() - 1) {
                    removeControlPoint(pointIndex);
                    update();
                }
            }
        }
    }
}

void WaveEditor::mouseMoveEvent(QMouseEvent* event) {
    if (isDragging && selectedPoint >= 0 && currentWaveType == 4) {
        QRect drawArea = getDrawArea();
        if (drawArea.contains(event->pos())) {
            moveControlPoint(selectedPoint, event->pos());
            update();
        }
    }
}

void WaveEditor::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        isDragging = false;
    }
}

void WaveEditor::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    update();
}

void WaveEditor::updateWaveformFromPoints() {
    waveform.resize(samplesCount);

    for (int i = 0; i < samplesCount; i++) {
        double x = double(i) / (samplesCount - 1);
        waveform[i] = 0.0;

        for (int j = 0; j < controlPoints.size() - 1; j++) {
            double x1 = controlPoints[j].x();
            double x2 = controlPoints[j + 1].x();

            if (qFuzzyCompare(x1, x2)) {
                if (qFuzzyCompare(x, x1)) {
                    waveform[i] = controlPoints[j + 1].y();
                    break;
                }
            } else if (x >= x1 && x <= x2) {
                double t = (x - x1) / (x2 - x1);
                waveform[i] = controlPoints[j].y() + t * (controlPoints[j + 1].y() - controlPoints[j].y());
                break;
            }
        }
    }

    emit waveformChanged(waveform);
    update();
}

void WaveEditor::addControlPoint(const QPoint& pos) {
    QPointF wavePoint = widgetToWave(pos);

    QVector<QPointF>::iterator it = controlPoints.begin();
    while (it != controlPoints.end() && it->x() < wavePoint.x()) {
        it++;
    }

    int pointsAtSameX = 0;
    for (QPointF point : controlPoints) {
        if (qFuzzyCompare(point.x(), wavePoint.x())) {
            pointsAtSameX++;
        }
    }

    if (pointsAtSameX >= 2) {
        return;
    }

    controlPoints.insert(it, wavePoint);
    updateWaveformFromPoints();
}

void WaveEditor::moveControlPoint(int index, const QPoint& pos) {
    QPointF newPoint = widgetToWave(pos);

    if (index == 0 || index == controlPoints.size() - 1) {
        newPoint.setX(controlPoints[index].x());
    } else {
        newPoint.setX(std::clamp(newPoint.x(), 0.0, 1.0));

        if (index > 0) {
            newPoint.setX(std::max(newPoint.x(), controlPoints[index - 1].x() + 0.001));
        }
        if (index < controlPoints.size() - 1) {
            newPoint.setX(std::min(newPoint.x(), controlPoints[index + 1].x() - 0.001));
        }

        int pointsAtSameX = 0;
        for (int i = 0; i < controlPoints.size(); i++) {
            if (i != index && qFuzzyCompare(controlPoints[i].x(), newPoint.x())) {
                pointsAtSameX++;
            }
        }

        if (pointsAtSameX >= 2) {
            return;
        }
    }

    newPoint.setY(std::clamp(newPoint.y(), -1.0, 1.0));

    controlPoints[index] = newPoint;
    updateWaveformFromPoints();
}

void WaveEditor::removeControlPoint(int index) {
    if (controlPoints.size() > 2 && index != 0 && index != controlPoints.size() - 1) {
        controlPoints.remove(index);
        updateWaveformFromPoints();
    }
}

int WaveEditor::findControlPointNear(const QPoint& pos) const {
    for (int i = 0; i < controlPoints.size(); i++) {
        QPoint widgetPos = waveToWidget(controlPoints[i]);
        if (QPoint::dotProduct(pos - widgetPos, pos - widgetPos) < pointRadius * pointRadius * 4) {
            return i;
        }
    }
    return -1;
}

QPointF WaveEditor::widgetToWave(const QPoint& pos) const {
    QRect drawArea = getDrawArea();
    if (drawArea.height() < 100) return QPointF(0, 0);

    double x = double(pos.x() - drawArea.left()) / drawArea.width();
    double y = 1.0 - double(pos.y() - drawArea.top()) / drawArea.height() * 2.0;

    return QPointF(
        std::clamp(x, 0.0, 1.0),
        std::clamp(y, -1.0, 1.0)
        );
}

QPoint WaveEditor::waveToWidget(const QPointF& point) const {
    QRect drawArea = getDrawArea();
    if (drawArea.height() < 100) return QPoint(0, 0);

    int x = drawArea.left() + point.x() * drawArea.width();
    int y = drawArea.top() + (1.0 - point.y()) * 0.5 * drawArea.height();

    return QPoint(x, y);
}
