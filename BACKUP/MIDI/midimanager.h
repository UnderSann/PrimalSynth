#pragma once
#include <QObject>
#include <QStringList>
#include <QDebug>
#include <RtMidi.h>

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
    void closePort();
    bool isPortOpen() const;

signals:
    void midiError(const QString &error);
    void noteOn(int note, int velocity);
    void noteOff(int note);
    void controlChange(int control, int value);
    void pitchBend(int value);

private:
    RtMidiIn *midiIn;
    bool portOpen;

    static void midiCallback(double deltatime, std::vector<unsigned char> *message, void *userData);
    void processMessage(const std::vector<unsigned char> &message);
};
