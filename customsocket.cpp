#include "customsocket.h"
#include <QDebug>

CustomSocket::CustomSocket(QObject *parent) : QObject(parent) {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
}

CustomSocket::~CustomSocket() {
    disconnectFromHost();
    WSACleanup();
}

bool CustomSocket::connectToHost(const QString &host, int port) {
    disconnectFromHost();

    m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_socket == INVALID_SOCKET) return false;

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr(host.toLatin1().constData());
    addr.sin_port = htons(port);

    qDebug() << "[CustomSocket] Пытаюсь соединиться с" << host << ":" << port;

    if (::connect(m_socket, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        qDebug() << "[CustomSocket] Ошибка соединения:" << WSAGetLastError();
        closesocket(m_socket);
        m_socket = INVALID_SOCKET;
        return false;
    }

    unsigned long mode = 1;
    ioctlsocket(m_socket, FIONBIO, &mode);

    m_notifier = new QSocketNotifier((qintptr)m_socket, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &CustomSocket::onHandleRead);

    qDebug() << "[CustomSocket] Соединение успешно установлено!";
    emit connected();
    return true;
}

void CustomSocket::disconnectFromHost() {
    if (m_socket != INVALID_SOCKET) {
        if (m_notifier) {
            m_notifier->setEnabled(false);
            delete m_notifier;
            m_notifier = nullptr;
        }
        closesocket(m_socket);
        m_socket = INVALID_SOCKET;
    }
}

qint64 CustomSocket::write(const QByteArray &data) {
    if (m_socket == INVALID_SOCKET) return -1;
    int res = send(m_socket, data.data(), data.size(), 0);
    if (res == SOCKET_ERROR) {
        qDebug() << "[CustomSocket] Ошибка записи:" << WSAGetLastError();
    }
    return res;
}

QByteArray CustomSocket::readAll() {
    QByteArray total;
    char buf[4096];
    while (true) {
        int n = recv(m_socket, buf, sizeof(buf), 0);
        if (n > 0) total.append(buf, n);
        else break;
    }
    return total;
}

void CustomSocket::onHandleRead() {
    emit readyRead();
}

