#ifndef UARTHANDLER_H
#define UARTHANDLER_H

#include <QSerialPort>

//--------------------
//ENTIRE UART CORE TT
//--------------------


static qint32 baudRate=9600;
static QString portName = "/dev/serial0";

class uartHandler : public QObject
{
    Q_OBJECT

public:
    explicit uartHandler(QObject *parent = nullptr);


private:
    QSerialPort *uartPort=nullptr;
    QByteArray buffer;


signals:
    void packetReceived(const QByteArray &payload);
    void processBuffer(QByteArray packet);


public slots:
    void start();
    void stop();
    void sendData(const QByteArray data); // called via queued connection


private slots:
    void onReadyRead();





};

#endif // UARTHANDLER_H
