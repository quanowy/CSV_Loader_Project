#ifndef DATALOADER_H
#define DATALOADER_H

#include <QMainWindow>
#include <QStandardItemModel>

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

private:
    Ui::DataLoader *ui;
    QStandardItemModel *m_model;
};
#endif // DATALOADER_H
