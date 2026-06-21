#ifndef DBWRITER_H
#define DBWRITER_H

#include <QMainWindow>
#include <QSqlDatabase>
#include <QMap>
#include <functional>
#include <QTcpServer>
#include <QTcpSocket>
#include "tableregistrator.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class DBWriter;
}
QT_END_NAMESPACE

class DBWriter : public QMainWindow
{
    Q_OBJECT

public:
    explicit DBWriter(QWidget *parent = nullptr);
    ~DBWriter();

private slots:
    void onNewConnection();
    void onReadyRead();
    void on_btnCheckDB_clicked();

private:
    Ui::DBWriter *ui;
    QSqlDatabase db;
    QMap<QString, std::function<void()>> tableRegistry;
    QTcpServer *m_server;
    QTcpSocket *m_clientSocket;
    bool connectToDB();
    void initTableRegistry();
    QByteArray m_buffer;
    void logMessage(const QString &msg);
};

#endif // DBWRITER_H

