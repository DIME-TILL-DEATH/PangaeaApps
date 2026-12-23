#ifndef IRWORKER_H
#define IRWORKER_H

#include <QByteArray>
#include <QString>

struct stWavHeader
{
    unsigned char chunkId[4]{};
    quint32 chunkSize{0};
    unsigned char format[4]{};
    unsigned char subchunk1Id[4]{};
    quint32 subchunk1Size{0};
    quint16 audioFormat{0};
    quint16 numChannels{0};
    quint32 sampleRate{0};
    quint32 byteRate{0};
    quint16 blockAlign{0};
    quint16 bitsPerSample{0};
    unsigned char subchunk2Id[4]{};
    quint32 subchunk2Size{0};
};

class IRWorker
{
public:
    IRWorker() = default;

    // Reads the RIFF/WAVE format chunk; ancillary chunks and non-44-byte headers are supported.
    static stWavHeader getFormatWav(const QString &filePath);

    // Converts a WAV to the application's canonical IR format in a unique app-local directory.
    static QString convertWav(const QString &sourcePath, QString *errorMessage = nullptr);
    static QString copySourceToLocalFile(const QString &sourcePath,
                                         const QString &originalFileName,
                                         QString *errorMessage = nullptr);
    static QString convertedIrDirectory();

    bool decodeWav(const QString &filePath, QString *errorMessage = nullptr);
    const QByteArray &decodedWavIr() const;

    // Builds a canonical mono/48 kHz/signed-24-bit PCM WAV without a generic size cap.
    const QByteArray &formFileData();

    // Applies a device-specific total WAV size limit, preserving complete 24-bit frames and
    // rewriting the RIFF/data sizes. Returns empty when the limit cannot hold a valid frame.
    static QByteArray trimWav(const QByteArray &wavData, quint64 maxFileSize);

    static QByteArray flatIr();
    static QByteArray intToBa(quint32 value);
    void saveToFile(const QByteArray &fileData);

private:
    QByteArray m_decodedWavIr;
    QByteArray m_fileData;
};

#endif // IRWORKER_H
