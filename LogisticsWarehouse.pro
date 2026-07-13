QT += core gui widgets sql network printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    app/database/dashboarddao.cpp \
    app/database/databasemanager.cpp \
    app/database/dberror.cpp \
    app/database/inventorydao.cpp \
    app/database/locationdao.cpp \
    app/database/logdao.cpp \
    app/database/orderdao.cpp \
    app/database/productdao.cpp \
    app/database/reportdao.cpp \
    app/database/trackingdao.cpp \
    app/database/userdao.cpp \
    app/services/appconfig.cpp \
    app/services/logisticsapiservice.cpp \
    app/services/usersession.cpp \
    app/services/waybillgenerator.cpp \
    app/widgets/aboutwidget.cpp \
    app/widgets/dashboardwidget.cpp \
    app/widgets/heatmapwidget.cpp \
    app/widgets/inventorywidget.cpp \
    app/widgets/logwidget.cpp \
    app/widgets/logindialog.cpp \
    app/widgets/locationwidget.cpp \
    app/widgets/orderwidget.cpp \
    app/widgets/productwidget.cpp \
    app/widgets/reportwidget.cpp \
    app/widgets/rfidsimulatorwidget.cpp \
    app/widgets/uikit.cpp \
    app/widgets/userwidget.cpp \
    app/workers/inventorytaskworker.cpp \
    app/workers/rfidscanworker.cpp \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    app/database/dashboarddao.h \
    app/database/databasemanager.h \
    app/database/dberror.h \
    app/database/inventorydao.h \
    app/database/locationdao.h \
    app/database/logdao.h \
    app/database/orderdao.h \
    app/database/productdao.h \
    app/database/reportdao.h \
    app/database/trackingdao.h \
    app/database/userdao.h \
    app/services/appconfig.h \
    app/services/logisticsapiservice.h \
    app/services/usersession.h \
    app/services/waybillgenerator.h \
    app/widgets/aboutwidget.h \
    app/widgets/dashboardwidget.h \
    app/widgets/heatmapwidget.h \
    app/widgets/inventorywidget.h \
    app/widgets/logwidget.h \
    app/widgets/logindialog.h \
    app/widgets/locationwidget.h \
    app/widgets/orderwidget.h \
    app/widgets/productwidget.h \
    app/widgets/reportwidget.h \
    app/widgets/rfidsimulatorwidget.h \
    app/widgets/uikit.h \
    app/widgets/userwidget.h \
    app/workers/inventorytaskworker.h \
    app/workers/rfidscanworker.h \
    mainwindow.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    README.md \
    答辩说明.md \
    sql/init_database.sql
