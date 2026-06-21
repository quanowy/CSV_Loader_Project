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
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_DBWriter
{
public:
    QWidget *centralwidget;
    QGridLayout *gridLayout;
    QTextEdit *txtLog;
    QPushButton *btnCheckDB;
    QMenuBar *menubar;
    QStatusBar *statusbar;

    void setupUi(QMainWindow *DBWriter)
    {
        if (DBWriter->objectName().isEmpty())
            DBWriter->setObjectName(QString::fromUtf8("DBWriter"));
        DBWriter->resize(800, 600);
        centralwidget = new QWidget(DBWriter);
        centralwidget->setObjectName(QString::fromUtf8("centralwidget"));
        gridLayout = new QGridLayout(centralwidget);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        txtLog = new QTextEdit(centralwidget);
        txtLog->setObjectName(QString::fromUtf8("txtLog"));

        gridLayout->addWidget(txtLog, 0, 0, 1, 1);

        btnCheckDB = new QPushButton(centralwidget);
        btnCheckDB->setObjectName(QString::fromUtf8("btnCheckDB"));

        gridLayout->addWidget(btnCheckDB, 1, 0, 1, 1);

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
        btnCheckDB->setText(QCoreApplication::translate("DBWriter", "\320\237\321\200\320\276\320\262\320\265\321\200\320\270\321\202\321\214 \321\201\320\276\320\265\320\264\320\270\320\275\320\265\320\275\320\270\320\265 \321\201 \320\221\320\224", nullptr));
    } // retranslateUi

};

namespace Ui {
    class DBWriter: public Ui_DBWriter {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_DBWRITER_H
