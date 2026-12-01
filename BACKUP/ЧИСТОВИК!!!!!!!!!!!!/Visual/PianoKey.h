#ifndef PIANOKEY_H
#define PIANOKEY_H

#include <QWidget>
#include <QPropertyAnimation>
#include <QString>

class PianoKey : public QWidget
{
    Q_OBJECT
    // Свойства для анимаций
    Q_PROPERTY(double pressDepth READ pressDepth WRITE setPressDepth)
    Q_PROPERTY(double glowIntensity READ glowIntensity WRITE setGlowIntensity)

public:
    explicit PianoKey(const QString& noteName, double frequency, bool black, QWidget* parent = nullptr);
    ~PianoKey();

    static const int BLACK_WIDTH=32;
    static const int WHITE_WIDTH=52;

    // Геттеры и сеттеры для свойств анимации
    double pressDepth() const { return m_pressDepth; }
    void setPressDepth(double value);

    double glowIntensity() const { return m_glowIntensity; }
    void setGlowIntensity(double value);

    QSize sizeHint() const override;

    // Управление состоянием нажатия
    void setPressed(bool pressed);
    bool isPressed() const { return m_isPressed; }

signals:
    void pressed();   // Сигнал при нажатии клавиши
    void released();  // Сигнал при отпускании клавиши

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void enterEvent(QEnterEvent* e) override;
    void leaveEvent(QEvent* e) override;

private:
    QString m_noteName;        // Название ноты (например "C", "C#")
    double m_frequency;        // Частота ноты в Герцах
    bool m_isBlack;            // Является ли черной клавишей
    bool m_isPressed = false;  // Состояние нажатия
    bool m_isHovered = false;  // Состояние наведения курсора

    // Параметры анимации
    double m_pressDepth = 0.0;     // Глубина нажатия (для визуального эффекта)
    double m_glowIntensity = 0.0;  // Интенсивность свечения при наведении

    // Анимации для плавных переходов
    QPropertyAnimation* m_pressAnim;   // Анимация нажатия
    QPropertyAnimation* m_glowAnim;    // Анимация свечения
    QPropertyAnimation* m_releaseAnim; // Анимация отпускания
};

#endif // PIANOKEY_H
