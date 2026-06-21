QT += core gui widgets network sql

win32: LIBS += -lws2_32

CONFIG += c++11

lessThan(QT_MAJOR_VERSION, 5): error("The project requires Qt 5.")

TARGET = CSV_Loader_Project
TEMPLATE = app

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    customsocket.cpp \
    dbwriter.cpp \
    main.cpp \
    dataloader.cpp

HEADERS += \
    customsocket.h \
    dataloader.h \
    dbwriter.h \
    tableregistrator.h

FORMS += \
    dataloader.ui \
    dbwriter.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    README.md
