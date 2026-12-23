#include "audioirconverter.h"
#include "irworker.h"

#include <QDataStream>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <QtConcurrent/QtConcurrent>

namespace
{
bool writeInputWav(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;

    constexpr quint16 channels = 2;
    constexpr quint32 sampleRate = 16000;
    constexpr quint16 bitsPerSample = 16;
    constexpr quint16 blockAlign = channels * (bitsPerSample / 8);
    constexpr quint32 frameCount = 1600;
    constexpr quint32 dataSize = frameCount * blockAlign;

    QDataStream stream(&file);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << quint32(36 + dataSize);
    stream.writeRawData("WAVE", 4);
    stream.writeRawData("fmt ", 4);
    stream << quint32(16);
    stream << quint16(1);
    stream << channels;
    stream << sampleRate;
    stream << quint32(sampleRate * blockAlign);
    stream << blockAlign;
    stream << bitsPerSample;
    stream.writeRawData("data", 4);
    stream << dataSize;

    for (quint32 i = 0; i < frameCount; ++i) {
        const qint16 sample = (i % 2 == 0) ? 12000 : -12000;
        stream << sample << sample;
    }

    return stream.status() == QDataStream::Ok;
}


bool writeChunkedPcm24Wav(const QString &path)
{
    QByteArray pcm;
    constexpr quint32 frames = 12000;
    pcm.reserve(static_cast<qsizetype>(frames) * 3);
    for (quint32 i = 0; i < frames; ++i) {
        const quint32 sample = static_cast<quint32>((i & 1U) ? -0x234567 : 0x234567)
            & 0x00ffffffU;
        const char bytes[3] = {
            static_cast<char>(sample & 0xffU),
            static_cast<char>((sample >> 8) & 0xffU),
            static_cast<char>((sample >> 16) & 0xffU)
        };
        pcm.append(bytes, 3);
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;

    const quint32 riffSize = 4 + 8 + 16 + 8 + 4 + 8
        + static_cast<quint32>(pcm.size());
    QDataStream stream(&file);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << riffSize;
    stream.writeRawData("WAVE", 4);
    stream.writeRawData("fmt ", 4);
    stream << quint32(16) << quint16(1) << quint16(1) << quint32(48000);
    stream << quint32(144000) << quint16(3) << quint16(24);
    stream.writeRawData("JUNK", 4);
    stream << quint32(3);
    stream.writeRawData("xyz", 3);
    stream << quint8(0);
    stream.writeRawData("data", 4);
    stream << static_cast<quint32>(pcm.size());
    stream.writeRawData(pcm.constData(), static_cast<int>(pcm.size()));
    return stream.status() == QDataStream::Ok && file.flush();
}

quint32 readLe32(const QByteArray &data, qsizetype offset)
{
    return static_cast<quint8>(data.at(offset))
        | (static_cast<quint32>(static_cast<quint8>(data.at(offset + 1))) << 8)
        | (static_cast<quint32>(static_cast<quint8>(data.at(offset + 2))) << 16)
        | (static_cast<quint32>(static_cast<quint8>(data.at(offset + 3))) << 24);
}

quint16 readLe16(const QByteArray &data, qsizetype offset)
{
    return static_cast<quint16>(static_cast<quint8>(data.at(offset))
        | (static_cast<quint16>(static_cast<quint8>(data.at(offset + 1))) << 8));
}
} // namespace

class TestAudioIrConverter final : public QObject
{
    Q_OBJECT

private slots:
    void convertsStereoPcmToMono48kSigned24();
    void rejectsNonWavInput();
    void rejectsNonWavContentWithWavExtension();
    void readsChunkedWavAndPreservesDataBeyondLegacyLimit();
    void trimsOnlyOnExplicitDeviceLimitAndKeepsCompleteFrames();
    void rejectsMalformedWav();
    void rejectsMalformedRiffChunkBoundaries();
    void convertsOnWorkerThread();
};

void TestAudioIrConverter::convertsStereoPcmToMono48kSigned24()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QString inputPath = directory.filePath(QStringLiteral("source.wav"));
    const QString outputPath = directory.filePath(QStringLiteral("converted.wav"));
    QVERIFY(writeInputWav(inputPath));

    QString error;
    QVERIFY2(AudioIrConverter::convertWav(inputPath, outputPath, &error), qPrintable(error));

    QFile output(outputPath);
    QVERIFY(output.open(QIODevice::ReadOnly));
    const QByteArray wav = output.readAll();
    QVERIFY(wav.size() > 44);
    QCOMPARE(wav.left(4), QByteArray("RIFF"));
    QCOMPARE(wav.mid(8, 4), QByteArray("WAVE"));
    QCOMPARE(readLe16(wav, 22), quint16(1));
    QCOMPARE(readLe32(wav, 24), quint32(48000));
    QCOMPARE(readLe16(wav, 34), quint16(24));
    const quint32 dataBytes = readLe32(wav, 40);
    QCOMPARE(wav.size(), 44 + static_cast<qsizetype>(dataBytes) + (dataBytes & 1U));
    QVERIFY(dataBytes % 3 == 0);

    const qsizetype outputFrames = dataBytes / 3;
    QVERIFY(qAbs(outputFrames - 4800) <= 64);

    bool hasNonZeroSampleByte = false;
    for (qsizetype i = 44; i < 44 + dataBytes; ++i) {
        if (wav.at(i) != 0) {
            hasNonZeroSampleByte = true;
            break;
        }
    }
    QVERIFY(hasNonZeroSampleByte);
}

void TestAudioIrConverter::rejectsNonWavInput()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QString inputPath = directory.filePath(QStringLiteral("source.mp3"));
    QFile input(inputPath);
    QVERIFY(input.open(QIODevice::WriteOnly));
    QCOMPARE(input.write("not a WAV"), qint64(9));
    input.close();

    QString error;
    QVERIFY(!AudioIrConverter::convertWav(inputPath,
                                           directory.filePath(QStringLiteral("out.wav")),
                                           &error));
    QVERIFY(!error.isEmpty());
}

void TestAudioIrConverter::rejectsNonWavContentWithWavExtension()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QString inputPath = directory.filePath(QStringLiteral("renamed.wav"));
    QFile input(inputPath);
    QVERIFY(input.open(QIODevice::WriteOnly));
    QCOMPARE(input.write("not actually a WAV"), qint64(18));
    input.close();

    QString error;
    QVERIFY(!AudioIrConverter::convertWav(inputPath,
                                           directory.filePath(QStringLiteral("out.wav")),
                                           &error));
    QVERIFY(error.contains(QStringLiteral("RIFF/WAVE")));
}

void TestAudioIrConverter::readsChunkedWavAndPreservesDataBeyondLegacyLimit()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QString inputPath = directory.filePath(QStringLiteral("chunked.wav"));
    QVERIFY(writeChunkedPcm24Wav(inputPath));

    const stWavHeader header = IRWorker::getFormatWav(inputPath);
    QCOMPARE(QByteArray(reinterpret_cast<const char *>(header.chunkId), 4), QByteArray("RIFF"));
    QCOMPARE(header.audioFormat, quint16(1));
    QCOMPARE(header.numChannels, quint16(1));
    QCOMPARE(header.sampleRate, quint32(48000));
    QCOMPARE(header.bitsPerSample, quint16(24));
    QCOMPARE(header.blockAlign, quint16(3));
    QCOMPARE(header.subchunk2Size, quint32(36000));

    const QString malformedCanonicalPath = directory.filePath(
        QStringLiteral("misaligned-canonical.wav"));
    QVERIFY(writeChunkedPcm24Wav(malformedCanonicalPath));
    QFile malformedCanonical(malformedCanonicalPath);
    QVERIFY(malformedCanonical.open(QIODevice::ReadWrite));
    QVERIFY(malformedCanonical.seek(32));
    QCOMPARE(malformedCanonical.write(QByteArray::fromHex("0200")), qint64(2));
    malformedCanonical.close();

    IRWorker malformedWorker;
    QString malformedError;
    QVERIFY(!malformedWorker.decodeWav(malformedCanonicalPath, &malformedError));
    QVERIFY(!malformedError.isEmpty());

    IRWorker worker;
    QString error;
    QVERIFY2(worker.decodeWav(inputPath, &error), qPrintable(error));
    QCOMPARE(worker.decodedWavIr().size(), qsizetype(36000));

    const QByteArray wav = worker.formFileData();
    QCOMPARE(wav.size(), qsizetype(36044));
    QCOMPARE(readLe32(wav, 4), quint32(36036));
    QCOMPARE(readLe32(wav, 40), quint32(36000));

    const QString convertedPath = directory.filePath(QStringLiteral("chunked-converted.wav"));
    QVERIFY2(AudioIrConverter::convertWav(inputPath, convertedPath, &error), qPrintable(error));
    QFile convertedFile(convertedPath);
    QVERIFY(convertedFile.open(QIODevice::ReadOnly));
    const QByteArray converted = convertedFile.readAll();
    QCOMPARE(readLe32(converted, 24), quint32(48000));
    QCOMPARE(readLe32(converted, 40), quint32(36000));
}

void TestAudioIrConverter::trimsOnlyOnExplicitDeviceLimitAndKeepsCompleteFrames()
{
    QByteArray wav(44, '\0');
    wav.replace(0, 4, "RIFF");
    wav.replace(8, 4, "WAVE");
    wav.replace(36, 4, "data");
    wav.append(QByteArray(36000, '\x7f'));
    wav.replace(4, 4, QByteArray::fromHex("c48c0000")); // 36036
    wav.replace(40, 4, QByteArray::fromHex("a08c0000")); // 36000

    const QByteArray trimmed = IRWorker::trimWav(wav, 2996);
    QVERIFY(!trimmed.isEmpty());
    QCOMPARE(trimmed.size(), qsizetype(2996));
    QCOMPARE(readLe32(trimmed, 4), quint32(2988));
    QCOMPARE(readLe32(trimmed, 40), quint32(2952));
    QCOMPARE((trimmed.size() - 44) % 3, 0);
    QVERIFY(IRWorker::trimWav(wav, 46).isEmpty());
}

void TestAudioIrConverter::rejectsMalformedWav()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QString inputPath = directory.filePath(QStringLiteral("malformed.wav"));
    QFile input(inputPath);
    QVERIFY(input.open(QIODevice::WriteOnly));
    QCOMPARE(input.write(QByteArray::fromHex("524946461000000057415645666d7420")), qint64(16));
    input.close();

    QString error;
    QVERIFY(!AudioIrConverter::convertWav(inputPath,
                                           directory.filePath(QStringLiteral("out.wav")),
                                           &error));
    QVERIFY(!error.isEmpty());
}

void TestAudioIrConverter::rejectsMalformedRiffChunkBoundaries()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QString validPath = directory.filePath(QStringLiteral("valid.wav"));
    QVERIFY(writeChunkedPcm24Wav(validPath));
    QFile validFile(validPath);
    QVERIFY(validFile.open(QIODevice::ReadOnly));
    const QByteArray valid = validFile.readAll();
    validFile.close();

    const auto writeLe32 = [](QByteArray &data, qsizetype offset, quint32 value) {
        for (int i = 0; i < 4; ++i)
            data[offset + i] = static_cast<char>((value >> (8 * i)) & 0xffU);
    };
    const auto writeBytes = [](const QString &path, const QByteArray &bytes) {
        QFile file(path);
        return file.open(QIODevice::WriteOnly)
            && file.write(bytes) == bytes.size()
            && file.flush();
    };

    QByteArray missingPadding = valid;
    missingPadding.remove(47, 1);
    writeLe32(missingPadding, 4, readLe32(valid, 4) - 1);
    const QString missingPaddingPath = directory.filePath(QStringLiteral("missing-padding.wav"));
    QVERIFY(writeBytes(missingPaddingPath, missingPadding));
    const stWavHeader missingPaddingHeader = IRWorker::getFormatWav(missingPaddingPath);
    QVERIFY(QByteArray(reinterpret_cast<const char *>(missingPaddingHeader.chunkId), 4)
            != QByteArray("RIFF"));

    QByteArray trailingFragment = valid;
    trailingFragment.append("JUNK", 4);
    writeLe32(trailingFragment, 4, readLe32(valid, 4) + 4);
    const QString trailingFragmentPath = directory.filePath(QStringLiteral("trailing-fragment.wav"));
    QVERIFY(writeBytes(trailingFragmentPath, trailingFragment));
    const stWavHeader trailingHeader = IRWorker::getFormatWav(trailingFragmentPath);
    QVERIFY(QByteArray(reinterpret_cast<const char *>(trailingHeader.chunkId), 4)
            != QByteArray("RIFF"));
}

void TestAudioIrConverter::convertsOnWorkerThread()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    const QString inputPath = directory.filePath(QStringLiteral("worker-source.wav"));
    const QString outputPath = directory.filePath(QStringLiteral("worker-output.wav"));
    QVERIFY(writeInputWav(inputPath));

    auto future = QtConcurrent::run([inputPath, outputPath] {
        QString error;
        const bool converted = AudioIrConverter::convertWav(inputPath, outputPath, &error);
        return qMakePair(converted, error);
    });
    future.waitForFinished();

    const auto result = future.result();
    QVERIFY2(result.first, qPrintable(result.second));

    QFile output(outputPath);
    QVERIFY(output.open(QIODevice::ReadOnly));
    const QByteArray wav = output.readAll();
    QCOMPARE(wav.left(4), QByteArray("RIFF"));
    QCOMPARE(readLe32(wav, 24), quint32(48000));
    const quint32 dataBytes = readLe32(wav, 40);
    QCOMPARE(wav.size(), 44 + static_cast<qsizetype>(dataBytes) + (dataBytes & 1U));
}

QTEST_GUILESS_MAIN(TestAudioIrConverter)
#include "tst_audioirconverter.moc"
