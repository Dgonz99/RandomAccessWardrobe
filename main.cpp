#include "mainwindow.h"

#include <QApplication>

//Test BAD nyehehehe :3
//From the entire codebase only main doesnt work :3c /j

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    mainWindow w;
    //w.showFullScreen();
    w.show();
    return a.exec();
}
