#ifndef PIANOKEY_H
#define PIANOKEY_H

#include <QWidget>
#include <QPropertyAnimation>

class PianoKey : public QWidget {
    Q_OBJECT
    Q_PROPERTY(double pressDepth READ pressDepth WRITE setPressDepth)

public:
    explicit PianoKey(const QString& noteName, double frequency, bool black, QWidget* parent = nullptr);

    double pressDepth() const { return m_pressDepth; }
    void setPressDepth(double value);

    QString noteName() const { return m_noteName; }
    double frequency() const { return m_frequency; }
    bool isBlack() const { return m_isBlack; }

signals:
    void pressed();
    void released();

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    QSize sizeHint() const override;

private:
    QString m_noteName;
    double m_frequency;
    bool m_isBlack;
    bool m_isPressed = false;
    double m_pressDepth = 0;
    QPropertyAnimation* m_anim;
};

#endif // PIANOKEY_H
