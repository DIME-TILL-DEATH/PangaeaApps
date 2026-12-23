#include "audioirconverter.h"

#include <QAudioBuffer>
#include <QAudioDecoder>
#include <QAudioFormat>
#include <QDataStream>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QUrl>

#include <atomic>
#include <limits>

namespace
{
constexpr quint32 kSampleRate = 48000;
constexpr quint16 kChannels = 1;
constexpr quint16 kBitsPerSample = 24;
constexpr quint16 kBlockAlign = kChannels * (kBitsPerSample / 8);
constexpr quint32 kByteRate = kSampleRate * kBlockAlign;
constexpr quint64 kMaxPcmBytes = std::numeric_limits<quint32>::max() - 36ULL;
constexpr qsizetype kSamplesPerWrite = 4096;

QString decoderError(const QAudioDecoder &decoder)
{
    const QString message = decoder.errorString();
    return message.isEmpty() ? QStringLiteral("WAV decoding failed") : message;
}

QByteArray makeWavHeader(quint32 pcmBytes)
{
    QByteArray header;
    header.reserve(44);

    QDataStream stream(&header, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << static_cast<quint32>(36U + pcmBytes + (pcmBytes & 1U));
    stream.writeRawData("WAVE", 4);
    stream.writeRawData("fmt ", 4);
    stream << quint32(16);
    stream << quint16(1); // WAVE_FORMAT_PCM
    stream << kChannels;
    stream << kSampleRate;
    stream << kByteRate;
    stream << kBlockAlign;
    stream << kBitsPerSample;
    stream.writeRawData("data", 4);
    stream << pcmBytes;

    return stream.status() == QDataStream::Ok && header.size() == 44
        ? header
        : QByteArray{};
}

qint32 toSigned24(qint32 sample)
{
    // QAudioFormat::Int32 is signed PCM. Scale 32-bit full scale to 24-bit
    // with symmetric rounding, avoiding overflow for INT32_MIN.
    const qint64 wideSample = sample;
    const qint64 scaled = wideSample >= 0
        ? (wideSample + 128) / 256
        : -((-wideSample + 128) / 256);
    return static_cast<qint32>(qBound<qint64>(qint64(-8388608), scaled, qint64(8388607)));
}
} // namespace

bool AudioIrConverter::convertWav(const QString &sourcePath,
                                  const QString &destinationPath,
                                  QString *errorMessage,
                                  const std::atomic_bool *cancelRequested)
{
    const auto fail = [errorMessage](const QString &message) {
        if (errorMessage)
            *errorMessage = message;
        return false;
    };

    const QFileInfo sourceInfo(sourcePath);
    const QFileInfo destinationInfo(destinationPath);
    if (!sourceInfo.exists() || !sourceInfo.isFile())
        return fail(QStringLiteral("Source WAV file does not exist"));
    if (sourceInfo.suffix().compare(QStringLiteral("wav"), Qt::CaseInsensitive) != 0)
        return fail(QStringLiteral("Only WAV input files are supported"));
    {
        QFile sourceFile(sourceInfo.absoluteFilePath());
        if (!sourceFile.open(QIODevice::ReadOnly))
            return fail(QStringLiteral("Cannot open source WAV: %1").arg(sourceFile.errorString()));
        const QByteArray riffHeader = sourceFile.read(12);
        if (riffHeader.size() != 12 || riffHeader.left(4) != QByteArrayLiteral("RIFF")
            || riffHeader.mid(8, 4) != QByteArrayLiteral("WAVE")) {
            return fail(QStringLiteral("Input file is not a valid RIFF/WAVE file"));
        }
    }
    if (destinationPath.isEmpty())
        return fail(QStringLiteral("Destination path is empty"));
    if (sourceInfo.absoluteFilePath() == destinationInfo.absoluteFilePath())
        return fail(QStringLiteral("Source and destination paths must be different"));
    if (cancelRequested && cancelRequested->load())
        return fail(QStringLiteral("Conversion cancelled"));

    QAudioDecoder decoder;
    if (!decoder.isSupported())
        return fail(QStringLiteral("QAudioDecoder is not supported by the active Qt Multimedia backend"));

    QAudioFormat outputFormat;
    outputFormat.setSampleRate(static_cast<int>(kSampleRate));
    outputFormat.setChannelCount(kChannels);
    outputFormat.setSampleFormat(QAudioFormat::Int32);
    decoder.setAudioFormat(outputFormat);

    QSaveFile output(destinationPath);
    if (!output.open(QIODevice::WriteOnly))
        return fail(QStringLiteral("Cannot create output WAV: %1").arg(output.errorString()));

    const QByteArray emptyHeader(44, '\0');
    if (output.write(emptyHeader) != emptyHeader.size()) {
        const QString message = QStringLiteral("Cannot initialize output WAV: %1").arg(output.errorString());
        output.cancelWriting();
        return fail(message);
    }

    QEventLoop eventLoop;
    QString conversionError;
    quint64 pcmBytes = 0;
    bool decodingFinished = false;

    QObject::connect(&decoder, &QAudioDecoder::bufferReady, &eventLoop, [&] {
        if (!conversionError.isEmpty())
            return;
        if (cancelRequested && cancelRequested->load()) {
            conversionError = QStringLiteral("Conversion cancelled");
            decoder.stop();
            eventLoop.quit();
            return;
        }

        const QAudioBuffer buffer = decoder.read();
        if (!buffer.isValid() || buffer.byteCount() <= 0
            || buffer.format().sampleFormat() != QAudioFormat::Int32
            || buffer.format().channelCount() != 1
            || buffer.format().sampleRate() != static_cast<int>(kSampleRate)
            || buffer.byteCount() % static_cast<int>(sizeof(qint32)) != 0) {
            conversionError = QStringLiteral("Decoder returned an unexpected audio format");
            decoder.stop();
            eventLoop.quit();
            return;
        }

        const auto *samples = buffer.constData<qint32>();
        if (!samples) {
            conversionError = QStringLiteral("Decoder returned an empty sample buffer");
            decoder.stop();
            eventLoop.quit();
            return;
        }

        const qsizetype sampleCount = buffer.byteCount() / static_cast<int>(sizeof(qint32));
        qsizetype offset = 0;
        while (offset < sampleCount) {
            if (cancelRequested && cancelRequested->load()) {
                conversionError = QStringLiteral("Conversion cancelled");
                decoder.stop();
                eventLoop.quit();
                return;
            }

            const qsizetype count = qMin(kSamplesPerWrite, sampleCount - offset);
            QByteArray packed;
            packed.reserve(static_cast<int>(count * 3));

            for (qsizetype i = 0; i < count; ++i) {
                const quint32 sample = static_cast<quint32>(toSigned24(samples[offset + i]));
                packed.append(static_cast<char>(sample & 0xffU));
                packed.append(static_cast<char>((sample >> 8) & 0xffU));
                packed.append(static_cast<char>((sample >> 16) & 0xffU));
            }

            if (pcmBytes + static_cast<quint64>(packed.size()) > kMaxPcmBytes) {
                conversionError = QStringLiteral("Decoded WAV exceeds the RIFF/WAVE 32-bit size limit");
                decoder.stop();
                eventLoop.quit();
                return;
            }

            if (output.write(packed) != packed.size()) {
                conversionError = QStringLiteral("Cannot write output WAV: %1").arg(output.errorString());
                decoder.stop();
                eventLoop.quit();
                return;
            }

            pcmBytes += static_cast<quint64>(packed.size());
            offset += count;
        }
    });

    QObject::connect(&decoder, &QAudioDecoder::isDecodingChanged, &eventLoop,
                     [&eventLoop, &decodingFinished](bool isDecoding) {
        if (!isDecoding) {
            decodingFinished = true;
            eventLoop.quit();
        }
    });

    QObject::connect(&decoder, qOverload<QAudioDecoder::Error>(&QAudioDecoder::error),
                     &eventLoop, [&] {
        conversionError = decoderError(decoder);
        eventLoop.quit();
    });

    decoder.setSource(QUrl::fromLocalFile(sourceInfo.absoluteFilePath()));
    decoder.start();
    if (!decodingFinished && conversionError.isEmpty())
        eventLoop.exec();

    if (decoder.isDecoding())
        decoder.stop();

    if (!conversionError.isEmpty()) {
        output.cancelWriting();
        return fail(conversionError);
    }
    if (decoder.error() != QAudioDecoder::NoError) {
        output.cancelWriting();
        return fail(decoderError(decoder));
    }
    if (!decodingFinished || pcmBytes == 0) {
        output.cancelWriting();
        return fail(QStringLiteral("WAV decoder produced no audio data"));
    }

    if ((pcmBytes & 1U) != 0U) {
        const char padding = '\\0';
        if (output.write(&padding, 1) != 1) {
            const QString message = QStringLiteral("Cannot pad output WAV: %1").arg(output.errorString());
            output.cancelWriting();
            return fail(message);
        }
    }

    const QByteArray header = makeWavHeader(static_cast<quint32>(pcmBytes));
    if (header.size() != 44 || !output.seek(0) || output.write(header) != header.size()
        || !output.commit()) {
        const QString message = QStringLiteral("Cannot finalize output WAV: %1").arg(output.errorString());
        output.cancelWriting();
        return fail(message);
    }

    if (errorMessage)
        errorMessage->clear();
    return true;
}
