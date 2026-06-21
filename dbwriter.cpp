#include "dbwriter.h"
#include "ui_dbwriter.h"
#include <QSqlError>
#include <QDebug>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSqlQuery>
#include <QDataStream>
#include <QDateTime>


DBWriter::DBWriter(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::DBWriter)
    , m_server(new QTcpServer(this))
    , m_clientSocket(nullptr)
{
    ui->setupUi(this);
    connect(m_server, &QTcpServer::newConnection, this, &DBWriter::onNewConnection);
    if (m_server->listen(QHostAddress::LocalHost, 1234)) {
        qDebug() << "Server started on port 1234";
    }

    if (connectToDB()) {
        initTableRegistry();
    }
}

DBWriter::~DBWriter()
{
    delete ui;
}

bool DBWriter::connectToDB()
{
    db = QSqlDatabase::addDatabase("QPSQL");
    db.setHostName("localhost");
    db.setDatabaseName("testdb");
    db.setUserName("postgres");
    db.setPassword("postgres");

    if (!db.open()) {
        logMessage("Ошибка БД: " + db.lastError().text());
        return false;
    }
    logMessage("Успешное подключение к PostgreSQL (testdb)");
    return true;
}


void DBWriter::onNewConnection() {
    m_clientSocket = m_server->nextPendingConnection();
    connect(m_clientSocket, &QTcpSocket::readyRead, this, &DBWriter::onReadyRead);
    connect(m_clientSocket, &QTcpSocket::disconnected, [this](){
        logMessage("Клиент отключился");
    });
    logMessage("Клиент подключился к серверу");
}

void DBWriter::onReadyRead() {
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket) socket = m_clientSocket;
    if (!socket) return;

    QDataStream in(socket);
    in.setVersion(QDataStream::Qt_5_15);

    while (true) {
        in.startTransaction();

        int type = -1;
        in >> type;

        if (in.status() != QDataStream::Ok) {
            in.rollbackTransaction();
            break;
        }

        if (type == MsgPing) {
            if (!in.commitTransaction()) break;
            logMessage("Запрос PING от DataLoader");

            QByteArray block;
            QDataStream out(&block, QIODevice::WriteOnly);
            out.setVersion(QDataStream::Qt_5_15);
            out << (int)MsgOk;

            socket->write(block);
            socket->flush();
            continue;
        }

        QByteArray jsonData;
        in >> jsonData;

        if (!in.commitTransaction()) {
            break;
        }

        QJsonDocument doc = QJsonDocument::fromJson(jsonData);
        if (doc.isNull()) {
            logMessage("Ошибка: Получен некорректный JSON");
            continue;
        }

        QJsonObject root = doc.object();
        QString tableName = root["table"].toString();

        if (type == MsgUpload) {
            logMessage("Загрузка данных в таблицу: " + tableName);

            if (tableRegistry.contains(tableName)) {
                tableRegistry[tableName]();
            }

            QJsonArray dataArray = root["data"].toArray();
            if (dataArray.isEmpty()) {
                logMessage("Ошибка: Данные в JSON пусты");
                continue;
            }

            QStringList columns = dataArray[0].toObject().keys();
            QStringList placeholders;
            for(int i = 0; i < columns.size(); ++i) placeholders << "?";

            QSqlQuery query(db);
            query.prepare(QString("INSERT INTO \"%1\" (\"%2\") VALUES (%3)")
                              .arg(tableName)
                              .arg(columns.join("\",\""))
                              .arg(placeholders.join(",")));

            db.transaction();
            bool ok = true;
            for (int i = 0; i < dataArray.size(); ++i) {
                QJsonObject row = dataArray[i].toObject();
                for (const QString &col : columns) {
                    query.addBindValue(row[col].toString());
                }
                if (!query.exec()) {
                    ok = false;
                    logMessage("Ошибка SQL: " + query.lastError().text());
                    break;
                }
            }

            if (ok && db.commit()) {
                QByteArray block;
                QDataStream out(&block, QIODevice::WriteOnly);
                out.setVersion(QDataStream::Qt_5_15);
                out << (int)MsgOk;
                socket->write(block);
                socket->flush();
                logMessage("Данные успешно сохранены в " + tableName);
            } else {
                db.rollback();
                logMessage("Ошибка: Транзакция БД отменена");
            }
        }
        else if (type == MsgExport) {
            logMessage("Запрос экспорта: " + tableName);

            QStringList columns;
            QSqlQuery colQuery(db);
            colQuery.prepare("SELECT column_name FROM information_schema.columns "
                             "WHERE table_name = :t ORDER BY ordinal_position");
            colQuery.bindValue(":t", tableName.toLower());

            if (colQuery.exec()) {
                while (colQuery.next()) columns << colQuery.value(0).toString();
            }

            if (columns.isEmpty()) {
                logMessage("Ошибка: Колонки таблицы " + tableName + " не найдены");
                continue;
            }

            QString csvContent = columns.join(";") + "\n";
            QSqlQuery dataQuery(db);

            if (dataQuery.exec(QString("SELECT * FROM \"%1\"").arg(tableName))) {
                int count = 0;
                while (dataQuery.next()) {
                    QStringList row;
                    for (int i = 0; i < columns.size(); ++i) {
                        row << dataQuery.value(i).toString();
                    }
                    csvContent += row.join(";") + "\n";
                    count++;
                }

                QByteArray block;
                QDataStream out(&block, QIODevice::WriteOnly);
                out.setVersion(QDataStream::Qt_5_15);
                out << (int)MsgCsvData;
                out << csvContent.toUtf8();

                socket->write(block);
                socket->flush();
                logMessage("Экспорт выполнен. Отправлено строк: " + QString::number(count));
            } else {
                logMessage("Ошибка SELECT: " + dataQuery.lastError().text());
            }
        }
    }
}



void DBWriter::logMessage(const QString &msg) {
    ui->txtLog->append(QDateTime::currentDateTime().toString("hh:mm:ss") + " - " + msg);
}


void DBWriter::on_btnCheckDB_clicked() {
    if (db.isOpen()) {
        logMessage("Соединение активно");
    } else {
        connectToDB();
    }
}




void DBWriter::initTableRegistry()
{
    tableRegistry["kadr_2_7"] = [this]() {
        TableRegistrator reg;
        reg.init("kadr_2_7");
        reg.addField("_t_sev", FieldType::Int64);
        reg.addField("time", FieldType::Int64);
        reg.addField("nmb", FieldType::Int64);
        reg.addField("size", FieldType::Int64);
        reg.addField("order", FieldType::Int64);
        reg.addField("direction", FieldType::Int64);
        reg.createIfNotExists();
    };

    tableRegistry["kadr_5_3"] = [this]() {
        TableRegistrator reg;
        reg.init("kadr_5_3");
        reg.addField("_t_sev", FieldType::Int64);
        reg.addField("range", FieldType::Double);
        reg.addField("t_progn", FieldType::Double);
        reg.addField("dTzs", FieldType::Double);
        reg.addField("nKO", FieldType::Int64);
        reg.addField("ind_sec", FieldType::Int64);
        reg.addField("indMsg", FieldType::Int64);
        reg.addField("num_req", FieldType::Int64);
        reg.addField("base_t", FieldType::Int64);
        reg.addField("TEpr", FieldType::Int64);
        reg.addField("num_wait", FieldType::Int64);
        reg.addField("SbrosKO", FieldType::Int64);
        reg.addField("prTempDo", FieldType::Int64);
        reg.addField("prior", FieldType::Int64);
        reg.addField("newKO", FieldType::Int64);
        reg.addField("nki", FieldType::Int64);
        reg.addField("ki", FieldType::Int64);
        reg.createIfNotExists();
    };

    tableRegistry["kadr_6_9"] = [this]() {
        TableRegistrator reg;
        reg.init("kadr_6_9");
        reg.addField("_t_sev", FieldType::Int64);
        reg.addField("Nko", FieldType::Int64);
        reg.addField("TP", FieldType::Double);
        reg.addField("motive", FieldType::Int64);
        reg.addField("dtSbros", FieldType::Int64);
        reg.addField("time_sbros", FieldType::Int64);
        reg.addField("VO", FieldType::Int64);
        reg.addField("Kizm", FieldType::Int64);
        reg.addField("Kzs", FieldType::Int64);
        reg.addField("Ai", FieldType::Int64);
        reg.addField("Ndoob", FieldType::Int64);
        reg.addField("cmb_index", FieldType::Int64);
        reg.addField("Nas", FieldType::Int64);
        reg.addField("IDbeg", FieldType::Int64);
        reg.addField("ID", FieldType::Int64);
        reg.addField("nim", FieldType::Int64);
        reg.createIfNotExists();
    };

    tableRegistry["kadr_12_1"] = [this]() {
        TableRegistrator reg;
        reg.init("kadr_12_1");
        reg.addField("_t_sev", FieldType::Int64);
        reg.addField("Nko", FieldType::Int64);
        reg.addField("L:R", FieldType::Double);
        reg.addField("L:e", FieldType::Double);
        reg.addField("L:b", FieldType::Double);
        reg.addField("Snr", FieldType::Double);
        reg.addField("Tau", FieldType::Int64);
        reg.createIfNotExists();
    };

    tableRegistry["kadr_21_4"] = [this]() {
        TableRegistrator reg;
        reg.init("kadr_21_4");
        reg.addField("_t_sev", FieldType::Int64);
        reg.addField("numobj", FieldType::Int64);
        reg.addField("a0EntryTime x", FieldType::Double);
        reg.addField("a0EntryTime y", FieldType::Double);
        reg.addField("a0EntryTime z", FieldType::Double);
        reg.addField("a1EntryTime x", FieldType::Double);
        reg.addField("a1EntryTime y", FieldType::Double);
        reg.addField("a1EntryTime z", FieldType::Double);
        reg.addField("a0ExitTime x", FieldType::Double);
        reg.addField("a0ExitTime y", FieldType::Double);
        reg.addField("a0ExitTime z", FieldType::Double);
        reg.addField("a1ExitTime x", FieldType::Double);
        reg.addField("a1ExitTime y", FieldType::Double);
        reg.addField("a1ExitTime z", FieldType::Double);
        reg.createIfNotExists();
    };
}

