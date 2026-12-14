QT += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG += c++17 console
CONFIG -= app_bundle

# SOURCES
SOURCES += \
    ADSREnvelope.cpp \
    Cloud/AccountDialog.cpp \
    Cloud/FirebaseManager.cpp \
    Visual/ADSRArea.cpp \
    Visual/MidiArea.cpp \
    Visual/MultiVoiceDialog.cpp \
    Visual/PianoKey.cpp \
    Voice.cpp \
    main.cpp \
    MainWindow.cpp \
    SynthEngine.cpp \
    Oscillator.cpp \
    Visual/MixerPanel.cpp \
    Visual/PianoKeyboard.cpp \
    AudioLibs/rtaudio/RtAudio.cpp \
    AudioLibs/rtmidi/RtMidi.cpp \
    MidiManager.cpp \
    WaveEditor.cpp

# HEADERS
HEADERS += \
    ADSREnvelope.h \
    Cloud/AccountDialog.h \
    Cloud/FirebaseConfig.h \
    Cloud/FirebaseConfig.h \
    Cloud/FirebaseConfig.р \
    Cloud/FirebaseManager.h \
    MainWindow.h \
    SynthEngine.h \
    Oscillator.h \
    Visual/ADSRArea.h \
    Visual/MidiArea.h \
    Visual/MixerPanel.h \
    Visual/MultiVoiceDialog.h \
    Visual/PianoKey.h \
    Visual/PianoKeyboard.h \
    Params/Constants.h \
    Voice.h \
    WaveEditor.h \
    MidiManager.h

# INCLUDEPATH
INCLUDEPATH += \
    $$PWD/AudioLibs/rtaudio \
    $$PWD/AudioLibs/rtmidi \
    $$PWD/Params \
    $$PWD/Visual \
    $$PWD/Cloud

# DEFINES для Windows
win32 {
    DEFINES += __WINDOWS_DS__ __WINDOWS_MM__
    LIBS += -ldsound -lwinmm -lole32 -loleaut32 -lstrmiids
}
