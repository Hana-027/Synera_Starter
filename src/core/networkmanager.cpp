#include "core/networkmanager.h"

#include <QJsonDocument>
#include <QJsonParseError>

NetworkManager::NetworkManager(QObject* parent)
    : QObject(parent)
{
}

NetworkManager::~NetworkManager() {
    disconnectFromPeer();
}

bool NetworkManager::host(quint16 port) {
    disconnectFromPeer();
    m_role = Role::Host;
    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &NetworkManager::onNewConnection);
    if (!m_server->listen(QHostAddress::Any, port)) {
        const QString err = m_server->errorString();
        emit errorOccurred(err);
        emit statusChanged(QString::fromUtf8("创建房间失败：%1").arg(err));
        m_server->deleteLater();
        m_server = nullptr;
        m_role = Role::None;
        return false;
    }
    emit statusChanged(QString::fromUtf8("房间已创建，监听端口 %1，等待玩家加入...").arg(port));
    return true;
}

void NetworkManager::join(const QString& hostAddress, quint16 port) {
    disconnectFromPeer();
    m_role = Role::Client;
    auto* socket = new QTcpSocket(this);
    setSocket(socket);
    emit statusChanged(QString::fromUtf8("正在连接 %1:%2 ...").arg(hostAddress).arg(port));
    socket->connectToHost(hostAddress, port);
}

void NetworkManager::disconnectFromPeer() {
    if (m_server) {
        m_server->close();
        m_server->deleteLater();
        m_server = nullptr;
    }
    if (m_socket) {
        disconnect(m_socket, nullptr, this, nullptr);
        m_socket->disconnectFromHost();
        if (m_socket->state() != QAbstractSocket::UnconnectedState)
            m_socket->waitForDisconnected(50);
        m_socket->deleteLater();
        m_socket = nullptr;
    }
    m_buffer.clear();
    m_role = Role::None;
}

bool NetworkManager::isConnected() const {
    return m_socket && m_socket->state() == QAbstractSocket::ConnectedState;
}

void NetworkManager::sendMessage(const QString& type, const QJsonObject& payload) {
    if (!isConnected()) return;
    QJsonObject root;
    root["type"] = type;
    root["seq"] = QString::number(++m_seq);
    root["payload"] = payload;
    const QByteArray line = QJsonDocument(root).toJson(QJsonDocument::Compact) + '\n';
    m_socket->write(line);
    m_socket->flush();
}

void NetworkManager::onNewConnection() {
    if (!m_server) return;
    QTcpSocket* socket = m_server->nextPendingConnection();
    if (!socket) return;
    if (m_socket) {
        socket->write(QJsonDocument(QJsonObject{{"type", "error"}, {"payload", QJsonObject{{"message", QString::fromUtf8("房间已满")}}}}).toJson(QJsonDocument::Compact) + '\n');
        socket->disconnectFromHost();
        socket->deleteLater();
        return;
    }
    setSocket(socket);
    emit connected();
    emit statusChanged(QString::fromUtf8("玩家已加入，局域网连接成功。"));
}

void NetworkManager::onReadyRead() {
    if (!m_socket) return;
    m_buffer += m_socket->readAll();
    int newline = -1;
    while ((newline = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray line = m_buffer.left(newline).trimmed();
        m_buffer.remove(0, newline + 1);
        if (line.isEmpty()) continue;

        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(line, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            emit errorOccurred(QString::fromUtf8("收到无法解析的网络消息"));
            continue;
        }
        const QJsonObject root = doc.object();
        const QString type = root.value("type").toString();
        const QJsonObject payload = root.value("payload").toObject();
        if (!type.isEmpty())
            emit messageReceived(type, payload);
    }
}

void NetworkManager::onSocketDisconnected() {
    emit disconnected();
    emit statusChanged(QString::fromUtf8("局域网连接已断开。"));
    clearSocket();
}

void NetworkManager::onSocketError(QAbstractSocket::SocketError) {
    if (!m_socket) return;
    const QString err = m_socket->errorString();
    emit errorOccurred(err);
    emit statusChanged(QString::fromUtf8("网络错误：%1").arg(err));
}

void NetworkManager::setSocket(QTcpSocket* socket) {
    if (m_socket && m_socket != socket)
        clearSocket();
    m_socket = socket;
    m_buffer.clear();
    connect(m_socket, &QTcpSocket::readyRead, this, &NetworkManager::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &NetworkManager::onSocketDisconnected);
    connect(m_socket, &QTcpSocket::connected, this, [this]{
        emit connected();
        emit statusChanged(QString::fromUtf8("局域网连接成功。"));
    });
    connect(m_socket, &QTcpSocket::errorOccurred, this, &NetworkManager::onSocketError);
}

void NetworkManager::clearSocket() {
    if (!m_socket) return;
    disconnect(m_socket, nullptr, this, nullptr);
    m_socket->deleteLater();
    m_socket = nullptr;
    m_buffer.clear();
}
