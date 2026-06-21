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
    , m_exportModel(new QStandardItemModel(this))
    , m_socket(new CustomSocket(this))
    , m_retryTimer(new QTimer(this))
    , m_retryCount(0)
{
    ui->setupUi(this);

    ui->tableView->setModel(m_model);
    ui->tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    ui->exportTableView->setModel(m_exportModel);
    ui->exportTableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    connect(m_socket, &CustomSocket::readyRead, this, &DataLoader::onReadyRead);
    connect(m_retryTimer, &QTimer::timeout, this, &DataLoader::onRetryTimeout);

    m_socket->connectToHost("127.0.0.1", 1234);
    m_retryTimer->start(2000);
}

DataLoader::~DataLoader() {
    delete ui;
}

void DataLoader::onReadyRead() {
    static QByteArray totalBuffer;
    totalBuffer.append(m_socket->readAll());

    QDataStream in(&totalBuffer, QIODevice::ReadOnly);
    in.setVersion(QDataStream::Qt_5_15);

    while (true) {
        in.startTransaction();
        int type = -1;
        in >> type;

        if (in.status() != QDataStream::Ok) {
            in.rollbackTransaction();
            break;
        }

        if (type == MsgOk) {
            if (!in.commitTransaction()) break;
            m_retryTimer->stop();
            m_retryCount = 0;
            qDebug() << "Связь с сервером подтверждена";
        }
        else if (type == MsgCsvData) {
            QByteArray csvData;
            in >> csvData;

            if (!in.commitTransaction()) break;

            QString fullText = QString::fromUtf8(csvData);
            QStringList lines = fullText.split("\n", Qt::SkipEmptyParts);

            if (!lines.isEmpty()) {
                m_exportModel->clear();
                for (int i = 0; i < lines.size(); ++i) {
                    QStringList fields = lines[i].split(";");
                    if (i == 0) {
                        m_exportModel->setHorizontalHeaderLabels(fields);
                    } else {
                        QList<QStandardItem*> items;
                        for (const QString& f : fields) {
                            items.append(new QStandardItem(f.trimmed()));
                        }
                        m_exportModel->appendRow(items);
                    }
                }
                QMessageBox::information(this, "Успех", "Данные из БД получены");
            }
        } else {
            in.rollbackTransaction();
            break;
        }
        totalBuffer.remove(0, in.device()->pos());
        in.device()->seek(0);
    }
}

void DataLoader::onRetryTimeout() {
    if (!m_socket->isOpen()) {
        m_socket->connectToHost("127.0.0.1", 1234);
        return;
    }

    if (m_retryCount < 5) {
        m_retryCount++;
        QByteArray block;
        QDataStream out(&block, QIODevice::WriteOnly);
        out.setVersion(QDataStream::Qt_5_15);
        out << (int)MsgPing;
        m_socket->write(block);
    } else {
        m_retryTimer->stop();
        QMessageBox::critical(this, "Ошибка", "Сервер не отвечает на PING запросы");
    }
}

void DataLoader::on_btnSelectFile_clicked() {
    QString fileName = QFileDialog::getOpenFileName(this, "Выберите CSV", "", "CSV Files (*.csv)");
    if (fileName.isEmpty()) return;

    m_currentTable = QFileInfo(fileName).baseName();
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) return;

    m_model->clear();
    QTextStream in(&file);
    bool isFirstLine = true;

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty()) continue;

        QStringList fields = line.split(";");
        if (isFirstLine) {
            QStringList headers;
            for (const QString &h : fields) {
                if (!h.trimmed().isEmpty()) headers << h.trimmed();
            }
            m_model->setHorizontalHeaderLabels(headers);
            isFirstLine = false;
        } else {
            QList<QStandardItem*> items;
            for (int i = 0; i < m_model->columnCount(); ++i) {
                items.append(new QStandardItem(i < fields.size() ? fields[i].trimmed() : ""));
            }
            m_model->appendRow(items);
        }
    }
    file.close();
}

void DataLoader::on_btnSend_clicked() {
    if (m_currentTable.isEmpty() || !m_socket->isOpen() || m_model->columnCount() == 0) return;

    QJsonArray rowsArray;
    for (int i = 0; i < m_model->rowCount(); ++i) {
        QJsonObject rowObj;
        for (int j = 0; j < m_model->columnCount(); ++j) {
            QString header = m_model->horizontalHeaderItem(j)->text();
            QString val = m_model->item(i, j)->text().trimmed();

            if (val.contains('e', Qt::CaseInsensitive)) {
                bool ok;
                double d = val.toDouble(&ok);
                if (ok) {
                    val = QString::number(static_cast<qlonglong>(d));
                }
            }

            rowObj.insert(header, val);
        }
        rowsArray.append(rowObj);
    }

    QJsonObject root;
    root.insert("table", m_currentTable);
    root.insert("data", rowsArray);

    QByteArray block;
    QDataStream out(&block, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_15);
    out << (int)MsgUpload;
    out << QJsonDocument(root).toJson();
    m_socket->write(block);
}

void DataLoader::on_btnRequest_clicked() {
    QString table = ui->lineTableName->text().trimmed();
    if (table.isEmpty()) return;

    QJsonObject root;
    root.insert("table", table);

    QByteArray block;
    QDataStream out(&block, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_15);
    out << (int)MsgExport;
    out << QJsonDocument(root).toJson();
    m_socket->write(block);
}

void DataLoader::on_btnSaveCsv_clicked() {
    if (m_exportModel->rowCount() == 0) {
        QMessageBox::warning(this, "Внимание", "Нет данных для сохранения");
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this, "Сохранить CSV", "", "CSV Files (*.csv)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;

    QTextStream out(&file);
    out.setCodec("UTF-8");

    QStringList headers;
    for (int j = 0; j < m_exportModel->columnCount(); ++j)
        headers << m_exportModel->horizontalHeaderItem(j)->text();
    out << headers.join(";") << "\n";

    for (int i = 0; i < m_exportModel->rowCount(); ++i) {
        QStringList row;
        for (int j = 0; j < m_exportModel->columnCount(); ++j) {
            QStandardItem* item = m_exportModel->item(i, j);
            row << (item ? item->text() : "");
        }
        out << row.join(";") << "\n";
    }

    file.close();
    QMessageBox::information(this, "Успех", "Файл успешно сохранен на диск!");
}