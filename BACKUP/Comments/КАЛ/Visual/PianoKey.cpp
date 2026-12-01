#include "PianoKey.h"
#include <QPainter>
#include <QMouseEvent>
#include <QLinearGradient>

PianoKey::PianoKey(const QString& noteName, double frequency, bool black, QWidget* parent)
    : QWidget(parent), m_noteName(noteName), m_frequency(frequency), m_isBlack(black)
{
    setAttribute(Qt::WA_Hover);
    setMouseTracking(true);

    setFixedSize(black ? QSize(36, 120) : QSize(52, 200));

    m_anim = new QPropertyAnimation(this, "pressDepth");
    m_anim->setDuration(60);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
}

void PianoKey::setPressDepth(double value) {
    m_pressDepth = value;
    update();
}

void PianoKey::mousePressEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton) {
        m_isPressed = true;
        m_anim->stop();
        m_anim->setEndValue(5.0);
        m_anim->start();
        emit pressed();
    }
}

void PianoKey::mouseReleaseEvent(QMouseEvent* e) {
    if (m_isPressed && e->button() == Qt::LeftButton) {
        m_isPressed = false;
        m_anim->stop();
        m_anim->setEndValue(0.0);
        m_anim->start();
        emit released();
    }
}

void PianoKey::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QRectF r = rect().adjusted(0, m_pressDepth, 0, 0);

    if (m_isBlack) {
        QLinearGradient grad(0, 0, 0, height());
        if (m_isPressed) {
            // Серый градиент при нажатии для черных клавиш
            grad.setColorAt(0, QColor("#666"));
            grad.setColorAt(1, QColor("#444"));
        } else {
            grad.setColorAt(0, QColor("#333"));
            grad.setColorAt(1, QColor("#000"));
        }
        p.setBrush(grad);
        p.setPen(Qt::black);
    } else {
        QLinearGradient grad(0, 0, 0, height());
        if (m_isPressed) {
            // Серый градиент при нажатии для белых клавиш
            grad.setColorAt(0, QColor("#ccc"));
            grad.setColorAt(1, QColor("#aaa"));
        } else {
            grad.setColorAt(0, QColor("#fff"));
            grad.setColorAt(1, QColor("#ddd"));
        }
        p.setBrush(grad);
        p.setPen(QPen(QColor("#888"), 1));
    }

    p.drawRoundedRect(r, 3, 3);
}

QSize PianoKey::sizeHint() const {
    return m_isBlack ? QSize(36, 120) : QSize(52, 200);
}
