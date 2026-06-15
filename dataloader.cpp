#include "dataloader.h"
#include "ui_dataloader.h"
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QHeaderView>
#include <QDebug>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDataStream>

DataLoader::DataLoader(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::DataLoader)
    , m_model(new QStandardItemModel(this))
    , m_socket(new QTcpSocket(this))
    , m_retryTimer(new QTimer(this))
    , m_retryCount(0)
{
    ui->setupUi(this);
    ui->tableView->setModel(m_model);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tableView->verticalHeader()->setVisible(false);

    connect(m_socket, &QTcpSocket::readyRead, this, &DataLoader::onReadyRead);
    connect(m_retryTimer, &QTimer::timeout, this, &DataLoader::onRetryTimeout);

    m_socket->connectToHost("localhost", 1234);
    m_retryTimer->start(2000);
}

DataLoader::~DataLoader()
{
    delete ui;
}

void DataLoader::onReadyRead() {
    QDataStream in(m_socket);
    in.setVersion(QDataStream::Qt_5_15);

    while (true) {
        if (m_socket->bytesAvailable() < sizeof(quint32)) break;

        QByteArray response;
        in >> response;

        if (response == "OK") {
            m_retryTimer->stop();
            m_retryCount = 0;
            qDebug() << "Server confirmed: OK";
        }
    }
}

void DataLoader::onRetryTimeout() {
    if (m_retryCount < 5) {
        m_retryCount++;
        qDebug() << "Attempt" << m_retryCount << "sending PING...";

        QByteArray block;
        QDataStream out(&block, QIODevice::WriteOnly);
        out.setVersion(QDataStream::Qt_5_15);
        out << QByteArray("PING");

        m_socket->write(block);
    } else {
        m_retryTimer->stop();
        qDebug() << "Connection failed after 5 attempts";
    }
}


void DataLoader::on_btnSelectFile_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Выберите CSV", "", "CSV Files (*.csv)");
    if (fileName.isEmpty()) return;

    m_currentTable = QFileInfo(fileName).baseName();

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) return;

    m_model->clear();
    QTextStream in(&file);
    bool isFirstLine = true;
    while (!in.atEnd()) {
        QString line = in.readLine();
        if (line.isEmpty()) continue;

        QStringList fields = line.split(";");
        if (isFirstLine) {
            QStringList cleanHeaders;
            for (const QString &h : fields) {
                cleanHeaders << h.trimmed();
            }
            m_model->setHorizontalHeaderLabels(cleanHeaders);
            isFirstLine = false;
        } else {
            QList<QStandardItem*> items;
            for (const QString& field : fields) {
                items.append(new QStandardItem(field.trimmed()));
            }
            m_model->appendRow(items);
        }
    }
    file.close();
}

void DataLoader::on_btnSend_clicked() {
    if (m_currentTable.isEmpty() || !m_socket->isOpen()) return;

    QJsonArray rowsArray;
    for (int i = 0; i < m_model->rowCount(); ++i) {
        QJsonObject rowObj;
        for (int j = 0; j < m_model->columnCount(); ++j) {
            rowObj.insert(m_model->horizontalHeaderItem(j)->text(), m_model->item(i, j)->text());
        }
        rowsArray.append(rowObj);
    }

    QJsonObject root;
    root.insert("type", "UPLOAD");
    root.insert("table", m_currentTable);
    root.insert("data", rowsArray);

    QByteArray jsonData = QJsonDocument(root).toJson();

    QByteArray block;
    QDataStream out(&block, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_15);
    out << jsonData;

    m_socket->write(block);
}