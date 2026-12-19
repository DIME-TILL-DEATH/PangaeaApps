#include "audioirconverter.h"

#include <QAudioBuffer>
#include <QAudioDecoder>
#include <QAudioFormat>
#include <QDataStream>
#include <QDebug>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QUrl>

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
    stream << static_cast<quint32>(36U + pcmBytes);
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
                                  QString *errorMessage)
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
    if (destinationPath.isEmpty())
        return fail(QStringLiteral("Destination path is empty"));
    if (sourceInfo.absoluteFilePath() == destinationInfo.absoluteFilePath())
        return fail(QStringLiteral("Source and destination paths must be different"));

    QSaveFile output(destinationPath);
    if (!output.open(QIODevice::WriteOnly))
        return fail(QStringLiteral("Cannot create output WAV: %1").arg(output.errorString()));

    const QByteArray emptyHeader(44, '\0');
    if (output.write(emptyHeader) != emptyHeader.size()) {
        const QString message = QStringLiteral("Cannot initialize output WAV: %1").arg(output.errorString());
        output.cancelWriting();
        return fail(message);
    }

    QAudioFormat outputFormat;
    outputFormat.setSampleRate(static_cast<int>(kSampleRate));
    outputFormat.setChannelCount(kChannels);
    outputFormat.setSampleFormat(QAudioFormat::Int32);

    QAudioDecoder decoder;
    qInfo() << "AudioIrConverter: QT_MEDIA_BACKEND="
            << qEnvironmentVariable("QT_MEDIA_BACKEND", QStringLiteral("<default>"))
            << "QAudioDecoder::isSupported()=" << decoder.isSupported();
    decoder.setAudioFormat(outputFormat);

    QEventLoop eventLoop;
    QString conversionError;
    quint64 pcmBytes = 0;
    bool decodingFinished = false;
    bool actualFormatLogged = false;

    QObject::connect(&decoder, &QAudioDecoder::bufferReady, &eventLoop, [&] {
        if (!conversionError.isEmpty())
            return;

        const QAudioBuffer buffer = decoder.read();
        if (buffer.isValid() && !actualFormatLogged) {
            const QAudioFormat actualFormat = buffer.format();
            qInfo() << "AudioIrConverter: actual decoded buffer format:"
                    << actualFormat.sampleRate() << "Hz,"
                    << actualFormat.channelCount() << "channels, sample format enum"
                    << static_cast<int>(actualFormat.sampleFormat())
                    << ", bytes=" << buffer.byteCount();
            actualFormatLogged = true;
        }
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
        const qsizetype sampleCount = buffer.byteCount() / static_cast<int>(sizeof(qint32));
        qsizetype offset = 0;
        while (offset < sampleCount) {
            const qsizetype count = qMin(kSamplesPerWrite, sampleCount - offset);
            QByteArray packed;
            packed.reserve(static_cast<int>(count * 3));

            for (qsizetype i = 0; i < count; ++i) {
                const quint32 sample = static_cast<quint32>(toSigned24(samples[offset + i]));
                packed.append(static_cast<char>(sample & 0xff));
                packed.append(static_cast<char>((sample >> 8) & 0xff));
                packed.append(static_cast<char>((sample >> 16) & 0xff));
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


bool AudioIrConverter::runSmokeTest(QString *report)
{
    const auto fail = [report](const QString &message) {
        if (report)
            *report = QStringLiteral("AUDIO CONVERTER SMOKE TEST FAILED: %1").arg(message);
        qCritical().noquote() << message;
        return false;
    };

#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    const QString backend = qEnvironmentVariable("QT_MEDIA_BACKEND");
    if (backend.compare(QStringLiteral("ffmpeg"), Qt::CaseInsensitive) != 0)
        return fail(QStringLiteral("Mobile smoke test requires QT_MEDIA_BACKEND=ffmpeg"));
#else
    const QString backend = qEnvironmentVariable("QT_MEDIA_BACKEND",
                                                   QStringLiteral("<default>"));
#endif

    QAudioDecoder supportProbe;
    if (!supportProbe.isSupported())
        return fail(QStringLiteral("QAudioDecoder reports that decoding is unsupported"));

    QTemporaryDir directory;
    if (!directory.isValid())
        return fail(QStringLiteral("Cannot create a temporary directory in the app sandbox"));

    const QString sourcePath = directory.filePath(QStringLiteral("audio-converter-smoke-input.wav"));
    const QString destinationPath = directory.filePath(QStringLiteral("audio-converter-smoke-output.wav"));

    constexpr quint16 inputChannels = 2;
    constexpr quint32 inputSampleRate = 16000;
    constexpr quint16 inputBitsPerSample = 16;
    constexpr quint16 inputBlockAlign = inputChannels * (inputBitsPerSample / 8);
    constexpr quint32 inputFrames = 1600;
    constexpr quint32 inputDataBytes = inputFrames * inputBlockAlign;

    QFile input(sourcePath);
    if (!input.open(QIODevice::WriteOnly))
        return fail(QStringLiteral("Cannot create the generated WAV fixture: %1")
                        .arg(input.errorString()));

    QDataStream stream(&input);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.writeRawData("RIFF", 4);
    stream << quint32(36 + inputDataBytes);
    stream.writeRawData("WAVE", 4);
    stream.writeRawData("fmt ", 4);
    stream << quint32(16);
    stream << quint16(1);
    stream << inputChannels;
    stream << inputSampleRate;
    stream << quint32(inputSampleRate * inputBlockAlign);
    stream << inputBlockAlign;
    stream << inputBitsPerSample;
    stream.writeRawData("data", 4);
    stream << inputDataBytes;
    for (quint32 frame = 0; frame < inputFrames; ++frame) {
        const qint16 sample = (frame % 2 == 0) ? 12000 : -12000;
        stream << sample << sample;
    }
    input.close();

    if (stream.status() != QDataStream::Ok)
        return fail(QStringLiteral("Failed to write the generated WAV fixture"));

    QString conversionError;
    if (!convertWav(sourcePath, destinationPath, &conversionError))
        return fail(QStringLiteral("Conversion failed: %1").arg(conversionError));

    QFile output(destinationPath);
    if (!output.open(QIODevice::ReadOnly))
        return fail(QStringLiteral("Cannot reopen the converted WAV: %1").arg(output.errorString()));
    const QByteArray wav = output.readAll();
    if (wav.size() <= 44 || wav.left(4) != QByteArrayLiteral("RIFF")
        || wav.mid(8, 4) != QByteArrayLiteral("WAVE")
        || wav.mid(12, 4) != QByteArrayLiteral("fmt ")
        || wav.mid(36, 4) != QByteArrayLiteral("data"))
        return fail(QStringLiteral("Converted output has an invalid or incomplete WAV header"));

    const auto readLe16 = [&wav](qsizetype offset) {
        return static_cast<quint16>(static_cast<quint8>(wav.at(offset))
            | (static_cast<quint16>(static_cast<quint8>(wav.at(offset + 1))) << 8));
    };
    const auto readLe32 = [&wav](qsizetype offset) {
        return static_cast<quint32>(static_cast<quint8>(wav.at(offset)))
            | (static_cast<quint32>(static_cast<quint8>(wav.at(offset + 1))) << 8)
            | (static_cast<quint32>(static_cast<quint8>(wav.at(offset + 2))) << 16)
            | (static_cast<quint32>(static_cast<quint8>(wav.at(offset + 3))) << 24);
    };
    if (readLe16(22) != 1 || readLe32(24) != 48000 || readLe16(34) != 24
        || readLe32(40) != static_cast<quint32>(wav.size() - 44)
        || (wav.size() - 44) % 3 != 0)
        return fail(QStringLiteral("Output is not mono, 48 kHz, signed 24-bit PCM WAV"));

    const qsizetype outputFrames = (wav.size() - 44) / 3;
    if (qAbs(outputFrames - qsizetype(4800)) > 64)
        return fail(QStringLiteral("Unexpected converted duration: %1 frames").arg(outputFrames));

    bool hasNonZeroSample = false;
    for (qsizetype i = 44; i < wav.size(); ++i) {
        if (wav.at(i) != 0) {
            hasNonZeroSample = true;
            break;
        }
    }
    if (!hasNonZeroSample)
        return fail(QStringLiteral("Converted PCM data is silent or empty"));

    const QString success = QStringLiteral(
        "AUDIO CONVERTER SMOKE TEST PASSED: backend=%1; QAudioDecoder supported; "
        "stereo 16 kHz/16-bit WAV -> mono 48 kHz/signed 24-bit PCM WAV; "
        "%2 output frames; %3 output bytes. Inspect Qt plugin-loader logs to confirm "
        "that the FFmpeg multimedia plugin was actually loaded.")
                                .arg(backend).arg(outputFrames).arg(wav.size());
    if (report)
        *report = success;
    qInfo().noquote() << success;
    return true;
}
