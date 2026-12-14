#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <cstddef>
#include <QtGlobal>

namespace Constants {
// Audio settings
inline constexpr unsigned int SAMPLE_RATE = 44100;
inline constexpr unsigned int BUFFER_FRAMES = 256;
inline constexpr int POLYPHONY_VOICES = 32;
inline constexpr int MAX_HARMONIC_VOICES = 16;

// Gain staging
inline constexpr double ENVELOPE_MAX_LEVEL = 1.0;
inline constexpr double MASTER_MAX_LEVEL = 0.5;
inline constexpr double OSCILLATOR_LEVEL = 0.7;
inline constexpr double MAX_PEAK_LEVEL = 0.9;
inline constexpr double SAFE_HEADROOM = 0.1;

// ADSR defaults (в миллисекундах)
inline constexpr double DEFAULT_ATTACK_MS = 50.0;
inline constexpr double DEFAULT_DECAY_MS = 100.0;
inline constexpr double DEFAULT_SUSTAIN = 0.7;
inline constexpr double DEFAULT_RELEASE_MS = 200.0;

// LFO defaults
inline constexpr double DEFAULT_LFO_RATE = 5.0;      // Hz
inline constexpr double DEFAULT_LFO_DEPTH = 0.0;     // 0-1.0
inline constexpr double MAX_LFO_RATE = 20.0;         // Hz
inline constexpr double MAX_LFO_DEPTH = 0.5;         // 50% modulation

// Voice management
inline constexpr double VOICE_STEAL_THRESHOLD = 0.1;
inline constexpr int TOTAL_NOTES = 88;

// Piano Keyboard Mapping
namespace PianoMapping {
struct KeyMapping {
    int keyCode;
    int midiNote;
    const char* description;
};

inline constexpr KeyMapping KEY_MAPPINGS[] = {
    // Основной ряд
    {44, 39, "c -> C4"}, {45, 41, "v -> D4"}, {46, 43, "b -> E4"},
    {47, 44, "n -> F4"}, {48, 46, "m -> G4"}, {49, 48, ", -> A4"},
    {50, 50, ". -> B4"}, {51, 51, "/ -> C5"}, {52, 53, "u -> D5"},
    {53, 55, "i -> E5"},

    // Черные клавиши основного ряда
    {31, 40, "d -> C#4"}, {32, 42, "f -> D#4"}, {34, 45, "g -> F#4"},
    {35, 47, "h -> G#4"}, {36, 49, "j -> A#4"}, {38, 52, "k -> C#5"},
    {39, 54, "l -> D#5"},

    // Цифровой ряд
    {16, 51, "c -> C5"}, {17, 53, "v -> D5"}, {18, 55, "b -> E5"},
    {19, 56, "n -> F5"}, {20, 58, "m -> G5"}, {21, 60, ", -> A5"},
    {22, 62, ". -> B5"}, {23, 63, "/ -> C6"}, {24, 65, "u -> D6"},
    {25, 67, "i -> E6"}, {26, 68, "o -> F6"}, {27, 70, "p -> G6"},

    // Черные клавиши цифрового ряда
    {3, 52, "2 -> C#5"}, {4, 54, "3 -> D#5"}, {6, 57, "5 -> F#5"},
    {7, 59, "6 -> G#5"}, {8, 61, "7 -> A#5"}, {10, 64, "9 -> C#6"},
    {11, 66, "0 -> D#6"}, {13, 69, "= -> F#6"}
};

inline constexpr size_t MAPPING_COUNT = sizeof(KEY_MAPPINGS) / sizeof(KeyMapping);
}

// Preset File Format
namespace Preset {
inline constexpr quint32 FILE_TYPE = 0x53594E54; // "SYNT" в hex
inline constexpr quint16 FILE_VERSION = 1;
}

} // namespace Constants

#endif // CONSTANTS_H
