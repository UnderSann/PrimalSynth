#ifndef MIDIMANAGER_H
#define MIDIMANAGER_H

#include <QObject>
#include <QStringList>
#include <QDebug>

#include <RtMidi.h>

const unsigned char STATUS_CHANNEL_MASK = 0x0F;    // Маска для извлечения канала
const unsigned char STATUS_TYPE_MASK = 0xF0;       // Маска для извлечения типа сообщения

const unsigned char NOTE_OFF = 0x80;               // Note Off сообщение
const unsigned char NOTE_ON = 0x90;                // Note On сообщение
const unsigned char CONTROL_CHANGE = 0xB0;         // Control Change сообщение
const unsigned char PITCH_BEND = 0xE0;             // Pitch Bend сообщение

const int PITCH_BEND_CENTER = 8192;               // Центральное значение pitch bend
const int PITCH_BEND_RANGE = 16383;               // Полный диапазон pitch bend (0-16383)

class MidiManager : public QObject
{
    Q_OBJECT

public:
    explicit MidiManager(QObject *parent = nullptr);
    ~MidiManager();

    bool initialize();
    QStringList getAvailablePorts() const;
    bool openPort(unsigned int portNumber);
    bool openPortByName(const QString &portName);
    bool isPortOpen() const;
    void closePort();

signals:
    void noteOn(int note, int velocity);
    void noteOff(int note);
    void controlChange(int controller, int value);
    void pitchBend(int value);
    void midiError(const QString& error);

private:
    static void midiCallback(double deltatime, std::vector<unsigned char> *message, void *userData);
    void processMessage(const std::vector<unsigned char> &message);

    RtMidiIn* midiIn;
    bool portOpen;


};

#endif // MIDIMANAGER_H
