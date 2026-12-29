#include "abstractmockdevice.h"

#include <QDebug>
#include <QThread>

AbstractMockDevice::AbstractMockDevice(QObject *parent)
    : QObject{parent}
{
    m_parser.disableFullEndMode();
}

void AbstractMockDevice::writeToDevice(const QByteArray &data)
{
    Q_ASSERT(QThread::currentThread() == thread());
    m_parser.parseNewData(data);
}

