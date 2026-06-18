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
}


void DBWriter::onReadyRead() {
    if (!m_clientSocket) return;

    m_buffer.append(m_clientSocket->readAll());

    while (true) {
        QDataStream in(&m_buffer, QIODevice::ReadOnly);
        in.setVersion(QDataStream::Qt_5_15);

        if (m_buffer.size() < sizeof(quint32)) break;

        QByteArray jsonData;
        in >> jsonData;

        if (in.status() != QDataStream::Ok) break;

        int pos = in.device()->pos();
        m_buffer.remove(0, pos);

        if (jsonData == "PING") {
            logMessage("Запрос PING от DataLoader");
            QByteArray block;
            QDataStream out(&block, QIODevice::WriteOnly);
            out.setVersion(QDataStream::Qt_5_15);
            out << QByteArray("OK");
            m_clientSocket->write(block);
            continue;
        }

        QJsonDocument doc = QJsonDocument::fromJson(jsonData);
        if (doc.isNull()) continue;

        QJsonObject root = doc.object();
        if (root["type"].toString() == "UPLOAD") {
            QString tableName = root["table"].toString();
            logMessage("Получение данных для таблицы: " + tableName);

            if (tableRegistry.contains(tableName)) {
                tableRegistry[tableName]();
            }

            QJsonArray dataArray = root["data"].toArray();
            if (dataArray.isEmpty()) return;


            QStringList columns = dataArray[0].toObject().keys();
            QStringList placeholders;
            for(int i = 0; i < columns.size(); ++i) placeholders << "?";

            QString sql = QString("INSERT INTO \"%1\" (\"%2\") VALUES (%3)")
                              .arg(tableName)
                              .arg(columns.join("\",\""))
                              .arg(placeholders.join(","));


            QSqlQuery query(db);

            if (!query.prepare(sql)) {
                logMessage("Ошибка подготовки запроса: " + query.lastError().text());
                return;
            }

            db.transaction();
            bool success = true;

            for (int i = 0; i < dataArray.size(); ++i) {
                QJsonObject row = dataArray[i].toObject();
                for (const QString &col : columns) {
                    QString valStr = row[col].toString();
                    if (valStr.contains("e") || valStr.contains("E")) {
                        query.addBindValue(valStr.toDouble());
                    } else {
                        query.addBindValue(valStr);
                    }
                }


                if (!query.exec()) {
                    logMessage("Ошибка в строке " + QString::number(i) + ": " + query.lastError().text());
                    success = false;
                    break;
                }
            }

            if (success && db.commit()) {
                QByteArray block;
                QDataStream out(&block, QIODevice::WriteOnly);
                out.setVersion(QDataStream::Qt_5_15);
                out << QByteArray("OK");
                m_clientSocket->write(block);
                logMessage("Транзакция завершена. Успешно сохранено строк: " + QString::number(dataArray.size()));
            } else {
                db.rollback();
                logMessage("Транзакция отменена из-за ошибок");
            }
        }

        if (root["type"].toString() == "EXPORT") {
            QString tableName = root["table"].toString();
            logMessage("Экспорт таблицы: " + tableName);

            // 1. Получаем список колонок
            QStringList columns;
            QSqlQuery colQuery(db);
            // ВАЖНО: имя таблицы в базе может быть в нижнем регистре
            colQuery.prepare("SELECT column_name FROM information_schema.columns "
                             "WHERE table_name = :table ORDER BY ordinal_position");
            colQuery.bindValue(":table", tableName.toLower()); // Попробуем привести к нижнему регистру

            if (colQuery.exec()) {
                while (colQuery.next()) {
                    columns << colQuery.value(0).toString();
                }
            }

            if (columns.isEmpty()) {
                logMessage("Ошибка: Колонки для " + tableName + " не найдены в метаданных.");
                continue;
            }

            logMessage("Найдено колонок: " + QString::number(columns.size()));

            // 2. Формируем CSV
            QString csvContent = columns.join(";") + "\n";
            QSqlQuery dataQuery(db);
            if (dataQuery.exec(QString("SELECT * FROM \"%1\"").arg(tableName))) {
                int rowCount = 0;
                while (dataQuery.next()) {
                    QStringList row;
                    for (int i = 0; i < columns.size(); ++i) {
                        row << dataQuery.value(i).toString();
                    }
                    csvContent += row.join(";") + "\n";
                    rowCount++;
                }

                // 3. Отправка
                QByteArray block;
                QDataStream out(&block, QIODevice::WriteOnly);
                out.setVersion(QDataStream::Qt_5_15);

                // Отправляем маркер типа и данные
                out << QByteArray("CSV_DATA");
                out << csvContent.toUtf8();

                m_clientSocket->write(block);
                logMessage("Экспорт завершен. Отправлено строк: " + QString::number(rowCount));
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
