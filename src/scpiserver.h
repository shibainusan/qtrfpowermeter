#ifndef SCPISERVER_H
#define SCPISERVER_H

#include <QObject>
#include <QList>
#include <QPair>
#include <QStringList>

class QTcpServer;
class QTcpSocket;

// Minimal SCPI-over-raw-TCP (line oriented, newline terminated) front end.
//
// The server holds no device logic: MainWindow pushes state in via
// setLatestMeasurement()/setFrequencyHz()/... and receives requests via
// the *Requested signals. handleCommand() is pure so it can be unit
// tested without sockets.
//
// Supported (case-insensitive, short or long mnemonic forms):
//   *IDN?  *OPC?  *CLS  *RST (ignored)
//   MEASure[:POWer]?  READ?  FETCh?        -> power in dBm
//   MEASure:POWer:WATT?                    -> power in W
//   [SENSe:]FREQuency <Hz|n KHZ|MHZ|GHZ>   / FREQuency?
//   [SENSe:]CORRection:OFFSet <dB>         / OFFSet?
//   SYSTem:ERRor?  SYSTem:VERSion?
// Multiple commands may be separated by ';'.
class ScpiServer : public QObject
{
    Q_OBJECT
public:
    explicit ScpiServer(QObject *parent = nullptr);

    // Binds to loopback unless allowRemote is true. Returns false and
    // sets errorString() on failure.
    bool start(quint16 port, bool allowRemote);
    void stop();
    bool isListening() const;
    quint16 port() const;
    QString errorString() const { return m_lastError; }

    // State pushed by the GUI thread.
    void setIdentity(const QString &idn) { m_idn = idn; }
    void setConnected(bool c) { m_connected = c; if (!c) m_hasMeasurement = false; }
    void setLatestMeasurement(double dbm);
    void setFrequencyHz(quint64 hz) { m_freqHz = hz; }
    void setOffsetDb(double db) { m_offsetDb = db; }

    // Processes one input line (may contain ';' separated commands).
    // Returns the response lines (without terminators).
    QStringList handleCommand(const QString &line);

signals:
    void frequencyRequested(quint64 hz);
    void offsetRequested(double db);
    void clientCountChanged(int count);

private slots:
    void onNewConnection();

private:
    QString execute(const QString &cmd, bool &hasReply);
    void pushError(int code, const QString &msg);
    static bool parseFrequency(const QString &arg, quint64 &hz);

    QTcpServer *m_server;
    QList<QTcpSocket *> m_clients;
    QString m_lastError;
    QString m_idn = QStringLiteral("QtRfPowerMeter,SCPI,0,1.0");
    bool m_connected = false;
    bool m_hasMeasurement = false;
    double m_dbm = 0.0;
    quint64 m_freqHz = 0;
    double m_offsetDb = 0.0;
    QList<QPair<int, QString>> m_errors;
};

#endif // SCPISERVER_H
