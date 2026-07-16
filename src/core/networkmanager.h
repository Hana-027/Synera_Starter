#pragma once

#include <QObject>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>

class NetworkManager : public QObject {
    Q_OBJECT
public:
    enum class Role { None, Host, Client };

    explicit NetworkManager(QObject* parent = nullptr);
    ~NetworkManager() override;

    bool host(quint16 port);
    void join(const QString& hostAddress, quint16 port);
    void disconnectFromPeer();

    bool isConnected() const;
    bool isHosting() const { return m_role == Role::Host; }
    bool isClient() const { return m_role == Role::Client; }
    Role role() const { return m_role; }

    void sendMessage(const QString& type, const QJsonObject& payload = {});

signals:
    void connected();
    void disconnected();
    void messageReceived(const QString& type, const QJsonObject& payload);
    void statusChanged(const QString& status);
    void errorOccurred(const QString& error);

private slots:
    void onNewConnection();
    void onReadyRead();
    void onSocketDisconnected();
    void onSocketError(QAbstractSocket::SocketError error);

private:
    void setSocket(QTcpSocket* socket);
    void clearSocket();

    QTcpServer* m_server{nullptr};
    QTcpSocket* m_socket{nullptr};
    QByteArray  m_buffer;
    Role        m_role{Role::None};
    quint64      m_seq{0};
};
