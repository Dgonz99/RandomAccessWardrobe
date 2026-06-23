#include "sqldatabase.h"

//TG
sqlDatabase::sqlDatabase():db(QSqlDatabase::addDatabase("QSQLITE","mainDB")), query(db){
    QString path = QDir::currentPath();
    db.setDatabaseName(":memory:"); //:memory: for debug; path+"/data.db" for release.
    clothList.reserve(60);

    if(!db.open()){
        qDebug() << "Open failed:" << db.lastError().text();}


    query.exec("CREATE TABLE IF NOT EXISTS prendas ("
                "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                "Nombre TEXT,"
                "Color TEXT,"
                "Tipo TEXT,"
                "Tela TEXT,"
                "Talla TEXT,"
                "Fit TEXT,"
                "Perchero INTEGER,"
                "Posicion INTEGER,"
                "Presente INTEGER)");



}

//TG
entry sqlDatabase::parseEntry(){
    entry tmpEntry;
    tmpEntry.id     =query.value(0).toInt();
    tmpEntry.name   =query.value(1).toString();
    tmpEntry.color  =query.value(2).toString();
    tmpEntry.tipo   =query.value(3).toString();
    tmpEntry.tela   =query.value(4).toString();
    tmpEntry.talla  =query.value(5).toString();
    tmpEntry.fit    =query.value(6).toString();
    tmpEntry.rack   =query.value(7).toInt();
    tmpEntry.pos    =query.value(8).toInt();
    tmpEntry.present=query.value(9).toBool();
    return tmpEntry;
}

//TG
bool sqlDatabase::executeQuery(QString sqlTxt){
    //Query Resulst stored in query shared object
    if(!query.exec(sqlTxt)){
        qDebug()<<query.lastError().text();
        return 0;
    }

    return 1;
}


//TG
bool sqlDatabase::updateList(){
    //Db is parsed and shared list updated
    if(!executeQuery("SELECT * FROM prendas")){
        qDebug()<<query.lastError().text();
        return 0;
    }

    while(query.next()){
        entry tmpEntry = entry(parseEntry());
        for(int i=0;i!=clothList.size();i++){
            if(tmpEntry.id==clothList[i]->id){
                goto _loop;
            }
        }

        clothList.push_back(new entry(parseEntry()));

        _loop:;
    }



    emit(listUpdated());
    return 1;
}

//TG
bool sqlDatabase::updateList(int entryId){   //Only for actions{

    for(int i=0;i!=clothList.size();i++){
        if(clothList[i]->id==entryId){
            clothList[i]->present=!(clothList[i]->present);
            break;
        }
    }

    emit(listUpdated());
    return 1;
}

//TG
entry sqlDatabase::queryDb(QString sqlTxt){
    //Returns entry of first matching record
    entry tmpEntry;
    if(!executeQuery(sqlTxt)){
        qDebug()<<query.lastError().text();
    }
    if(query.size()==0){
        tmpEntry.id=0;  //0 id indicates no matching records
        return tmpEntry;
    }
    query.next();
    tmpEntry=parseEntry();
    return tmpEntry;
}

//TG
bool sqlDatabase::insertEntry(std::vector<QString> uiData, int rack, int pos){ //TW

    QString sqlTxt= QString("INSERT INTO 'prendas'('id','Nombre','Color','Tipo','Tela','Talla','Fit','Perchero','Posicion','Presente') VALUES (NULL,'%1','%2','%3','%4','%5','%6',%7,%8,1);")
                         .arg(uiData[0],uiData[1],uiData[2],uiData[3],uiData[4],uiData[5],QString::number(rack),QString::number(pos));

    executeQuery(sqlTxt);
    updateList();
    lastQuery=clothList[clothList.size()-1];
    return 0;
}

//TT
bool sqlDatabase::removeEntry(QString targetName){ //TW
    int targetId=0;
    int listIndex=0;
    for(listIndex=0;listIndex!=clothList.size();listIndex++){
        if(clothList[listIndex]->name==targetName){
            targetId=clothList[listIndex]->id;

            break;
        }
    }

    delete clothList[listIndex];
    clothList.erase(clothList.begin()+listIndex);
    QString sqlTxt= QString("DELETE FROM prendas WHERE id=%1").arg(targetId);
    performAction(sqlTxt);




    return 0;
}

//TG
bool sqlDatabase::performAction(QString sqlTxt){
    executeQuery(sqlTxt);

    return 1;
}





