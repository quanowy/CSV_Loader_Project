#ifndef DATALOADER_H
#define DATALOADER_H

#include <QMainWindow>
#include <QStandardItemModel>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include "tableregistrator.h"
#include "customsocket.h"

QT_BEGIN_NAMESPACE
namespace Ui { class DataLoader; }
QT_END_NAMESPACE

class DataLoader : public QMainWindow
{
    Q_OBJECT

public:
    /// @brief Инициализация главного окна модуля загрузки данных
    /// @param parent Указатель на родительский виджет
    explicit DataLoader(QWidget *parent = nullptr);

    /// @brief Освобождение ресурсов и корректное завершение работы модуля
    ~DataLoader() override;

    enum MessageType {
        MsgPing = 0,
        MsgOk = 1,
        MsgUpload = 2,
        MsgExport = 3,
        MsgCsvData = 4
    };

private slots:
    /// @brief Вызов диалогового окна для выбора локального CSV-файла
    void on_btnSelectFile_clicked();

    /// @brief Формирование и отправка данных в базу данных через сокет
    void on_btnSend_clicked();

    /// @brief Отправка запроса на получение данных из конкретной таблицы БД
    void on_btnRequest_clicked();

    /// @brief Экспорт текущей таблицы из интерфейса в локальный CSV-файл
    void on_btnSaveCsv_clicked();

    /// @brief Обработка входящих пакетов данных от сервера
    void onReadyRead();

    /// @brief Обработка события таймера для повторных попыток подключения
    void onRetryTimeout();

private:
    Ui::DataLoader *ui;
    QStandardItemModel *m_model;
    QStandardItemModel *m_exportModel;
    CustomSocket *m_socket;
    QTimer *m_retryTimer;
    int m_retryCount;
    QString m_currentTable;
};

#endif