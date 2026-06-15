#ifndef DATALOADER_H
#define DATALOADER_H

#include <QMainWindow>
#include <QStandardItemModel>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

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

private:
    Ui::DataLoader *ui;
    QStandardItemModel *m_model;
    QTcpSocket *m_socket;
    QTimer *m_retryTimer;
    int m_retryCount;
};
#endif // DATALOADER_H
