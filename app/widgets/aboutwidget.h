#ifndef ABOUTWIDGET_H
#define ABOUTWIDGET_H

#include <QWidget>

class AboutWidget : public QWidget
{
    Q_OBJECT

public:
    explicit AboutWidget(QWidget *parent = nullptr);

private:
    void setupUi();
};

#endif // ABOUTWIDGET_H
