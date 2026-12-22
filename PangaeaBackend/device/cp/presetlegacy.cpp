#include <QDebug>
#include <QStandardPaths>
#include <limits>

#include "presetlegacy.h"

#include "abstractdevice.h"
#include "hardwareclassicpreset.h"

PresetLegacy::PresetLegacy(AbstractDevice *owner)
{
    m_ownerDevice = owner;
    m_rawData.append(sizeof(preset_data_cplegacy_t) * 2, '0');
}

PresetAbstract& PresetLegacy::operator=(const PresetAbstract& preset)
{
    // *this = preset;
    if(&preset != this)
    {
        const PresetLegacy* legacyPreset = dynamic_cast<const PresetLegacy*>(&preset);
        if(legacyPreset)
        {
            m_irName = legacyPreset->irName();
            m_bankNumber = legacyPreset->m_bankNumber;
            m_presetNumber = legacyPreset->m_presetNumber;
            m_ownerDevice = legacyPreset->m_ownerDevice;
            m_pathToExport = legacyPreset->m_pathToExport;
            m_rawData = legacyPreset->m_rawData;
            m_waveData = legacyPreset->m_waveData;
        }
    }
    return *this;
}

bool PresetLegacy::importData(QString filePath)
{
    QFile presetFile(filePath);

    if(presetFile.open(QIODevice::ReadOnly))
    {
        qDebug() << "Importing preset from:" << presetFile.fileName();

        QByteArray fileData = presetFile.readAll();
        presetFile.close();

        qsizetype pos;
        pos = fileData.indexOf(QString("PANGAEA_PRESET").toUtf8());

        if(pos == -1)
        {
            qWarning() << "This is not pangaea preset file";
            return false;
        }

        pos = fileData.indexOf(presetHeaderId.versionId.toUtf8());
        if (pos < 0 || pos + presetHeaderId.versionId.size() >= fileData.size()) {
            qWarning() << "Preset version field is missing or truncated";
            return false;
        }
        quint8 importedPresetVersion = fileData.at(pos + presetHeaderId.versionId.size());
        if(importedPresetVersion == presetVersion)
        {
            const QByteArray rawData = readPresetChunck(fileData, presetHeaderId.dataId);
            if (rawData.size() != static_cast<qsizetype>(sizeof(preset_data_cplegacy_t) * 2)) {
                qWarning() << "Legacy preset data chunk has an invalid size:" << rawData.size();
                return false;
            }
            const QByteArray decodedRawData = QByteArray::fromHex(rawData);
            if (decodedRawData.size() != static_cast<qsizetype>(sizeof(preset_data_cplegacy_t))) {
                qWarning() << "Legacy preset data chunk contains invalid hexadecimal data";
                return false;
            }
            const QByteArray irName = readPresetChunck(fileData, presetHeaderId.irNameId);
            const QByteArray waveData = readPresetChunck(fileData, presetHeaderId.irDataId);
            m_rawData = rawData;
            m_irName = irName;
            m_waveData = waveData;
            return true;
        }
        else
        {
            qWarning() << "Pangaea preset version is too high";
            return false;
        }
    }
    else
    {
        qWarning() << "Can' open file: " << presetFile.fileName();
        return false;
    }
}

QByteArray PresetLegacy::readPresetChunck(const QByteArray &fileData, QString &chunkName)
{
    const QByteArray sizeMarker = (chunkName + "_SIZE").toUtf8();
    const qsizetype sizeMarkerPos = fileData.indexOf(sizeMarker);
    if (sizeMarkerPos < 0) {
        qWarning() << "Chunk size of '" << chunkName << "' not found!";
        return {};
    }

    const qsizetype sizeFieldPos = sizeMarkerPos + sizeMarker.size();
    if (sizeFieldPos > fileData.size() - static_cast<qsizetype>(sizeof(quint32))) {
        qWarning() << "Chunk size field is truncated:" << chunkName;
        return {};
    }

    bool sizeOk = false;
    const quint32 chunkSize = fileData.mid(sizeFieldPos, sizeof(quint32)).toHex().toUInt(&sizeOk, 16);
    if (!sizeOk) {
        qWarning() << "Invalid chunk size field:" << chunkName;
        return {};
    }

    const QByteArray chunkMarker = (chunkName + "_CHUNK").toUtf8();
    const qsizetype chunkMarkerPos = fileData.indexOf(chunkMarker, sizeFieldPos + sizeof(quint32));
    if (chunkMarkerPos < 0) {
        qWarning() << "Chunk '" << chunkName << "' not found!";
        return {};
    }

    const qsizetype chunkDataPos = chunkMarkerPos + chunkMarker.size();
    if (chunkDataPos > fileData.size()
        || static_cast<quint64>(chunkSize) > static_cast<quint64>(fileData.size() - chunkDataPos)) {
        qWarning() << "Chunk data is truncated:" << chunkName;
        return {};
    }

    return fileData.mid(chunkDataPos, static_cast<qsizetype>(chunkSize));
}

bool PresetLegacy::exportData()
{
    QFile presetFile(m_pathToExport);
    qDebug() << "Choosen path:" << m_pathToExport;

    if(presetFile.open(QIODevice::WriteOnly))
    {
        qDebug() << "Exporting preset to:" << presetFile.fileName();

        QByteArray fileData;

        fileData.clear();
        fileData.append(presetHeaderId.header.toUtf8());
        fileData.append(presetHeaderId.versionId.toUtf8());
        fileData.append(presetVersion);

        QByteArray baIrName = m_irName.toUtf8();
        if (!writePresetChunk(fileData, presetHeaderId.dataId, m_rawData)
            || !writePresetChunk(fileData, presetHeaderId.irNameId, baIrName)
            || !writePresetChunk(fileData, presetHeaderId.irDataId, m_waveData)) {
            qWarning() << "Preset export contains a chunk larger than the file format supports";
            return false;
        }

        presetFile.write(fileData);
        presetFile.close();
        return true;
    }
    else
    {
        qDebug() << "Can' open file: " << presetFile.fileName();
        return false;
    }
}

bool PresetLegacy::writePresetChunk(QByteArray &fileData, QString &chunkName, const QByteArray &chunkData)
{
    if (static_cast<quint64>(chunkData.size()) > std::numeric_limits<quint32>::max()) {
        return false;
    }

    QByteArray baChunkIdSize = QString(chunkName + "_SIZE").toUtf8();
    QByteArray baChunkId = QString(chunkName + "_CHUNK").toUtf8();

    fileData.append(baChunkIdSize);

    const quint32 chunkSize = static_cast<quint32>(chunkData.size());
    QByteArray baChunkSize(reinterpret_cast<const char*>(&chunkSize), sizeof(quint32));
    std::reverse(baChunkSize.begin(), baChunkSize.end());
    fileData.append(baChunkSize);

    fileData.append(baChunkId);
    fileData.append(chunkData);
    return true;
}

quint8 PresetLegacy::calcPresetFlatIndex(DeviceType deviceType, quint8 bankNumber, quint8 presetNumber)
{
    if(deviceType==DeviceType::LEGACY_CP100 || (deviceType==DeviceType::LEGACY_CP100PA))
        return bankNumber*10 + presetNumber;
    else
        return (bankNumber<<4) + presetNumber;
}

// quint8 PresetLegacy::getPresetFlatIndex() const
// {
//     // return calcPresetFlatIndex(m_ownerDevice->deviceType(), m_bankNumber, m_presetNumber);
//     return 0;
// }

quint8 PresetLegacy::getPresetFlatNumber() const
{
    quint16 maxBank;

    if(m_ownerDevice == nullptr)
    {
        qWarning() << __FUNCTION__ << "Owner device doesn't set. Using default maxBank=16";
        maxBank = 4;
    }
    else
    {
        maxBank = m_ownerDevice->maxBankCount();
    }
    return m_bankNumber*maxBank + m_presetNumber;
}

bool PresetLegacy::isIrEnabled() const
{
    int result = m_rawData.at(17)-'0';
    return result;
}

void PresetLegacy::setIsIrEnabled(bool newIsIrEnabled)
{
    char resCh = newIsIrEnabled ? '1' : '0';
    QByteArray tmpBa;
    tmpBa.append(resCh);
    m_rawData.replace(17, 1, tmpBa);
}

void PresetLegacy::clearWavData()
{
    m_waveData.clear();
    m_irName.clear();
}

void PresetLegacy::setPathToExport(const QString &newPathToExport)
{
    m_pathToExport = newPathToExport;
}

void PresetLegacy::setWaveData(const QByteArray &newWaveData)
{
    m_waveData = newWaveData;
}

void PresetLegacy::setRawData(const QByteArray &newRawData)
{
    m_rawData = newRawData;
}
