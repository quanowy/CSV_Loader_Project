#include "dbwriter.h"
#include "ui_dbwriter.h"

DBWriter::DBWriter(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::DBWriter)
{
    ui->setupUi(this);
}

DBWriter::~DBWriter()
{
    delete ui;
}
