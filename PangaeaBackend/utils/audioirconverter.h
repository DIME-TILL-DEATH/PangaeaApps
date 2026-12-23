#ifndef AUDIOIRCONVERTER_H
#define AUDIOIRCONVERTER_H

#include <QString>
#include <atomic>

class AudioIrConverter final
{
public:
    // Converts a WAV file to mono, 48 kHz, signed 24-bit PCM WAV and preserves its full duration.
    // The optional cancellation flag may be set from another thread.
    static bool convertWav(const QString &sourcePath,
                           const QString &destinationPath,
                           QString *errorMessage = nullptr,
                           const std::atomic_bool *cancelRequested = nullptr);
};

#endif // AUDIOIRCONVERTER_H
