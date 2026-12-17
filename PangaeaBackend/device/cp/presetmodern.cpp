#include "presetmodern.h"

#include <QDebug>
#include <QStandardPaths>
#include <limits>

#include "abstractdevice.h"

PresetModern::PresetModern(AbstractDevice *owner)
    : m_ownerDevice{owner}
{
    presetVersion = 2;
}

PresetModern::~PresetModern()
{

}

PresetAbstract& PresetModern::operator=(const PresetAbstract& preset)
{
    // *this = preset;
    if(&preset != this)
    {
        const PresetModern* modernPreset = dynamic_cast<const PresetModern*>(&preset);
        if(modernPreset)
        {
            m_bankNumber = modernPreset->m_bankNumber;
            m_presetNumber = modernPreset->m_presetNumber;
            presetData = modernPreset->presetData;
            irFile = modernPreset->irFile;
            m_ownerDevice = modernPreset->m_ownerDevice;
            m_presetName = modernPreset->m_presetName;
        }
    }
    return *this;
}

preset_data_cpmodern_t PresetModern::charsToPresetData(const QByteArray &ba)
{
    preset_data_cpmodern_t presetData{};
    constexpr qsizetype expectedHexSize = sizeof(preset_data_cpmodern_t) * 2;
    if (ba.size() != expectedHexSize) {
        qWarning() << Q_FUNC_INFO << "Invalid preset data length:" << ba.size()
                   << "expected:" << expectedHexSize;
        return presetData;
    }

    const QByteArray rawData = QByteArray::fromHex(ba);
    if (rawData.size() != static_cast<qsizetype>(sizeof(presetData))) {
        qWarning() << Q_FUNC_INFO << "Invalid decoded preset data length:" << rawData.size();
        return presetData;
    }

    memcpy(&presetData, rawData.constData(), sizeof(presetData));
    return presetData;
}

QByteArray PresetModern::presetDataToChars(const preset_data_cpmodern_t &presetData)
{
    quint8 buffer[sizeof(preset_data_cpmodern_t)];
    memcpy(buffer, &presetData, sizeof(preset_data_cpmodern_t));
    QByteArray baData;

    for(int i=0; i < sizeof(preset_data_cpmodern_t);  i++)
    {
        QByteArray tempBa = QString().setNum(buffer[i], 16).toUtf8();

        if(tempBa.size() == 1) tempBa.push_front("0");
        baData.append(tempBa);
    }
    return baData;
}

bool PresetModern::exportData(const QString& pathToExport, const QByteArray& wavData)
{
    QFile presetFile(pathToExport);
    qInfo() << "Choosen path:" << pathToExport;

    if(presetFile.open(QIODevice::WriteOnly))
    {
        QByteArray fileData;

        fileData.append(presetHeaderId.header.toUtf8());
        fileData.append(presetHeaderId.versionId.toUtf8());
        fileData.append(presetVersion);

        save_data_cpmodern_t saveData{0};
        QByteArray baPresetName = m_presetName.toUtf8();
        baPresetName.truncate(static_cast<qsizetype>(sizeof(saveData.name)));
        memcpy(&saveData.name, baPresetName.data(), baPresetName.size());
        memcpy(&saveData.parametersData, &presetData, sizeof(preset_data_cpmodern_t));

        QByteArray rawData;
        char buffer[sizeof(save_data_cpmodern_t)];
        memcpy(buffer, &saveData, sizeof(save_data_cpmodern_t));
        rawData.append(buffer, sizeof(save_data_cpmodern_t));

        if (!writePresetChunk(fileData, presetHeaderId.dataId, rawData)
            || !writePresetChunk(fileData, presetHeaderId.irNameId, irFile.irName().toUtf8())
            || !writePresetChunk(fileData, presetHeaderId.irDataId, wavData)) {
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
    return false;
}

bool PresetModern::importData(const QString& filePath, QByteArray& loadedWavData)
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
            qDebug() << "This is not pangaea preset file";
            return false;
        }

        pos = fileData.indexOf(presetHeaderId.versionId.toUtf8());
        if (pos < 0 || pos + presetHeaderId.versionId.size() >= fileData.size()) {
            qWarning() << "Preset version field is missing or truncated";
            return false;
        }

        quint8 importedPresetVersion = fileData.at(pos + presetHeaderId.versionId.size());
        QByteArray rawData = readPresetChunck(fileData, presetHeaderId.dataId);
        if(importedPresetVersion == presetVersion)
        {
            if (rawData.size() != static_cast<qsizetype>(sizeof(save_data_cpmodern_t))) {
                qWarning() << "Modern preset data chunk has an invalid size:" << rawData.size();
                return false;
            }

            save_data_cpmodern_t imporetedSaveData{};
            memcpy(&imporetedSaveData, rawData.data(), sizeof(save_data_cpmodern_t));
            const QByteArray presetNameData(imporetedSaveData.name,
                                            static_cast<qsizetype>(sizeof(imporetedSaveData.name)));
            const qsizetype nameEnd = presetNameData.indexOf('\0');
            m_presetName = QString::fromUtf8(presetNameData.constData(),
                                             nameEnd < 0 ? presetNameData.size() : nameEnd);
            memcpy(&presetData, &imporetedSaveData.parametersData, sizeof(preset_data_cpmodern_t));
        }
        else
        {
            constexpr qsizetype expectedLegacyHexSize = sizeof(preset_data_cplegacy_t) * 2;
            if (rawData.size() != expectedLegacyHexSize) {
                qWarning() << "Legacy preset data chunk has an invalid size:" << rawData.size()
                           << "expected:" << expectedLegacyHexSize;
                return false;
            }

            const QByteArray decodedData = QByteArray::fromHex(rawData);
            if (decodedData.size() != static_cast<qsizetype>(sizeof(preset_data_cplegacy_t))) {
                qWarning() << "Decoded legacy preset data has an invalid size:" << decodedData.size();
                return false;
            }

            m_presetName.clear();
            preset_data_cplegacy_t importedPresetData{};
            memcpy(&importedPresetData, decodedData.constData(), sizeof(importedPresetData));
            presetData = HardwarePresetCPModern::convertLegacyToModern(importedPresetData);
        }
        irFile.setIrName(readPresetChunck(fileData, presetHeaderId.irNameId));
        irFile.setIrLinkPath("ir_library/");
        loadedWavData = readPresetChunck(fileData, presetHeaderId.irDataId);
        return true;
    }
    else
    {
        qDebug() << "Can' open file: " << presetFile.fileName();
        return false;
    }
    return false;
}

bool PresetModern::writePresetChunk(QByteArray &fileData, QString &chunkName, const QByteArray &chunkData)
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

QByteArray PresetModern::readPresetChunck(const QByteArray &fileData, QString &chunkName)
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

quint8 PresetModern::getPresetFlatNumber() const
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

bool PresetModern::isIrEnabled() const
{
    return presetData.cab_sim_on;
}

void PresetModern::setIsIrEnabled(bool newIsIrEnabled)
{
    presetData.cab_sim_on = newIsIrEnabled;
}
