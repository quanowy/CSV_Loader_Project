#include "dataloader.h"
#include "ui_dataloader.h"
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QHeaderView>

DataLoader::DataLoader(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::DataLoader)
    , m_model(new QStandardItemModel(this))
{
    ui->setupUi(this);
    ui->tableView->setModel(m_model);
    ui->tableView->setAlternatingRowColors(true);
    ui->tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tableView->verticalHeader()->setVisible(false);
}

DataLoader::~DataLoader()
{
    delete ui;
}

void DataLoader::on_btnSelectFile_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(this, "Выберите CSV файл", "", "CSV Files (*.csv)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) return;

    m_model->clear();
    QTextStream in(&file);

    bool isFirstLine = true;
    while (!in.atEnd()) {
        QString line = in.readLine();
        const QStringList fields = line.split(";");

        if (isFirstLine) {
            m_model->setHorizontalHeaderLabels(fields);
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
