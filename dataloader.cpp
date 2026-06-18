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
#include <QMessageBox>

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

    m_exportModel = new QStandardItemModel(this);
    ui->exportTableView->setModel(m_exportModel);
    ui->exportTableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->exportTableView->setAlternatingRowColors(true);
}

DataLoader::~DataLoader()
{
    delete ui;
}

void DataLoader::onReadyRead() {
    QDataStream in(m_socket);
    in.setVersion(QDataStream::Qt_5_15);

    while (true) {
        in.startTransaction();
        
        QByteArray type;
        in >> type; 
        
        if (!in.commitTransaction()) {
            break; 
        }
        
        
        if (type == "OK") {
        
            m_retryTimer->stop();
            m_retryCount = 0;
            qDebug() << "Сервер подтвердил получение: OK";
        }
        // Замените блок обработки CSV_DATA в dataloader.cpp:
        else if (type == "CSV_DATA") {
            QByteArray csvData;
            in >> csvData;

            QString fullText = QString::fromUtf8(csvData);
            // Используем флаг Qt::SkipEmptyParts для совместимости
            QStringList lines = fullText.split("\n", Qt::SkipEmptyParts);

            if (lines.isEmpty()) return;

            m_exportModel->clear();

            for (int i = 0; i < lines.size(); ++i) {
                QStringList fields = lines[i].split(";");
                if (i == 0) {
                    m_exportModel->setHorizontalHeaderLabels(fields);
                } else {
                    QList<QStandardItem*> items;
                    for (const QString& field : fields) {
                        items.append(new QStandardItem(field.trimmed()));
                    }
                    m_exportModel->appendRow(items);
                }
            }

            // Сохранение в файл (тот же код, что был ранее)
            QString savePath = QFileDialog::getSaveFileName(this, "Сохранить CSV", "", "CSV Files (*.csv)");
            if (!savePath.isEmpty()) {
                QFile file(savePath);
                if (file.open(QIODevice::WriteOnly)) {
                    file.write(csvData);
                    file.close();
                }
            }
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

void DataLoader::on_btnRequest_clicked() {
    QString table = ui->lineTableName->text().trimmed();

    if (table.isEmpty()) {
        QMessageBox::warning(this, "Внимание", "Введите имя таблицы для экспорта");
        return;
    }

    QJsonObject root;
    root.insert("type", "EXPORT");
    root.insert("table", table);

    QByteArray block;
    QDataStream out(&block, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_15);
    out << QByteArray("EXPORT");
    out << QJsonDocument(root).toJson();
    m_socket->write(block);
}