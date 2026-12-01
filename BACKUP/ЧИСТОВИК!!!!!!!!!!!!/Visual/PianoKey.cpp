#include "PianoKey.h"
#include <QPainter>
#include <QMouseEvent>
#include <QLinearGradient>

PianoKey::PianoKey(const QString& noteName, double frequency, bool black, QWidget* parent)
    : QWidget(parent), m_noteName(noteName), m_frequency(frequency), m_isBlack(black)
{
    setAttribute(Qt::WA_Hover);
    setMouseTracking(true);

    //Пропорции клавиш пианино
    if (m_isBlack) {
        setFixedSize(BLACK_WIDTH, 120);  // Черные клавиши уже и короче
    } else {
        setFixedSize(WHITE_WIDTH, 200);  // Белые клавиши шире и выше
    }

    // 1. Анимация нажатия
    m_pressAnim = new QPropertyAnimation(this, "pressDepth");
    m_pressAnim->setDuration(60);                    // Быстрая - 60ms
    m_pressAnim->setEasingCurve(QEasingCurve::OutCubic); // Плавное замедление

    // 2. Анимация свечения
    m_glowAnim = new QPropertyAnimation(this, "glowIntensity");
    m_glowAnim->setDuration(150);                   // Средняя - 150ms

    // 3. Анимация отпускания
    m_releaseAnim = new QPropertyAnimation(this, "pressDepth");
    m_releaseAnim->setDuration(120);                // Медленнее нажатия
    m_releaseAnim->setEasingCurve(QEasingCurve::OutCubic);
}

PianoKey::~PianoKey()
{
    delete m_pressAnim;
    delete m_glowAnim;
    delete m_releaseAnim;
}

void PianoKey::setPressDepth(double value) {
    m_pressDepth = value;
    update();
}

void PianoKey::setGlowIntensity(double value) {
    m_glowIntensity = value;
    update();
}

void PianoKey::mousePressEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton) {
        m_isPressed = true;
        m_pressAnim->stop();
        m_pressAnim->setEndValue(m_isBlack ? 3.0 : 5.0); // Меньшая глубина для черных
        m_pressAnim->start();
        emit pressed();
    }
}

void PianoKey::mouseReleaseEvent(QMouseEvent* e) {
    if (m_isPressed && e->button() == Qt::LeftButton) {
        m_isPressed = false;
        m_pressAnim->stop();
        m_pressAnim->setEndValue(0.0);
        m_pressAnim->start();
        emit released();
    }
}

void PianoKey::enterEvent(QEnterEvent* e) {
    m_isHovered = true;
    m_glowAnim->stop();
    m_glowAnim->setEndValue(1.0);
    m_glowAnim->start();
    QWidget::enterEvent(e);
}

void PianoKey::leaveEvent(QEvent* e) {
    m_isHovered = false;
    m_glowAnim->stop();
    m_glowAnim->setEndValue(0.0);
    m_glowAnim->start();
    QWidget::leaveEvent(e);
}

void PianoKey::setPressed(bool pressed) {
    if (pressed != m_isPressed) {
        m_isPressed = pressed;
        if (pressed) {
            m_pressAnim->stop();
            m_pressAnim->setEndValue(m_isBlack ? 3.0 : 5.0);
            m_pressAnim->start();
        } else {
            m_pressAnim->stop();
            m_pressAnim->setEndValue(0.0);
            m_pressAnim->start();
        }
        update();
    }
}

void PianoKey::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QRectF r = rect().adjusted(0, m_pressDepth, 0, 0);
    // Прямоугольник смещается вниз на m_pressDepth пикселей

    if (m_isBlack) {
        // Черные клавиши
        QLinearGradient grad(0, 0, 0, height());
        grad.setColorAt(0, QColor("#222"));  // Верх - светлее
        grad.setColorAt(0.3, QColor("#111"));
        grad.setColorAt(1, QColor("#000"));  // Низ - темнее

        p.setBrush(grad);                    // Заливка градиентом
        p.setPen(QPen(QColor("#333"), 1));   // Темная рамка
        p.drawRoundedRect(r, 3, 3);          // Закругленные углы

        // Эффект нажатия - голубая подсветка
        if (m_isPressed) {
            p.fillRect(r.adjusted(1, 1, -1, -1), QColor(100, 100, 255, 60));
        }
    } else {
        // Градиент от белого к серому
        QLinearGradient grad(0, 0, 0, height());
        grad.setColorAt(0, QColor("#f8f8f8"));  // Верх - белый
        grad.setColorAt(0.7, QColor("#e8e8e8"));
        grad.setColorAt(1, QColor("#d8d8d8"));  // Низ - серый

        p.setBrush(grad);
        p.setPen(QPen(QColor("#aaa"), 1));     // Серая рамка
        p.drawRoundedRect(r, 4, 4);            // Больше закругление

        // Эффект нажатия - более прозрачный
        if (m_isPressed) {
            p.fillRect(r.adjusted(2, 2, -2, -2), QColor(100, 100, 255, 40));
        }

        // Разделитель между белыми клавишами
        p.setPen(QPen(QColor("#999"), 1));
        p.drawLine(r.topRight(), r.bottomRight());
    }

    // Эффект свечения при наведении
    if (m_glowIntensity > 0) {
        QColor glowColor = m_isBlack ?
            QColor(200, 200, 255, 100 * m_glowIntensity) :  // Ярче для черных
            QColor(150, 150, 255, 80 * m_glowIntensity);    // Темнее для белых

        p.setPen(QPen(glowColor, 2));
        p.setBrush(Qt::NoBrush);  // Только обводка, без заливки
        p.drawRoundedRect(r.adjusted(1, 1, -1, -1), 3, 3);
    }

    // Подпись ноты С-шек
    if (!m_isBlack && (m_noteName.contains("C"))) {
        p.setPen(m_isPressed ? Qt::white : Qt::darkGray);
        p.drawText(rect().adjusted(0, height() - 20, 0, 0),
                  Qt::AlignCenter, m_noteName);
    }
}

QSize PianoKey::sizeHint() const {
    return m_isBlack ? QSize(32, 120) : QSize(52, 200);
}
