/********************************************************************************
** Form generated from reading UI file 'dataloader.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_DATALOADER_H
#define UI_DATALOADER_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_DataLoader
{
public:
    QWidget *centralwidget;
    QMenuBar *menubar;
    QStatusBar *statusbar;

    void setupUi(QMainWindow *DataLoader)
    {
        if (DataLoader->objectName().isEmpty())
            DataLoader->setObjectName(QString::fromUtf8("DataLoader"));
        DataLoader->resize(800, 600);
        centralwidget = new QWidget(DataLoader);
        centralwidget->setObjectName(QString::fromUtf8("centralwidget"));
        DataLoader->setCentralWidget(centralwidget);
        menubar = new QMenuBar(DataLoader);
        menubar->setObjectName(QString::fromUtf8("menubar"));
        menubar->setGeometry(QRect(0, 0, 800, 26));
        DataLoader->setMenuBar(menubar);
        statusbar = new QStatusBar(DataLoader);
        statusbar->setObjectName(QString::fromUtf8("statusbar"));
        DataLoader->setStatusBar(statusbar);

        retranslateUi(DataLoader);

        QMetaObject::connectSlotsByName(DataLoader);
    } // setupUi

    void retranslateUi(QMainWindow *DataLoader)
    {
        DataLoader->setWindowTitle(QCoreApplication::translate("DataLoader", "DataLoader", nullptr));
    } // retranslateUi

};

namespace Ui {
    class DataLoader: public Ui_DataLoader {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_DATALOADER_H
