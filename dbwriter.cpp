#include "dbwriter.h"
#include "ui_dbwriter.h"
#include <QSqlError>
#include <QDebug>
#include <QHostAddress>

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
        qDebug() << db.lastError().text();
        return false;
    }

    qDebug() << "Database connected successfully";
    return true;
}


void DBWriter::onNewConnection() {
    m_clientSocket = m_server->nextPendingConnection();
    connect(m_clientSocket, &QTcpSocket::readyRead, this, &DBWriter::onReadyRead);
}

void DBWriter::onReadyRead() {
    if (!m_clientSocket) return;
    QByteArray data = m_clientSocket->readAll();
    if (data == "PING") {
        m_clientSocket->write("OK");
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
