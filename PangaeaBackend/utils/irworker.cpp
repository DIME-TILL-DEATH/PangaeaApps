#include "irworker.h"

#include "audioirconverter.h"

#include <QCoreApplication>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

#include <limits>
#include <cstring>

namespace
{
quint16 readLe16(const char *data)
{
    return static_cast<quint16>(static_cast<quint8>(data[0]))
        | (static_cast<quint16>(static_cast<quint8>(data[1])) << 8);
}

quint32 readLe32(const char *data)
{
    return static_cast<quint32>(static_cast<quint8>(data[0]))
        | (static_cast<quint32>(static_cast<quint8>(data[1])) << 8)
        | (static_cast<quint32>(static_cast<quint8>(data[2])) << 16)
        | (static_cast<quint32>(static_cast<quint8>(data[3])) << 24);
}

bool findWavChunks(QFile &file, stWavHeader *header, quint64 *dataOffset, quint32 *dataSize)
{
    if (!file.seek(0))
        return false;

    const QByteArray riff = file.read(12);
    if (riff.size() != 12 || riff.left(4) != "RIFF" || riff.mid(8, 4) != "WAVE")
        return false;

    const quint64 fileSize = static_cast<quint64>(file.size());
    const quint64 riffEnd = static_cast<quint64>(readLe32(riff.constData() + 4)) + 8ULL;
    if (riffEnd < 12 || riffEnd > fileSize)
        return false;
    if (header)
        header->chunkSize = static_cast<quint32>(riffEnd - 8ULL);
    quint64 position = 12;
    bool haveFormat = false;
    bool haveData = false;

    while (position + 8 <= riffEnd) {
        if (!file.seek(static_cast<qint64>(position)))
            return false;
        const QByteArray chunkHeader = file.read(8);
        if (chunkHeader.size() != 8)
            return false;

        const QByteArray chunkId = chunkHeader.left(4);
        const quint32 chunkSize = readLe32(chunkHeader.constData() + 4);
        const quint64 payloadOffset = position + 8;
        const quint64 payloadEnd = payloadOffset + chunkSize;
        if (payloadEnd < payloadOffset || payloadEnd > riffEnd)
            return false;

        if (chunkId == "fmt ") {
            if (chunkSize < 16)
                return false;
            const QByteArray fmt = file.read(16);
            if (fmt.size() != 16)
                return false;
            if (header) {
                std::memcpy(header->subchunk1Id, "fmt ", 4);
                header->subchunk1Size = chunkSize;
                header->audioFormat = readLe16(fmt.constData());
                header->numChannels = readLe16(fmt.constData() + 2);
                header->sampleRate = readLe32(fmt.constData() + 4);
                header->byteRate = readLe32(fmt.constData() + 8);
                header->blockAlign = readLe16(fmt.constData() + 12);
                header->bitsPerSample = readLe16(fmt.constData() + 14);
            }
            haveFormat = true;
        } else if (chunkId == "data") {
            if (dataOffset)
                *dataOffset = payloadOffset;
            if (dataSize)
                *dataSize = chunkSize;
            if (header) {
                std::memcpy(header->subchunk2Id, "data", 4);
                header->subchunk2Size = chunkSize;
            }
            haveData = true;
        }

        const quint64 nextPosition = payloadEnd + (chunkSize & 1U);
        if (nextPosition > riffEnd)
            return false;
        position = nextPosition;
    }

    return haveFormat && haveData && position == riffEnd;
}

QByteArray makeCanonicalHeader(quint32 pcmBytes)
{
    QByteArray result;
    QDataStream stream(&result, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << static_cast<quint32>(36U + pcmBytes);
    stream.writeRawData("WAVEfmt ", 8);
    stream << quint32(16) << quint16(1) << quint16(1) << quint32(48000);
    stream << quint32(144000) << quint16(3) << quint16(24);
    stream.writeRawData("data", 4);
    stream << pcmBytes;
    return stream.status() == QDataStream::Ok && result.size() == 44 ? result : QByteArray{};
}
} // namespace

stWavHeader IRWorker::getFormatWav(const QString &filePath)
{
    stWavHeader header{};
    std::memcpy(header.chunkId, "RIFF", 4);
    std::memcpy(header.format, "WAVE", 4);

    QFile file(filePath);
    quint64 dataOffset = 0;
    quint32 dataSize = 0;
    if (!file.open(QIODevice::ReadOnly)
        || !findWavChunks(file, &header, &dataOffset, &dataSize)) {
        return {};
    }

    Q_UNUSED(dataOffset);
    return header;
}

QString IRWorker::convertedIrDirectory()
{
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (appData.isEmpty())
        return {};
    return QDir(appData).filePath(
        QStringLiteral("convertedIR/%1").arg(QCoreApplication::applicationPid()));
}

QString IRWorker::copySourceToLocalFile(const QString &sourcePath,
                                         const QString &originalFileName,
                                         QString *errorMessage)
{
    const QString root = convertedIrDirectory();
    if (root.isEmpty()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Application data directory is unavailable");
        return {};
    }

    const QString jobDirectory = QDir(root).filePath(
        QStringLiteral("picked/%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
    if (!QDir().mkpath(jobDirectory)) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Cannot create a temporary source directory");
        return {};
    }

    QString fileName = QFileInfo(originalFileName).fileName();
    if (fileName.isEmpty())
        fileName = QStringLiteral("selected.wav");

    const QString destination = QDir(jobDirectory).filePath(fileName);
    QFile sourceFile(sourcePath);
    if (!sourceFile.copy(destination)) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Cannot copy selected WAV to app storage: %1")
                                .arg(sourceFile.errorString());
        QDir(jobDirectory).removeRecursively();
        return {};
    }

    const QFileInfo copiedFile(destination);
    if (!copiedFile.isFile() || copiedFile.size() <= 0) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Copied source WAV is empty or unavailable");
        QDir(jobDirectory).removeRecursively();
        return {};
    }

    if (errorMessage)
        errorMessage->clear();
    return destination;
}

QString IRWorker::convertWav(const QString &sourcePath, QString *errorMessage)
{
    const QString root = convertedIrDirectory();
    if (root.isEmpty()) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Application data directory is unavailable");
        return {};
    }

    const QString jobDirectory = QDir(root).filePath(QUuid::createUuid().toString(QUuid::WithoutBraces));
    if (!QDir().mkpath(jobDirectory)) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Cannot create a temporary conversion directory");
        return {};
    }

    const QString destination = QDir(jobDirectory).filePath(QFileInfo(sourcePath).fileName());
    if (!AudioIrConverter::convertWav(sourcePath, destination, errorMessage)) {
        QDir(jobDirectory).removeRecursively();
        return {};
    }
    return destination;
}

bool IRWorker::decodeWav(const QString &filePath, QString *errorMessage)
{
    m_decodedWavIr.clear();
    QFile file(filePath);
    quint64 dataOffset = 0;
    quint32 dataSize = 0;
    stWavHeader header{};
    if (!file.open(QIODevice::ReadOnly)
        || !findWavChunks(file, &header, &dataOffset, &dataSize)) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Invalid or truncated RIFF/WAVE file");
        return false;
    }

    if (header.audioFormat != 1 || header.numChannels != 1
        || header.sampleRate != 48000 || header.bitsPerSample != 24
        || header.blockAlign != 3 || dataSize == 0 || dataSize % 3 != 0) {
        if (errorMessage)
            *errorMessage = QStringLiteral("IR WAV must be mono, 48 kHz, signed 24-bit PCM");
        return false;
    }

    if (static_cast<quint64>(dataSize)
        > static_cast<quint64>(std::numeric_limits<qsizetype>::max())) {
        if (errorMessage)
            *errorMessage = QStringLiteral("WAV sample data is too large for this platform");
        return false;
    }

    if (!file.seek(static_cast<qint64>(dataOffset))) {
        if (errorMessage)
            *errorMessage = QStringLiteral("Cannot seek to WAV sample data");
        return false;
    }

    m_decodedWavIr = file.read(dataSize);
    if (m_decodedWavIr.size() != static_cast<qsizetype>(dataSize)) {
        m_decodedWavIr.clear();
        if (errorMessage)
            *errorMessage = QStringLiteral("WAV sample data is truncated");
        return false;
    }

    if (errorMessage)
        errorMessage->clear();
    return true;
}

const QByteArray &IRWorker::decodedWavIr() const
{
    return m_decodedWavIr;
}

const QByteArray &IRWorker::formFileData()
{
    m_fileData.clear();
    if (m_decodedWavIr.isEmpty()
        || static_cast<quint64>(m_decodedWavIr.size())
            > (std::numeric_limits<quint32>::max() - 36ULL)) {
        return m_fileData;
    }

    const QByteArray header = makeCanonicalHeader(static_cast<quint32>(m_decodedWavIr.size()));
    if (header.size() != 44)
        return m_fileData;
    m_fileData = header;
    m_fileData.append(m_decodedWavIr);
    return m_fileData;
}

QByteArray IRWorker::trimWav(const QByteArray &wavData, quint64 maxFileSize)
{
    if (wavData.size() < 44 || wavData.left(4) != "RIFF" || wavData.mid(8, 4) != "WAVE"
        || wavData.mid(36, 4) != "data" || maxFileSize <= 44) {
        return {};
    }

    quint64 payloadBytes = qMin<quint64>(static_cast<quint64>(wavData.size() - 44),
                                         maxFileSize - 44);
    payloadBytes -= payloadBytes % 3;
    if (payloadBytes == 0)
        return {};

    QByteArray result = wavData.left(static_cast<qsizetype>(44 + payloadBytes));
    const quint32 dataSize = static_cast<quint32>(payloadBytes);
    const quint32 riffSize = dataSize + 36U;
    for (int i = 0; i < 4; ++i) {
        result[4 + i] = static_cast<char>((riffSize >> (8 * i)) & 0xffU);
        result[40 + i] = static_cast<char>((dataSize >> (8 * i)) & 0xffU);
    }
    return result;
}

QByteArray IRWorker::intToBa(quint32 value)
{
    QByteArray result;
    result.append(static_cast<char>(value & 0xffU));
    result.append(static_cast<char>((value >> 8) & 0xffU));
    result.append(static_cast<char>((value >> 16) & 0xffU));
    result.append(static_cast<char>((value >> 24) & 0xffU));
    return result;
}

QByteArray IRWorker::flatIr()
{
    QByteArray pcm;
    pcm.append(static_cast<char>(0xff));
    pcm.append(static_cast<char>(0xff));
    pcm.append(static_cast<char>(0x7f));
    pcm.append(QByteArray(256, '\0'));
    QByteArray wav = makeCanonicalHeader(static_cast<quint32>(pcm.size()));
    wav.append(pcm);
    return wav;
}

void IRWorker::saveToFile(const QByteArray &fileData)
{
    QSaveFile file(QDir(QStandardPaths::writableLocation(
        QStandardPaths::DocumentsLocation)).filePath(QStringLiteral("Pangaea-IR.wav")));
    if (file.open(QIODevice::WriteOnly) && file.write(fileData) == fileData.size())
        file.commit();
}
