#pragma once

// A tiny HTTP server for tests, on 127.0.0.1 and a free port. Each path
// answers what the test sets (status, body, optional delay); /events stays
// open as an event stream, and send_event() writes an event to every open
// stream. hits() counts the requests per path (without the query string).

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

// No Q_OBJECT: it has no signals, and a header-only class is not moc'ed.
class fake_server : public QObject
{
public:
    struct answer_t {
        int status = 200;
        QByteArray body;
        QByteArray content_type = "application/json";
    };

    explicit fake_server(QObject *parent = nullptr)
        : QObject(parent)
    {
        connect(&m_server, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *s = m_server.nextPendingConnection())
                connect(s, &QTcpSocket::readyRead, this, [this, s] { on_read(s); });
        });
        m_server.listen(QHostAddress::LocalHost, 0);
    }

    QString url() const { return QStringLiteral("http://127.0.0.1:%1").arg(m_server.serverPort()); }

    // The next answers for path, used in order; the last one repeats.
    void set(const QString &path, const QList<answer_t> &answers) { m_answers[path] = answers; }
    void set(const QString &path, int status, const QByteArray &body) { set(path, {answer_t{status, body}}); }

    int hits(const QString &path) const { return m_hits.value(path); }

    void send_event(const QByteArray &name)
    {
        for (const QPointer<QTcpSocket> &s : std::as_const(m_streams))
            if (s)
                s->write("event: " + name + "\ndata: {}\n\n");
    }

    // Closes every open event stream (the server "goes away").
    void drop_streams()
    {
        for (const QPointer<QTcpSocket> &s : std::as_const(m_streams))
            if (s)
                s->disconnectFromHost();
        m_streams.clear();
    }

private:
    void on_read(QTcpSocket *s)
    {
        QByteArray &buf = m_buffers[s];
        buf += s->readAll();
        const qsizetype end = buf.indexOf("\r\n\r\n");
        if (end < 0)
            return;
        const QList<QByteArray> request_line = buf.left(buf.indexOf("\r\n")).split(' ');
        m_buffers.remove(s);
        if (request_line.size() < 2)
            return;
        QString path = QString::fromLatin1(request_line.at(1));
        path = path.left(path.indexOf(QLatin1Char('?')) < 0 ? path.size() : path.indexOf(QLatin1Char('?')));
        m_hits[path] += 1;

        if (path == QLatin1String("/events") && !m_answers.contains(path)) {
            s->write("HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\nCache-Control: no-cache\r\n\r\n: hello\n\n");
            m_streams << s;
            return;
        }
        answer_t a{404, R"({"error":{"code":"not_found"}})"};
        QList<answer_t> &list = m_answers[path];
        if (!list.isEmpty())
            a = list.size() > 1 ? list.takeFirst() : list.first();
        s->write("HTTP/1.1 " + QByteArray::number(a.status) + " X\r\nContent-Type: " + a.content_type
                 + "\r\nContent-Length: " + QByteArray::number(a.body.size()) + "\r\nConnection: close\r\n\r\n" + a.body);
        s->disconnectFromHost();
    }

    QTcpServer m_server;
    QHash<QString, QList<answer_t>> m_answers;
    QHash<QString, int> m_hits;
    QHash<QTcpSocket *, QByteArray> m_buffers;
    QList<QPointer<QTcpSocket>> m_streams;
};
