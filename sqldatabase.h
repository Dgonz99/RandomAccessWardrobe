#ifndef SQLDATABASE_H
#define SQLDATABASE_H
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <vector>
#include <QDir>

#include <qwindowdefs.h>

struct entry{
    int id;
    QString name;
    QString color;
    QString tipo;
    QString tela;
    QString talla;
    QString fit;
    int rack;
    int pos;
    bool present;

};


class sqlDatabase :  public QObject
{
    Q_OBJECT

public:
    sqlDatabase();

    std::vector<entry*> clothList;
    entry* lastQuery;

    entry queryDb(QString sqlTxt);      //TG





private:

    QSqlDatabase db;
    QSqlQuery query;


    bool executeQuery(QString sqlTxt);  //TG
    entry parseEntry();                 //TG


signals:
    void listUpdated();


public slots:
    bool updateList();                  //TG
    bool updateList(int entryId);
    bool insertEntry(std::vector<QString> uiData, int rack, int pos);                 //TG
    bool removeEntry(QString targetName);                 //TW
    bool performAction(QString sqlTxt);

};




#endif // SQLDATABASE_H
