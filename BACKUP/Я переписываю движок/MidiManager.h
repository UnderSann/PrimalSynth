#ifndef MIDIMANAGER_H
#define MIDIMANAGER_H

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
