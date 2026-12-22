#include "presetfx.h"

#include <QDebug>

PresetFx::PresetFx(AbstractDevice *ownerDevice)
    : m_ownerDevice{ownerDevice}
{
    presetVersion = 3;
}

PresetAbstract& PresetFx::operator=(const PresetAbstract& preset)
{
    if(&preset != this)
    {
        const PresetFx* fxPreset = dynamic_cast<const PresetFx*>(&preset);
        if(fxPreset)
        {
            m_bankNumber = fxPreset->m_bankNumber;
            m_presetNumber = fxPreset->m_presetNumber;
            presetData = fxPreset->presetData;

            m_ownerDevice = fxPreset->m_ownerDevice;
            m_presetName = fxPreset->m_presetName;
            m_presetComment = fxPreset->m_presetComment;

            m_ir1Name = fxPreset->ir1Name();
            m_ir2Name = fxPreset->ir2Name();

            memcpy(controller, fxPreset->controller, sizeof(controller_fx_t) * ControllersCount);
        }
    }
    return *this;
}

modules_data_fx_t PresetFx::charsToPresetData(const QByteArray &ba)
{
    modules_data_fx_t presetData{};
    constexpr qsizetype expectedHexSize = sizeof(modules_data_fx_t) * 2;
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

QByteArray PresetFx::presetDataToChars(const modules_data_fx_t &presetData)
{
    quint8 buffer[sizeof(modules_data_fx_t)];
    memcpy(buffer, &presetData, sizeof(modules_data_fx_t));
    QByteArray baData;

    for(int i=0; i < sizeof(modules_data_fx_t);  i++)
    {
        QByteArray tempBa = QString().setNum(buffer[i], 16).toUtf8();

        if(tempBa.size() == 1) tempBa.push_front("0");
        baData.append(tempBa);
    }
    return baData;
}


 void PresetFx::setActiveModules(const QByteArray& ba)
{
     // m_activeModules.clear();
    memset(&presetData, 0, 14);

     if(ba.size() < 14)
     {
        qWarning() << __FUNCTION__ << "Switches size to small";
        return;
     }

     if(ba.at(13) ==  QString("1").toUtf8().front()) presetData.switches.resonance_filter = 1;
     if(ba.at(11) ==  QString("1").toUtf8().front()) presetData.switches.gate = 1;
     if(ba.at(12) ==  QString("1").toUtf8().front()) presetData.switches.compressor = 1;
     if(ba.at(10) ==  QString("1").toUtf8().front()) presetData.switches.preamp = 1;
     if(ba.at(0) ==  QString("1").toUtf8().front()) presetData.switches.amp = 1;
     if(ba.at(1) ==  QString("1").toUtf8().front()) presetData.switches.cab = 1;
     if(ba.at(2) ==  QString("1").toUtf8().front()) presetData.switches.eq = 1;
     if(ba.at(4) ==  QString("1").toUtf8().front()) presetData.switches.phaser = 1;
     if(ba.at(5) ==  QString("1").toUtf8().front()) presetData.switches.flanger = 1;
     if(ba.at(6) ==  QString("1").toUtf8().front()) presetData.switches.chorus = 1;
     if(ba.at(3) ==  QString("1").toUtf8().front()) presetData.switches.delay = 1;
     if(ba.at(7) ==  QString("1").toUtf8().front()) presetData.switches.early_reflections = 1;
     if(ba.at(8) ==  QString("1").toUtf8().front()) presetData.switches.reverb = 1;
     if(ba.at(9) ==  QString("1").toUtf8().front()) presetData.switches.tremolo = 1;
}

QStringList PresetFx::strActiveModules() const
{
    QStringList strList;

    if(presetData.switches.resonance_filter) strList.append("RF");
    if(presetData.switches.gate) strList.append("GT");
    if(presetData.switches.compressor) strList.append("CM");
    if(presetData.switches.preamp) strList.append("PR");
    if(presetData.switches.amp) strList.append("PA");
    if(presetData.switches.cab) strList.append("IR");
    if(presetData.switches.eq) strList.append("EQ");
    if(presetData.switches.phaser) strList.append("PH");
    if(presetData.switches.flanger) strList.append("FL");
    if(presetData.switches.chorus) strList.append("CH");
    if(presetData.switches.delay) strList.append("DL");
    if(presetData.switches.early_reflections) strList.append("ER");
    if(presetData.switches.reverb) strList.append("RV");
    if(presetData.switches.tremolo) strList.append("TR");

    return strList;
}

void PresetFx::setPresetData(const modules_data_fx_t &newPresetData)
{
    presetData = newPresetData;
}
