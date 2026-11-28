#include "scpiserver.h"

#include <QHostAddress>
#include <QRegularExpression>
#include <QTcpServer>
#include <QTcpSocket>
#include <cmath>

namespace {
constexpr int kMaxLineBytes = 4096;

// True if token matches mnemonic in short or long form, e.g.
// matches("MEAS","MEASure") and matches("MEASURE","MEASure").
bool matches(const QString &token, const QString &mnemonic)
{
    QString shortForm;
    for (QChar c : mnemonic) {
        if (c.isUpper() || c.isDigit()) shortForm += c;
    }
    const QString t = token.toUpper();
    return t == shortForm || t == mnemonic.toUpper();
}

QStringList segments(const QString &header)
{
    QString h = header;
    if (h.startsWith(':')) h.remove(0, 1);
    return h.split(':', Qt::SkipEmptyParts);
}
} // namespace

ScpiServer::ScpiServer(QObject *parent)
    : QObject(parent), m_server(new QTcpServer(this))
{
    connect(m_server, &QTcpServer::newConnection, this, &ScpiServer::onNewConnection);
}

bool ScpiServer::start(quint16 port, bool allowRemote)
{
    stop();
    const QHostAddress addr = allowRemote ? QHostAddress(QHostAddress::Any)
                                          : QHostAddress(QHostAddress::LocalHost);
    if (!m_server->listen(addr, port)) {
        m_lastError = m_server->errorString();
        return false;
    }
    m_lastError.clear();
    return true;
}

void ScpiServer::stop()
{
    const QList<QTcpSocket *> clients = m_clients;
    for (QTcpSocket *s : clients) {
        s->disconnectFromHost();
    }
    if (m_server->isListening()) m_server->close();
}

bool ScpiServer::isListening() const { return m_server->isListening(); }
quint16 ScpiServer::port() const { return m_server->serverPort(); }

void ScpiServer::setLatestMeasurement(double dbm)
{
    m_dbm = dbm;
    m_hasMeasurement = true;
}

void ScpiServer::onNewConnection()
{
    while (QTcpSocket *s = m_server->nextPendingConnection()) {
        m_clients.append(s);
        emit clientCountChanged(m_clients.size());
        connect(s, &QTcpSocket::readyRead, this, [this, s]() {
            while (s->canReadLine()) {
                const QByteArray raw = s->readLine(kMaxLineBytes + 1);
                const QString line = QString::fromLatin1(raw).trimmed();
                if (line.isEmpty()) continue;
                const QStringList replies = handleCommand(line);
                for (const QString &r : replies) {
                    s->write(r.toLatin1() + '\n');
                }
            }
            if (s->bytesAvailable() > kMaxLineBytes) {   // unterminated flood
                s->disconnectFromHost();
            }
        });
        connect(s, &QTcpSocket::disconnected, this, [this, s]() {
            m_clients.removeAll(s);
            s->deleteLater();
            emit clientCountChanged(m_clients.size());
        });
    }
}

void ScpiServer::pushError(int code, const QString &msg)
{
    if (m_errors.size() < 20) m_errors.append(qMakePair(code, msg));
}

bool ScpiServer::parseFrequency(const QString &arg, quint64 &hz)
{
    static const QRegularExpression re(
        QStringLiteral("^\\s*([+-]?[0-9]*\\.?[0-9]+(?:[eE][+-]?[0-9]+)?)\\s*(HZ|KHZ|MHZ|GHZ)?\\s*$"),
        QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch m = re.match(arg);
    if (!m.hasMatch()) return false;
    double v = m.captured(1).toDouble();
    const QString u = m.captured(2).toUpper();
    if (u == "KHZ") v *= 1e3;
    else if (u == "MHZ") v *= 1e6;
    else if (u == "GHZ") v *= 1e9;
    if (!(v > 0) || v > 1e12) return false;
    hz = static_cast<quint64>(std::llround(v));
    return true;
}

QStringList ScpiServer::handleCommand(const QString &line)
{
    QStringList out;
    const QStringList parts = line.split(';', Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        bool hasReply = false;
        const QString r = execute(part.trimmed(), hasReply);
        if (hasReply) out << r;
    }
    return out;
}

QString ScpiServer::execute(const QString &cmd, bool &hasReply)
{
    hasReply = false;
    if (cmd.isEmpty()) return QString();

    static const QRegularExpression ws("\\s");
    const int sp = cmd.indexOf(ws);
    QString header = (sp < 0 ? cmd : cmd.left(sp));
    const QString arg = (sp < 0 ? QString() : cmd.mid(sp + 1).trimmed());
    const bool query = header.endsWith('?');
    if (query) header.chop(1);

    const QStringList seg = segments(header);
    if (seg.isEmpty()) { pushError(-102, "Syntax error"); return QString(); }

    auto reply = [&](const QString &s) { hasReply = true; return s; };

    // --- IEEE 488.2 common commands ---
    const QString first = seg.first().toUpper();
    if (first == "*IDN") {
        if (!query) { pushError(-113, "Undefined header"); return QString(); }
        return reply(m_idn);
    }
    if (first == "*OPC") return query ? reply("1") : QString();
    if (first == "*CLS") { m_errors.clear(); return QString(); }
    if (first == "*RST") return QString();

    // Strip optional SENSe prefix.
    QStringList s = seg;
    if (s.size() > 1 && matches(s.first(), "SENSe")) s.removeFirst();

    // --- Measurement ---
    if (matches(s.first(), "MEASure") || matches(s.first(), "READ") || matches(s.first(), "FETCh")) {
        if (!query) { pushError(-113, "Undefined header"); return QString(); }
        bool watt = false;
        for (int i = 1; i < s.size(); ++i) {
            if (matches(s[i], "POWer") || matches(s[i], "DBM")) continue;
            if (matches(s[i], "WATT")) { watt = true; continue; }
            pushError(-113, "Undefined header");
            return QString();
        }
        if (!m_connected || !m_hasMeasurement) {
            pushError(-230, "Data corrupt or stale");
            return reply("nan");
        }
        return reply(watt ? QString::number(std::pow(10.0, m_dbm / 10.0) / 1000.0, 'e', 6)
                          : QString::number(m_dbm, 'f', 3));
    }

    // --- Frequency ---
    if (matches(s.first(), "FREQuency") && s.size() == 1) {
        if (query) return reply(QString::number(m_freqHz));
        quint64 hz = 0;
        if (!parseFrequency(arg, hz)) { pushError(-224, "Illegal parameter value"); return QString(); }
        if (!m_connected) { pushError(-200, "Execution error"); return QString(); }
        // Device granularity is 1 MHz.
        hz = (hz + 500000ULL) / 1000000ULL * 1000000ULL;
        if (hz == 0) { pushError(-222, "Data out of range"); return QString(); }
        m_hasMeasurement = false;               // stale until the next sample
        emit frequencyRequested(hz);
        return QString();
    }

    // --- Offset ---
    if (matches(s.first(), "CORRection") && s.size() == 2 && matches(s[1], "OFFSet")) {
        if (query) return reply(QString::number(m_offsetDb, 'g', 10));
        bool ok = false;
        const double v = arg.toDouble(&ok);
        if (!ok || !std::isfinite(v)) { pushError(-224, "Illegal parameter value"); return QString(); }
        if (!m_connected) { pushError(-200, "Execution error"); return QString(); }
        m_hasMeasurement = false;
        emit offsetRequested(v);
        return QString();
    }

    // --- System ---
    if (matches(s.first(), "SYSTem") && s.size() == 2 && query) {
        if (matches(s[1], "ERRor")) {
            if (m_errors.isEmpty()) return reply("0,\"No error\"");
            const QPair<int, QString> e = m_errors.takeFirst();
            return reply(QString("%1,\"%2\"").arg(e.first).arg(e.second));
        }
        if (matches(s[1], "VERSion")) return reply("1999.0");
    }

    pushError(-113, "Undefined header");
    return QString();
}
