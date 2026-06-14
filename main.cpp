#include "dataloader.h"
#include "dbwriter.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    DataLoader loader;
    loader.show();

    DBWriter writer;
    writer.show();

    return a.exec();
}
