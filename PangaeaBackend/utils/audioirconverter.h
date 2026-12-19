#ifndef AUDIOIRCONVERTER_H
#define AUDIOIRCONVERTER_H

#include <QString>

class AudioIrConverter final
{
public:
    // Converts a local WAV file to mono, 48 kHz, signed 24-bit PCM WAV.
    // The complete decoded impulse response is preserved.
    static bool convertWav(const QString &sourcePath,
                           const QString &destinationPath,
                           QString *errorMessage = nullptr);

    // Runs an on-device decode/convert/verify cycle using a generated WAV fixture.
    static bool runSmokeTest(QString *report = nullptr);
};

#endif // AUDIOIRCONVERTER_H
