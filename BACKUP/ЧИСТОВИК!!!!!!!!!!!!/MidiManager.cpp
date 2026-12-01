#include "MidiManager.h"

MidiManager::MidiManager(QObject *parent)
    : QObject(parent), midiIn(nullptr), portOpen(false)
{
    //initialize();
    /*
    try {
        midiIn = new RtMidiIn(RtMidi::WINDOWS_MM);
        qDebug() << "RtMidi initialized with Windows Multimedia API";
    } catch (RtMidiError &error) {
        qCritical() << "RtMidi initialization error:" << QString::fromStdString(error.getMessage());
        emit midiError(QString::fromStdString(error.getMessage()));
    }*/
}

MidiManager::~MidiManager()
{
    closePort();
    delete midiIn;
}

bool MidiManager::initialize()
{
    if (!midiIn) {
        try {
            midiIn = new RtMidiIn(RtMidi::WINDOWS_MM);
        } catch (RtMidiError &error) {
            emit midiError(QString::fromStdString(error.getMessage()));
            return false;
        }
    }

    qDebug() << "MIDI initialized with Windows MM API";
    return true;
}

QStringList MidiManager::getAvailablePorts() const
{
    QStringList portList;
    if (!midiIn) return portList;

    unsigned int numPorts = midiIn->getPortCount();
    for (unsigned int i = 0; i < numPorts; ++i)
        portList << QString::fromStdString(midiIn->getPortName(i));

    return portList;
}

bool MidiManager::openPort(unsigned int portNumber)
{
    if (!midiIn) {
        qWarning() << "MIDI not initialized";
        return false;
    }

    closePort();

    try {
        midiIn->openPort(portNumber);
        midiIn->ignoreTypes(false, false, false);
        midiIn->setCallback(&MidiManager::midiCallback, this);
        portOpen = true;
        qDebug() << "MIDI port opened:" << QString::fromStdString(midiIn->getPortName(portNumber));
        return true;
    } catch (RtMidiError &error) {
        closePort();

        emit midiError(QString::fromStdString(error.getMessage()));
        return false;
    }
}

bool MidiManager::openPortByName(const QString &portName)
{
    if (!midiIn) return false;

    QStringList ports = getAvailablePorts();
    for (int i = 0; i < ports.size(); ++i)
        if (ports[i] == portName)
            return openPort(i);

    qWarning() << "Port not found:" << portName;
    return false;
}

bool MidiManager::isPortOpen() const
{
    return portOpen;
}

void MidiManager::midiCallback(double deltatime, std::vector<unsigned char> *message, void *userData)
{
    Q_UNUSED(deltatime);
    if (!userData || !message) return;

    static_cast<MidiManager*>(userData)->processMessage(*message);
}


void MidiManager::processMessage(const std::vector<unsigned char> &message)
{

    if (message.empty()) return;

    unsigned char status = message[0];
    int channel = status & STATUS_CHANNEL_MASK;  // 0x0F
    int type = status & STATUS_TYPE_MASK;        // 0xF0

    switch (type) {
    case NOTE_OFF:  // 0x80
        if (message.size() >= 2)
            emit noteOff(message[1]);
        break;

    case NOTE_ON:  // 0x90
        if (message.size() >= 3) {
            int note = message[1];
            int velocity = message[2];
            if (velocity > 0)
                emit noteOn(note, velocity);
            else
                emit noteOff(note);
        }
        break;

    case CONTROL_CHANGE:  // 0xB0
        if (message.size() >= 3)
            emit controlChange(message[1], message[2]);
        break;

    case PITCH_BEND:  // 0xE0
        if (message.size() >= 3) {
            int value = (message[2] << 7) + message[1];
            emit pitchBend(value - PITCH_BEND_CENTER);  // 8192
        }
        break;

    default:
        break;
    }
}

void MidiManager::closePort()
{
    if (midiIn && portOpen) {
        try {
            midiIn->cancelCallback();
            midiIn->closePort();
        } catch (RtMidiError &error) {
            qWarning() << "Error closing MIDI port:" << QString::fromStdString(error.getMessage());
        }
        portOpen = false;
        qDebug() << "MIDI port closed";
    }
}
