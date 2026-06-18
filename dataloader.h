#ifndef DATALOADER_H
#define DATALOADER_H

#include <QMainWindow>
#include <QStandardItemModel>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

QT_BEGIN_NAMESPACE
namespace Ui {
class DataLoader;
}
QT_END_NAMESPACE

class DataLoader : public QMainWindow
{
    Q_OBJECT

public:
    explicit DataLoader(QWidget *parent = nullptr);
    ~DataLoader() override;

private slots:
    void on_btnSelectFile_clicked();
    void onReadyRead();
    void onRetryTimeout();
    void on_btnSend_clicked();
    void on_btnRequest_clicked();

private:
    Ui::DataLoader *ui;
    QStandardItemModel *m_model;
    QStandardItemModel *m_exportModel;
    QTcpSocket *m_socket;
    QTimer *m_retryTimer;
    int m_retryCount;
    QString m_currentTable;
};
#endif // DATALOADER_H
