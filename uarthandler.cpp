#include "uarthandler.h"

//--------------------
//ENTIRE UART CORE TG
//--------------------


uartHandler::uartHandler(QObject *parent){}


void uartHandler::start() {
    uartPort=new QSerialPort(this);
    uartPort->setPortName(portName);
    uartPort->setBaudRate(baudRate);
    uartPort->setDataBits(QSerialPort::Data8);
    uartPort->setParity(QSerialPort::NoParity);
    uartPort->setStopBits(QSerialPort::OneStop);
    uartPort->open(QIODevice::ReadWrite);

    connect(uartPort, &QSerialPort::readyRead, this, &uartHandler::onReadyRead);

}

void uartHandler::stop(){
    if (uartPort) {
        uartPort->close();
        uartPort->deleteLater();
        uartPort = nullptr;
    }
}

void uartHandler::onReadyRead(){
    buffer.append(uartPort->readAll());
    while (true) {
        int startIdx = buffer.indexOf(static_cast<char>(0xAA));
        if (startIdx < 0) {
            // No start byte yet — discard garbage, wait for more data
            buffer.clear();
            break;
        }

        // Discard any junk before the start byte
        if (startIdx > 0)
            buffer.remove(0, startIdx);

        int endIdx = buffer.indexOf(static_cast<char>(0x55), 1);
        if (endIdx < 0) {
            // End byte not received yet — wait for more bytes
            break;
        }

        // Payload is everything strictly between start and end markers
        QByteArray packet = buffer.mid(1, endIdx - 1);
        buffer.remove(0, endIdx + 1); // consume the whole frame including 0x55

        emit packetReceived(packet);

        if (!packet.isEmpty()) {
            emit processBuffer(packet);
        }
        // loop again in case multiple frames arrived in this read
    }
}

void uartHandler::sendData(const QByteArray data)
{
    if (uartPort && uartPort->isOpen()) {
        uartPort->write(data);
    }
}





