#include <QtTest>
#include <QSignalSpy>
#include <QTcpSocket>
#include "scpiserver.h"

class TestScpiServer : public QObject
{
    Q_OBJECT
private slots:
    void idn()
    {
        ScpiServer s;
        s.setIdentity("A,B,C,D");
        QCOMPARE(s.handleCommand("*IDN?"), QStringList{"A,B,C,D"});
        QCOMPARE(s.handleCommand("*opc?"), QStringList{"1"});
    }

    void measureNeedsConnectionAndData()
    {
        ScpiServer s;
        QCOMPARE(s.handleCommand("MEAS?"), QStringList{"nan"});
        QCOMPARE(s.handleCommand("SYST:ERR?"), QStringList{"-230,\"Data corrupt or stale\""});
        s.setConnected(true);
        QCOMPARE(s.handleCommand("MEAS?"), QStringList{"nan"});
        s.setLatestMeasurement(-12.3456);
        QCOMPARE(s.handleCommand("MEASure:POWer?"), QStringList{"-12.346"});
        QCOMPARE(s.handleCommand("READ?"), QStringList{"-12.346"});
        QCOMPARE(s.handleCommand("fetch?"), QStringList{"-12.346"});
        s.setLatestMeasurement(0.0);
        QCOMPARE(s.handleCommand("MEAS:POW:WATT?"), QStringList{"1.000000e-03"});
        // Disconnect invalidates data.
        s.setConnected(false);
        QCOMPARE(s.handleCommand("MEAS?"), QStringList{"nan"});
    }

    void frequencySet()
    {
        ScpiServer s;
        QSignalSpy spy(&s, &ScpiServer::frequencyRequested);
        s.handleCommand("FREQ 1000000000");
        QCOMPARE(spy.count(), 0);                       // not connected
        QCOMPARE(s.handleCommand("SYST:ERR?"), QStringList{"-200,\"Execution error\""});

        s.setConnected(true);
        s.handleCommand("SENS:FREQ 2.4GHZ");
        QCOMPARE(spy.takeLast().at(0).toULongLong(), 2400000000ULL);
        s.handleCommand("FREQ 433 MHz");
        QCOMPARE(spy.takeLast().at(0).toULongLong(), 433000000ULL);
        s.handleCommand("FREQ 1500000");               // rounds to 2 MHz
        QCOMPARE(spy.takeLast().at(0).toULongLong(), 2000000ULL);

        s.handleCommand("FREQ abc");
        QCOMPARE(spy.count(), 0);
        QCOMPARE(s.handleCommand("SYST:ERR?"), QStringList{"-224,\"Illegal parameter value\""});

        s.setFrequencyHz(915000000);
        QCOMPARE(s.handleCommand("FREQ?"), QStringList{"915000000"});
    }

    void offset()
    {
        ScpiServer s;
        s.setConnected(true);
        QSignalSpy spy(&s, &ScpiServer::offsetRequested);
        s.handleCommand("CORR:OFFS -20.5");
        QCOMPARE(spy.takeLast().at(0).toDouble(), -20.5);
        s.setOffsetDb(10);
        QCOMPARE(s.handleCommand("SENSe:CORRection:OFFSet?"), QStringList{"10"});
    }

    void compoundAndErrors()
    {
        ScpiServer s;
        s.setConnected(true);
        s.setLatestMeasurement(-1.0);
        QCOMPARE(s.handleCommand("*IDN?;MEAS?").size(), 2);
        QCOMPARE(s.handleCommand("SYST:ERR?"), QStringList{"0,\"No error\""});
        s.handleCommand("BOGUS:CMD");
        QCOMPARE(s.handleCommand("SYST:ERR?"), QStringList{"-113,\"Undefined header\""});
        s.handleCommand("BOGUS");
        s.handleCommand("*CLS");
        QCOMPARE(s.handleCommand("SYST:ERR?"), QStringList{"0,\"No error\""});
    }

    void tcpRoundTrip()
    {
        ScpiServer s;
        s.setConnected(true);
        s.setLatestMeasurement(-30.0);
        QVERIFY(s.start(0, false));
        QTcpSocket c;
        c.connectToHost(QHostAddress::LocalHost, s.port());
        // Server shares this thread: pump the event loop, never block.
        QTRY_COMPARE(c.state(), QAbstractSocket::ConnectedState);
        c.write("MEAS?\n*IDN?\n");
        QByteArray buf;
        QTRY_VERIFY_WITH_TIMEOUT((buf += c.readAll(), buf.count('\n') >= 2), 3000);
        const QList<QByteArray> lines = buf.split('\n');
        QCOMPARE(lines.value(0), QByteArray("-30.000"));
        QVERIFY(lines.value(1).startsWith("QtRfPowerMeter"));
        c.disconnectFromHost();
        s.stop();
    }
};

QTEST_MAIN(TestScpiServer)
#include "test_scpi_server.moc"
