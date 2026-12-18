#include "audioirconverter.h"

#include <QDataStream>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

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
    QCOMPARE(readLe32(wav, 40), static_cast<quint32>(wav.size() - 44));
    QVERIFY((wav.size() - 44) % 3 == 0);

    const qsizetype outputFrames = (wav.size() - 44) / 3;
    QVERIFY(qAbs(outputFrames - 4800) <= 64);

    bool hasNonZeroSampleByte = false;
    for (qsizetype i = 44; i < wav.size(); ++i) {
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

QTEST_GUILESS_MAIN(TestAudioIrConverter)
#include "tst_audioirconverter.moc"
