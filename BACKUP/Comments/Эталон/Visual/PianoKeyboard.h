#ifndef PIANOKEYBOARD_H
#define PIANOKEYBOARD_H

#include <QWidget>
#include <QHBoxLayout>
#include <QVector>
#include <QMap>
#include <QSet>
#include <QScrollArea>
#include "SynthEngine.h"
#include "PianoKey.h"

class PianoKeyboard : public QWidget {
    Q_OBJECT
public:
    explicit PianoKeyboard(SynthEngine* synthEngine, QWidget* parent = nullptr);
    ~PianoKeyboard();

    void setupKeyboard();

    // Обработка внешних событий клавиатуры (физической)
    void handleKeyPress(int key);
    void handleKeyRelease(int key);

    // Установка фокуса для клавиатуры
    void setKeyboardFocus();

signals:
    void notePlayed(const QString& noteName, double frequency);
    void noteStopped(const QString& noteName);

private slots:
    void onKeyPressed(int index);
    void onKeyReleased(int index);

private:
    void generateFrequencies();          // Генерация частот для всех клавиш
    void createPianoKeys();              // Создание клавиш пианино
    void setupPianoKeyMapping();         // Настройка раскладки физической клавиатуры
    void positionBlackKeys();            // Позиционирование черных клавиш

    SynthEngine* synth;
    QHBoxLayout* keyboardLayout;

    QVector<PianoKey*> allKeys;          // ВСЕ КЛАВИШИ В ОДНОМ МАССИВЕ
    QVector<PianoKey*> whiteKeys;        // Только белые клавиши (для позиционирования)
    QVector<PianoKey*> blackKeys;        // Только черные клавиши

    // Структуры данных для клавиатуры
    QVector<double> allFrequencies;      // Частоты всех клавиш
    QStringList allNoteNames;            // Имена всех нот
    QVector<bool> isBlackKeyFlags;       // Флаги черных клавиш

    // Параметры клавиатуры - 88 КЛАВИШ КАК В НАСТОЯЩЕМ ПИАНИНО
    static const int TOTAL_KEYS = 88;    // A0 до C8

    // Маппинг физических клавиш на виртуальные
    QMap<int, int> keyMap;               // Код клавиши -> индекс в массиве клавиш
    QSet<int> pressedKeys;               // Множество нажатых физических клавиш
};

#endif // PIANOKEYBOARD_H
