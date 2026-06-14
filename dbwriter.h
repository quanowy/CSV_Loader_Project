#ifndef DBWRITER_H
#define DBWRITER_H

#include <QMainWindow>

namespace Ui {
class DBWriter;
}

class DBWriter : public QMainWindow
{
    Q_OBJECT

public:
    explicit DBWriter(QWidget *parent = nullptr);
    ~DBWriter();

private:
    Ui::DBWriter *ui;
};

#endif // DBWRITER_H
