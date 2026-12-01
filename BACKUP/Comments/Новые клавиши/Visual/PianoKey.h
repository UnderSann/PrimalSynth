#ifndef PIANOKEY_H
#define PIANOKEY_H

#include <QWidget>
#include <QPropertyAnimation>
#include <QString>

class PianoKey : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(double pressDepth READ pressDepth WRITE setPressDepth)
    Q_PROPERTY(double glowIntensity READ glowIntensity WRITE setGlowIntensity)

public:
    explicit PianoKey(const QString& noteName, double frequency, bool black, QWidget* parent = nullptr);
    ~PianoKey();

    double pressDepth() const { return m_pressDepth; }
    void setPressDepth(double value);

    double glowIntensity() const { return m_glowIntensity; }
    void setGlowIntensity(double value);

    QSize sizeHint() const override;

    void setPressed(bool pressed);
    bool isPressed() const { return m_isPressed; }

signals:
    void pressed();
    void released();

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    QString m_noteName;
    double m_frequency;
    bool m_isBlack;
    bool m_isPressed = false;
    bool m_isHovered = false;

    double m_pressDepth = 0.0;
    double m_glowIntensity = 0.0;

    QPropertyAnimation* m_pressAnim;
    QPropertyAnimation* m_glowAnim;
    QPropertyAnimation* m_releaseAnim;
};

#endif // PIANOKEY_H
