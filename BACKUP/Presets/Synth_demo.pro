QT += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG += c++17

# SOURCES - указываем правильные пути
SOURCES += \
    ADSREnvelope.cpp \
    Visual/ADSRArea.cpp \
    Visual/PianoKey.cpp \
    Voice.cpp \
    main.cpp \
    MainWindow.cpp \
    SynthEngine.cpp \
    Oscillator.cpp \
    Visual/MixerPanel.cpp \
    Visual/PianoKeyboard.cpp \
    AudioLibs/rtaudio/RtAudio.cpp\
    WaveEditor.cpp

# HEADERS - указываем правильные пути
HEADERS += \
    ADSREnvelope.h \
    MainWindow.h \
    SynthEngine.h \
    Oscillator.h \
    Visual/ADSRArea.h \
    Visual/MixerPanel.h \
    Visual/PianoKey.h \
    Visual/PianoKeyboard.h \
    Params/Constants.h \
    Params/NoteFrequencies.h \
    Voice.h\
    WaveEditor.h

FORMS +=

# INCLUDEPATH - добавляем все нужные пути
INCLUDEPATH += $$PWD/AudioLibs/rtaudio \
               $$PWD/Params \
               $$PWD/Visual

DEFINES += __WINDOWS_DS__
win32:LIBS += -ldsound -lwinmm -lole32 -loleaut32 -lstrmiids
