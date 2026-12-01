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
    int drawHeight = height() - controlsGroup->height() - 20; // Высота минус контролы и отступ
    if (drawHeight < 100) drawHeight = 100;
    return QRect(0, 0, width(), drawHeight);
}

void WaveEditor::setCurrentWaveType(int waveType) {
    // Если переключаемся с Custom, сохраняем текущие точки
    if (currentWaveType == 4 && waveType != 4) {
        customWavePoints = controlPoints;
    }

    currentWaveType = waveType;

    // Устанавливаем соответствующие точки для типа волны
    if (waveType == 4) {
        // Custom - восстанавливаем сохраненные точки
        controlPoints = customWavePoints;
    } else {
        // Стандартные волны - генерируем точки
        generateStandardWave(waveType);
    }

    // обновляем waveform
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
  //  qDebug() << "Reset clicked. Current wave type:" << currentWaveType;

    // Генерируем стандартную волну для текущего типа
    generateStandardWave(currentWaveType);

    // Если это Custom, обновляем сохраненные точки
    if (currentWaveType == 4) {
        customWavePoints = controlPoints;
        //qDebug() << "Custom wave reset. Points count:" << customWavePoints.size();
    }

    updateWaveformFromPoints();
    emit waveformChanged(waveform);
    update();

    //qDebug() << "Waveform after reset. Size:" << waveform.size();
}

void WaveEditor::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QRect drawArea = getDrawArea();

    // Фон области рисования
    painter.fillRect(drawArea, QColor(25, 25, 35));

    // Сетка
    painter.setPen(QPen(QColor(50, 50, 60), 1));
    int centerY = drawArea.center().y();

    // Горизонтальные линии сетки
    for (int i = 0; i <= 4; i++) {
        int y = drawArea.top() + drawArea.height() * i / 4;
        painter.drawLine(drawArea.left(), y, drawArea.right(), y);
    }

    // Вертикальные линии сетки
    for (int i = 0; i <= 8; i++) {
        int x = drawArea.left() + drawArea.width() * i / 8;
        painter.drawLine(x, drawArea.top(), x, drawArea.bottom());
    }

    // Центральная ось X
    painter.setPen(QPen(QColor(80, 80, 100), 2));
    painter.drawLine(drawArea.left(), centerY, drawArea.right(), centerY);

    // Волна
    if (!waveform.isEmpty()) {
        QColor waveColor = (currentWaveType == 4) ?
                               QColor(200, 100, 255) : // Фиолетовый для Custom
                               QColor(0, 200, 255);    // Голубой для стандартных

        painter.setPen(QPen(waveColor, 3));

        QPainterPath path;
        QPointF firstPoint(0.0, waveform[0]);
        QPoint startPos = waveToWidget(firstPoint);
        path.moveTo(startPos);

        // Соединяем все точки волны
        for (int i = 1; i < waveform.size(); i++) {
            QPointF wavePoint(double(i) / (waveform.size() - 1), waveform[i]);
            QPoint widgetPos = waveToWidget(wavePoint);
            path.lineTo(widgetPos);
        }

        painter.drawPath(path);
    }

    // Контрольные точки (только для Custom режима)
    if (currentWaveType == 4) {
        painter.setPen(QPen(Qt::white, 2));

        for (int i = 0; i < controlPoints.size(); i++) {
            const QPointF& point = controlPoints[i];
            QPoint widgetPos = waveToWidget(point);

            // Разный цвет для крайних точек
            if (i == 0 || i == controlPoints.size() - 1) {
                painter.setBrush(QColor(100, 200, 100)); // Зеленый для крайних точек
            } else {
                painter.setBrush(QColor(255, 100, 100)); // Красный для обычных точек
            }

            painter.drawEllipse(widgetPos, pointRadius, pointRadius);
        }

        if (selectedPoint >= 0 && selectedPoint < controlPoints.size()) {
            painter.setBrush(QColor(255, 200, 50));
            QPoint widgetPos = waveToWidget(controlPoints[selectedPoint]);
            painter.drawEllipse(widgetPos, pointRadius + 2, pointRadius + 2);
        }
    }

    // Подпись
    QString waveNames[] = {"Sine", "Square", "Saw", "Triangle", "Custom"};
    painter.setPen(Qt::white);
    QFont font = painter.font();
    font.setBold(true);
    painter.setFont(font);
    painter.drawText(10, 20, QString("Wave: %1").arg(waveNames[currentWaveType]));

    // Отладочная информация
    painter.setPen(QColor(150, 150, 150));
    font.setBold(false);
    font.setPointSize(8);
    painter.setFont(font);
    painter.drawText(10, drawArea.bottom() - 10,
                     QString("Points: %1, Samples: %2").arg(controlPoints.size()).arg(waveform.size()));
}

void WaveEditor::mousePressEvent(QMouseEvent* event) {
    QRect drawArea = getDrawArea();

    // Клик вне области рисования - игнорируем
    if (!drawArea.contains(event->pos())) {
        // Если клик вне области рисования, передаем управление родителю
        QWidget::mousePressEvent(event);
        return;
    }

    // Если клик в области рисования и не в Custom режиме, переключаемся на Custom
    if (event->button() == Qt::LeftButton && currentWaveType != 4) {
        // Сохраняем текущие точки стандартной волны перед переходом
        customWavePoints = controlPoints;

        // Переключаемся на Custom и отправляем сигнал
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
                // Добавляем новую точку только если клик в области рисования
                addControlPoint(event->pos());
            }

            update();
        } else if (event->button() == Qt::RightButton) {
            //ПКM удаление
            int pointIndex = findControlPointNear(event->pos());
            if (pointIndex >= 0 && controlPoints.size() > 2) {
                // Не позволяем удалять крайние точки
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
        // Проверяем, что движение в области рисования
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

        // Находим сегмент, в котором находится x
        for (int j = 0; j < controlPoints.size() - 1; j++) {
            double x1 = controlPoints[j].x();
            double x2 = controlPoints[j + 1].x();

            // Если точки имеют одинаковый X, это вертикальный перелом
            if (qFuzzyCompare(x1, x2)) {
                if (qFuzzyCompare(x, x1)) {
                    // В точке перелома используем значение второй точки
                    waveform[i] = controlPoints[j + 1].y();
                    break;
                }
            } else if (x >= x1 && x <= x2) {
                // Обычная линейная интерполяция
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

    // Находим позицию для вставки
    QVector<QPointF>::iterator it = controlPoints.begin();
    while (it != controlPoints.end() && it->x() < wavePoint.x()) {
        it++;
    }

    // Проверяем, сколько точек уже на этой X координате
    int pointsAtSameX = 0;
    for (QPointF point : controlPoints) {
        if (qFuzzyCompare(point.x(), wavePoint.x())) {
            pointsAtSameX++;
        }
    }

    // Запрещаем больше 2 точек на одной X
    if (pointsAtSameX >= 2) {
        return; // Не добавляем точку
    }

    controlPoints.insert(it, wavePoint);
    updateWaveformFromPoints();
}

void WaveEditor::moveControlPoint(int index, const QPoint& pos) {
    QPointF newPoint = widgetToWave(pos);

    // Для крайних точек фиксируем X координату
    if (index == 0 || index == controlPoints.size() - 1) {
        // Сохраняем оригинальную X координату для крайних точек
        newPoint.setX(controlPoints[index].x());
    } else {
        // Для обычных точек ограничиваем X в пределах [0,1]
        newPoint.setX(std::clamp(newPoint.x(), 0.0, 1.0));

        // Защищаем от наложения с соседями по X
        if (index > 0) {
            newPoint.setX(std::max(newPoint.x(), controlPoints[index - 1].x() + 0.001));
        }
        if (index < controlPoints.size() - 1) {
            newPoint.setX(std::min(newPoint.x(), controlPoints[index + 1].x() - 0.001));
        }

        // Проверяем, не создаем ли мы третью точку на одной X
        int pointsAtSameX = 0;
        for (int i = 0; i < controlPoints.size(); i++) {
            if (i != index && qFuzzyCompare(controlPoints[i].x(), newPoint.x())) {
                pointsAtSameX++;
            }
        }

        // Запрещаем больше 2 точек на одной X
        if (pointsAtSameX >= 2) {
            return; // Не перемещаем точку
        }
    }

    // Ограничиваем Y в пределах [-1,1] для всех точек
    newPoint.setY(std::clamp(newPoint.y(), -1.0, 1.0));

    controlPoints[index] = newPoint;
    updateWaveformFromPoints();
}

void WaveEditor::removeControlPoint(int index) {
    // Не позволяем удалять крайние точки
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

    // X: 0..width → 0.0..1.0
    double x = double(pos.x() - drawArea.left()) / drawArea.width();

    // Верх виджета = +1.0 волны, Низ виджета = -1.0 волны
    double y = 1.0 - double(pos.y() - drawArea.top()) / drawArea.height() * 2.0;

    return QPointF(
        std::clamp(x, 0.0, 1.0),
        std::clamp(y, -1.0, 1.0)
        );
}

QPoint WaveEditor::waveToWidget(const QPointF& point) const {
    QRect drawArea = getDrawArea();
    if (drawArea.height() < 100) return QPoint(0, 0);

    // X: 0.0..1.0 → 0..width
    int x = drawArea.left() + point.x() * drawArea.width();

    // +1.0 волны = верх виджета, -1.0 волны = низ виджета
    int y = drawArea.top() + (1.0 - point.y()) * 0.5 * drawArea.height();

    return QPoint(x, y);
}
