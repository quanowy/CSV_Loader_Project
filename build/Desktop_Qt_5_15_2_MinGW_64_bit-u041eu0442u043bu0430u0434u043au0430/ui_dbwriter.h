/********************************************************************************
** Form generated from reading UI file 'dbwriter.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_DBWRITER_H
#define UI_DBWRITER_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_DBWriter
{
public:
    QWidget *centralwidget;
    QMenuBar *menubar;
    QStatusBar *statusbar;

    void setupUi(QMainWindow *DBWriter)
    {
        if (DBWriter->objectName().isEmpty())
            DBWriter->setObjectName(QString::fromUtf8("DBWriter"));
        DBWriter->resize(800, 600);
        centralwidget = new QWidget(DBWriter);
        centralwidget->setObjectName(QString::fromUtf8("centralwidget"));
        DBWriter->setCentralWidget(centralwidget);
        menubar = new QMenuBar(DBWriter);
        menubar->setObjectName(QString::fromUtf8("menubar"));
        menubar->setGeometry(QRect(0, 0, 800, 26));
        DBWriter->setMenuBar(menubar);
        statusbar = new QStatusBar(DBWriter);
        statusbar->setObjectName(QString::fromUtf8("statusbar"));
        DBWriter->setStatusBar(statusbar);

        retranslateUi(DBWriter);

        QMetaObject::connectSlotsByName(DBWriter);
    } // setupUi

    void retranslateUi(QMainWindow *DBWriter)
    {
        DBWriter->setWindowTitle(QCoreApplication::translate("DBWriter", "MainWindow", nullptr));
    } // retranslateUi

};

namespace Ui {
    class DBWriter: public Ui_DBWriter {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_DBWRITER_H
