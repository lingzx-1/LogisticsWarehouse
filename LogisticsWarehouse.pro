QT += core gui widgets sql network printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    app/database/dashboarddao.cpp \
    app/database/databasemanager.cpp \
    app/database/inventorydao.cpp \
    app/database/logdao.cpp \
    app/database/productdao.cpp \
    app/widgets/dashboardwidget.cpp \
    app/widgets/inventorywidget.cpp \
    app/widgets/logwidget.cpp \
    app/widgets/productwidget.cpp \
    app/widgets/rfidsimulatorwidget.cpp \
    app/workers/rfidscanworker.cpp \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    app/database/dashboarddao.h \
    app/database/databasemanager.h \
    app/database/inventorydao.h \
    app/database/logdao.h \
    app/database/productdao.h \
    app/widgets/dashboardwidget.h \
    app/widgets/inventorywidget.h \
    app/widgets/logwidget.h \
    app/widgets/productwidget.h \
    app/widgets/rfidsimulatorwidget.h \
    app/workers/rfidscanworker.h \
    mainwindow.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
