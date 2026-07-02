#ifndef MAINWINDOW_H
#define MAINWINDOW_H


#include <QMainWindow>
#include "sqldatabase.h"
#include "graphicsImp.h"
#include "ellipseImp.h"
#include "uarthandler.h"
#include <QWidget>
#include <QGraphicsScene>
#include <qlistwidget.h>
#include <QtMath>
#include <QDebug>
#include <QElapsedTimer>
#include <QGraphicsTextItem>
#include <QThread>


QT_BEGIN_NAMESPACE
namespace Ui {
class mainWindow;
}
QT_END_NAMESPACE

class mainWindow : public QMainWindow
{
    Q_OBJECT

public:
    mainWindow(QWidget *parent = nullptr);
    ~mainWindow();

    int posO=0;
    int posI=0;


    sqlDatabase dbHandler;
    std::vector<QGraphicsItem*> graphicElements;
    rScene *disp = new rScene();
    std::vector<QGraphicsEllipseItem*> graphicsList;

private:
    bool generateGraphics();



    QListWidgetItem* lastSelectedItem=nullptr;
    QThread *uartThread;
    uartHandler *uartWorker;
    entry* lastSelectedEntry=nullptr;
    bool sendMoveOrder();
    bool actionHelper(entry targetEntry);
    bool selectHelper(bool flag);
    bool testItemActions(entry* target);



signals:
    void callInsert(std::vector<QString> uiData,int,int);
    void callDelete(QString targetName);
    void moveOrder(QByteArray payload);

public slots:
    bool insertHelper();
    bool actionHelper();
    bool removeHelper();
    bool displayList();
    bool testItemActions(QListWidgetItem*item);
    bool displayObjectInfo(entry* objEntry);
    bool clearList();
    bool processFetchOrder(QByteArray buffer);
    bool displayError(QString errorText="");
    bool updateGraphics();
    bool resetFilters();




private:
    Ui::mainWindow *ui;

};
#endif // MAINWINDOW_H
