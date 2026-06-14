#include "dbwriter.h"
#include "ui_dbwriter.h"
#include <QSqlError>
#include <QDebug>

DBWriter::DBWriter(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::DBWriter)
{
    ui->setupUi(this);
    connectToDB();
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
