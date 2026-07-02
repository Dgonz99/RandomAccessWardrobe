#include "mainwindow.h"
#include "./ui_mainwindow.h"



mainWindow::mainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::mainWindow)
{
    ui->setupUi(this);

    //Run at startup
    QObject::connect(this, SIGNAL(callInsert(std::vector<QString>,int,int)), &dbHandler,SLOT(insertEntry(std::vector<QString>,int,int))); //TG
    QObject::connect(&dbHandler, SIGNAL(listUpdated()), this,SLOT(displayList())); //TG
    QObject::connect(ui->clothList, SIGNAL(itemClicked(QListWidgetItem*)), this, SLOT(testItemActions(QListWidgetItem*)));//TG
    QObject::connect(this, SIGNAL(callDelete(QString)), &dbHandler, SLOT(removeEntry(QString)));//TG
    QObject::connect(disp, SIGNAL(clearSelection()), this, SLOT(clearList()));//TG




    //--------------------
    //ENTIRE UART CORE TG
    //--------------------
    uartThread = new QThread(this);
    uartWorker = new uartHandler();
    uartWorker->moveToThread(uartThread);
    QObject::connect(uartThread, &QThread::started, uartWorker, &uartHandler::start);
    uartThread->start();

    QObject::connect(uartThread, SIGNAL(finished()), uartWorker, SLOT(deleteLater()));                          //TB<-------!!
    QObject::connect(this, SIGNAL(moveOrder(QByteArray)), uartWorker, SLOT(sendData(QByteArray)));              //TG
    QObject::connect(uartWorker, SIGNAL(processBuffer(QByteArray)), this, SLOT(processFetchOrder(QByteArray))); //TG
    QObject::connect(ui->viewFilterBox, SIGNAL(currentIndexChanged(int)), this, SLOT(updateGraphics()));


    dbHandler.updateList();
    generateGraphics();
    ui->gView->setScene(disp);
    ui->gView->show();

    ui->graphicActionButton->hide();



}

mainWindow::~mainWindow()
{
    delete ui;
}


//TG
bool mainWindow::actionHelper(){
    displayError();
    bool dealloc=0;
    entry* targetEntry=lastSelectedEntry;
    QString sqlTxt;
    if(!targetEntry){
        sqlTxt = QString(R"(SELECT * FROM prendas WHERE "Nombre"="%1")").arg(lastSelectedItem->text());
        targetEntry= new entry(dbHandler.queryDb(sqlTxt));dealloc=1;
    }
    posO=targetEntry->rack;
    posI=targetEntry->pos;
    sendMoveOrder();

    sqlTxt=QString("UPDATE prendas SET presente=%1 WHERE id=%2").arg((QString::number(!(bool)targetEntry->present)),QString::number(targetEntry->id));
    dbHandler.performAction(sqlTxt);
    dbHandler.updateList(targetEntry->id);

    updateGraphics();
    clearList();
    ui->actionButton->setDisabled(1);
    if(dealloc){delete targetEntry;}
    return 1;
}

//TG
bool mainWindow::actionHelper(entry targetEntry){
    //Guaranteed present
    QString sqlTxt;

    posO=targetEntry.rack;
    posI=targetEntry.pos;
    sendMoveOrder();


    sqlTxt=QString("UPDATE prendas SET presente=%1 WHERE id=%2").arg((QString::number(!(bool)targetEntry.present)),QString::number(targetEntry.id));
    dbHandler.performAction(sqlTxt);
    dbHandler.updateList(targetEntry.id);

    updateGraphics();
    return 1;
}


//TG
bool mainWindow::insertHelper(){    //TT
    displayError();
    int pChoice=(ui->pBox->currentIndex());
    bool tarExists=0;
    //Check if free space
    rEllipse* insertTarget;
    for(QGraphicsEllipseItem *gElement : graphicsList){
        rEllipse* item = dynamic_cast<rEllipse*>(gElement);
        if(item){
            if(!item->clothItem && !tarExists && (pChoice==3 || item->rack==pChoice)){
                //Dead Block once found
                insertTarget=item;
                tarExists=1;
            }
            if(item->clothItem && item->clothItem->name==ui->nameBox->text()){
                displayError("Same name forbidden! >:(");
                goto _errorEscape;  //name check error escape
            }
        }

    }

    //Error Escape
    if(!tarExists){
        displayError("No space :(  Changed rack to any");
        ui->pBox->setCurrentIndex(3);
        _errorEscape:

        return 0;
    }

    //No error, continue
    //Allign
    posO=insertTarget->rack;
    posI=insertTarget->pos;
    sendMoveOrder();


    std::vector<QString> uiData;
    uiData.push_back(ui->nameBox->text());
    uiData.push_back(ui->colourBox->currentText());
    uiData.push_back(ui->clothBox->currentText());
    uiData.push_back(ui->fabricBox->currentText());
    uiData.push_back(ui->sizeBox->currentText());
    uiData.push_back(ui->fitBox->currentText());
    emit(callInsert(uiData,posO,posI));
    insertTarget->linkEntry(dbHandler.lastQuery, ui->viewFilterBox->currentIndex());
    ui->nameBox->clear();
    updateGraphics();

    return 1;
}


//TG
bool mainWindow::removeHelper(){
    lastSelectedItem=ui->clothList->selectedItems()[0];
    QString itemName=lastSelectedItem->text();

    rEllipse* removeTarget;
    for(QGraphicsEllipseItem *gElement : graphicsList){
        rEllipse* item = dynamic_cast<rEllipse*>(gElement);
        if(item){
            if(item->clothItem && item->clothItem->name==itemName){
                removeTarget=item;
                break;
            }
        }

    }

    removeTarget->linkEntry();
    emit callDelete(itemName);
    updateGraphics();
    displayList();


    return 1;
}

//TG
bool mainWindow::sendMoveOrder(){
    QByteArray payload;
    payload.append(0xAA);
    payload.append(posO);
    payload.append(posI);
    payload.append(0x55);
    emit moveOrder(payload);

    return 1;
}


//TG
bool mainWindow::processFetchOrder(QByteArray buffer){
    displayError();
    static QString bigAhhArray[5][6] = {

    {"%","T-Shirt","Pantalon","Short","Camisa Manga Larga","Enagua"},
    {"%","Blanco","Negro","Azul","Cafe","Gris"},
    {"%","Denim","Algodon","Polyester","Seda","Lino"},
    {"%","S","M","L","XL","XLL"},
    {"%","Regular","Skinny","Slim","Loose","Oversized"}

    };

    QString params[5];

    for(int i=0;i!=5;i++){
        params[i]=bigAhhArray[i][buffer[i]];
    }

    QString sqlTxt = QString("Select * from prendas where Tipo Like '%1' and Color Like '%2' and Tela Like '%3' and Talla Like '%4' and Fit Like '%5' and Presente=1")
                         .arg(params[0],params[1],params[2],params[3],params[4]);
    // Tipo Color Tela Talla Fit

    entry target = dbHandler.queryDb(sqlTxt);
    if(target.id==0){
        //---------------------------------------
        //Find Error. Error Handling Logic Here
        //---------------------------------------
        displayError("Cant find any matching record :O");
        return 0;
    }
    actionHelper(target);

    return 1;
}

//TG
bool mainWindow::displayList(){
    ui->clothList->clear();
    QString typeF =ui->clothBox_2->currentText();
    QString colorF =ui->colourBox_2->currentText();
    QString fabricF =ui->fabricBox_2->currentText();
    QString sizeF =ui->sizeBox_2->currentText();
    QString fitF =ui->fitBox_2->currentText();


    for(int i=0;i!=dbHandler.clothList.size();i++){
        entry* evalObj = dbHandler.clothList[i];
        if(
            (typeF=="Cualquiera" || typeF==evalObj->tipo) &&
            (colorF=="Cualquiera" || colorF==evalObj->color) &&
            (fabricF=="Cualquiera" || fabricF==evalObj->tela) &&
            (sizeF=="Cualquiera" || sizeF==evalObj->talla) &&
            (fitF=="Cualquiera" || fitF==evalObj->fit)

            )
            {
            new QListWidgetItem(dbHandler.clothList[i]->name, ui->clothList);
            }
    }

    return 1;
}

//TG
bool mainWindow::testItemActions(QListWidgetItem*item){

    lastSelectedItem=item;
    QString sqlText = QString(R"(SELECT * FROM prendas WHERE "Nombre"="%1")").arg(lastSelectedItem->text());
    bool present = dbHandler.queryDb(sqlText).present;

    ui->actionButton->setDisabled(false);
    ui->delButton->setDisabled(present);
    if(present){ui->actionButton->setText("Extraer");}
    else{ui->actionButton->setText("Devolver");}

    return 1;
}

bool mainWindow::testItemActions(entry* target){


    bool present = target->present;
    ui->graphicActionButton->setEnabled(1);
    if(present){ui->graphicActionButton->setText("Extraer");}
    else{ui->graphicActionButton->setText("Devolver");}

    return 1;
}

//TG
bool mainWindow::displayObjectInfo(entry* objEntry){
    ui->listWidget->clear();
    if(!objEntry){return 1;}
    this->selectHelper(1);
    this->testItemActions(objEntry);
    this->lastSelectedEntry=objEntry;
    new QListWidgetItem(objEntry->name, ui->listWidget);
    new QListWidgetItem(objEntry->color, ui->listWidget);
    new QListWidgetItem(objEntry->fit, ui->listWidget);
    new QListWidgetItem(objEntry->tela, ui->listWidget);
    new QListWidgetItem(objEntry->tipo, ui->listWidget);
    new QListWidgetItem(objEntry->talla, ui->listWidget);
    if(objEntry->present){
        new QListWidgetItem("Presente", ui->listWidget);
    }
    else{
        new QListWidgetItem("Ausente", ui->listWidget);
    }

    return 1;
}

//TG
bool mainWindow::clearList(){
    ui->listWidget->clear();
    this->selectHelper(0);
    lastSelectedEntry=nullptr;
    return 1;
}

bool mainWindow::displayError(QString errorText){
    if(errorText!=""){qDebug()<<errorText;}
    ui->errorBox->setText(errorText);

    return 1;
}


bool mainWindow::selectHelper(bool flag){
        if(flag){
        ui->graphicActionButton->show();

        return 1;
    }
    ui->graphicActionButton->hide();

    return 1;
}


bool mainWindow::resetFilters(){
    ui->clothBox_2->setCurrentIndex(0);
    ui->colourBox_2->setCurrentIndex(0);
    ui->fabricBox_2->setCurrentIndex(0);
    ui->sizeBox_2->setCurrentIndex(0);
    ui->fitBox_2->setCurrentIndex(0);

    displayList();
    return 1;
}


//-----------------------
//     GRAPHICS CORE
//-----------------------


//TG
bool mainWindow::generateGraphics(){
    QElapsedTimer timer;
    timer.start();



    const static int resX=ui->gView->width();
    const static int resY=ui->gView->height();

    //Size blocks as defined by percentage of the resolution
    const static float circularResolution = ((resX+resY)/2);
    const static float iRad = circularResolution*0.1;
    const static float oRad = circularResolution*0.2;
    const static float itemRad = circularResolution*0.03;
    const static float cX=resX*0.5;
    const static float cY=resY*0.5;


    float tX,tY;
    float iX,iY;

    QGraphicsEllipseItem* tempElipsePointer =  disp->addEllipse(cX-oRad,cY-oRad,oRad*2,oRad*2);
    graphicsList.push_back(tempElipsePointer);
    for(int k=0;k!=3;k++){  //Wardrobe Loop
        tX=(cX)+qCos(qDegreesToRadians(120*(k-posO)+90))*oRad;
        tY=(cY)+qSin(qDegreesToRadians(120*(k-posO)+90))*oRad;
        QGraphicsEllipseItem* tempEllipsePointer =  disp->addEllipse(-iRad,-iRad,iRad*2,iRad*2);
        tempEllipsePointer->setPos(tX,tY);
        QGraphicsTextItem* tempText = new QGraphicsTextItem(QString::number(k), tempEllipsePointer);
        tempText->setFont(QFont("Arial", 12));
        QRectF tb = tempText->boundingRect();
        tempText->setPos(-(tb.width()/2), -(tb.height()/2));




        graphicsList.push_back(tempEllipsePointer);

        for(int i=0;i!=5;i++){  //item Loop
            iX=tX+qCos(qDegreesToRadians(72*(i-posI)+90))*iRad;
            iY=tY+qSin(qDegreesToRadians(72*(i-posI)+90))*iRad;


            rEllipse* tempEllipsePointer =  new rEllipse(-itemRad,-itemRad,itemRad*2,itemRad*2);
            tempEllipsePointer->setPos(iX,iY);

            //Item Text blocks Selection Logic, i dont feel like reimplementing that shit rn
            QGraphicsTextItem* tempText = new QGraphicsTextItem(QString::number(i), tempEllipsePointer);
            tempText->setFont(QFont("Arial", 8));
            QRectF tb = tempText->boundingRect();
            tempText->setPos(-(tb.width()/2), -(tb.height()/2));
            tempText->setDefaultTextColor(QColor::fromRgb(255,255,255));

            tempEllipsePointer->setup(k,i,tempText);
            disp->addItem(tempEllipsePointer);
            QObject::connect(tempEllipsePointer, SIGNAL(clicked(entry*)), this, SLOT(displayObjectInfo(entry*)));
            for(int entryIndex=0;entryIndex!=dbHandler.clothList.size();entryIndex++){
                if(k==dbHandler.clothList[entryIndex]->rack && i==dbHandler.clothList[entryIndex]->pos){
                    tempEllipsePointer->linkEntry(dbHandler.clothList[entryIndex], ui->viewFilterBox->currentIndex());
                }
            }


            graphicsList.push_back(tempEllipsePointer);



        }
    }
    qDebug() << "GraphicsGen took" << timer.nsecsElapsed()/1000 << "micros";
    return 1;
}



//TG
bool mainWindow::updateGraphics(){
    QElapsedTimer timer;
    timer.start();

    const static int resX=ui->gView->width();
    const static int resY=ui->gView->height();

    //Size blocks as defined by percentage of the resolution
    const static float circularResolution = ((resX+resY)/2);
    const static float iRad = circularResolution*0.1;
    const static float oRad = circularResolution*0.2;
    const static float itemRad = circularResolution*0.03;
    const static float cX=resX*0.5;
    const static float cY=resY*0.5;


    float tX,tY;
    float iX,iY;

    int elementIterator=1; //Skip Center

    for(int k=0;k!=3;k++){
        tX=(cX)+qCos(qDegreesToRadians(120*(k-posO)+90))*oRad;
        tY=(cY)+qSin(qDegreesToRadians(120*(k-posO)+90))*oRad;
        graphicsList[elementIterator++]->setPos(tX,tY);
        for(int i=0;i!=5;i++){
            iX=tX+qCos(qDegreesToRadians(72*(i-posI)+90))*iRad;
            iY=tY+qSin(qDegreesToRadians(72*(i-posI)+90))*iRad;
            graphicsList[elementIterator]->setPos(iX,iY);
            dynamic_cast<rEllipse*>(graphicsList[elementIterator++])->evalPresence(ui->viewFilterBox->currentIndex());


        }

    }

    qDebug() << "GraphicsUpdate took" << timer.nsecsElapsed()/1000 << "micros";
    return 1;
}








