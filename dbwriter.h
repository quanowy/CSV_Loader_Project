#ifndef DBWRITER_H
#define DBWRITER_H

#include <QMainWindow>
#include <QSqlDatabase>


QT_BEGIN_NAMESPACE
namespace Ui {
class DBWriter;
}
QT_END_NAMESPACE

class DBWriter : public QMainWindow
{
    Q_OBJECT

public:
    explicit DBWriter(QWidget *parent = nullptr);
    ~DBWriter();

private:
    Ui::DBWriter *ui;
    QSqlDatabase db;
    bool connectToDB();
};

#endif // DBWRITER_H
