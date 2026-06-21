#ifndef CUSTOMSOCKET_H
#define CUSTOMSOCKET_H

#include <QObject>
#include <QSocketNotifier>
#include <QByteArray>
#include <winsock2.h>
#include <ws2tcpip.h>

class CustomSocket : public QObject {
    Q_OBJECT
public:
    /// @brief Конструктор класса для работы с системными сокетами
    /// @param parent Указатель на родительский объект QObject
    explicit CustomSocket(QObject *parent = nullptr);

    /// @brief Деструктор, обеспечивающий закрытие дескрипторов и очистку ресурсов
    ~CustomSocket();

    /// @brief Установка соединения с удаленным узлом по заданному адресу и порту
    /// @param host Строка с сетевым адресом хоста
    /// @param port Номер целевого порта
    /// @return Логическое значение: true в случае успеха, false при ошибке
    bool connectToHost(const QString &host, int port);

     /// @brief Принудительное закрытие текущего соединения и освобождение ресурсов
    void disconnectFromHost();

    /// @brief Передача массива данных через установленное соединение
    /// @param data Набор байтов для отправки
    /// @return Количество фактически переданных байтов
    qint64 write(const QByteArray &data);

    /// @brief Считывание всех доступных данных из приемного буфера сокета
    /// @return Массив байтов, полученных из сети
    QByteArray readAll();

    /// @brief Проверка текущего состояния сокета
    /// @return true, если сокет открыт и дескриптор валиден
    bool isOpen() const { return m_socket != INVALID_SOCKET; }

signals:
     /// @brief Сигнал, информирующий о наличии новых данных для чтения
    void readyRead();

    /// @brief Сигнал, подтверждающий успешное установление соединения
    void connected();

private slots:
    void onHandleRead();

private:
    SOCKET m_socket = INVALID_SOCKET;
    QSocketNotifier *m_notifier = nullptr;
};

#endif
