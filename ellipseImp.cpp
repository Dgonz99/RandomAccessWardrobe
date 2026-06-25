#include "ellipseImp.h"
#include <QGraphicsSceneMouseEvent>

rEllipse::rEllipse(qreal x, qreal y, qreal w, qreal h, QGraphicsItem *parent)   //TG
    : QObject(nullptr), QGraphicsEllipseItem(x, y, w, h, parent)
{

}

//TG
void rEllipse::linkEntry(){
    this->clothItem=nullptr;
    this->selfColor=Qt::transparent;
    this->selfTextColor=Qt::white;
    this->setBrush(selfColor);
    this->displayBrush=selfColor;
    this->label->setDefaultTextColor(selfTextColor);
    this->label->setPlainText(QString::number(pos));
    QRectF tb = label->boundingRect();
    label->setPos(-(tb.width()/2), -(tb.height()/2));
}

//TG
void rEllipse::linkEntry(entry* newEntry, int displaySetting)
{
    clothItem = newEntry;

    QString c = clothItem->color;
    QBrush _tmpBrush;
    if(c == "Blanco"){
        _tmpBrush = QBrush(Qt::white);
        selfTextColor=Qt::black;
    }
    else if(c == "Negro"){
        _tmpBrush = QBrush(Qt::black);
        selfTextColor=Qt::white;
    }
    else if(c == "Azul"){
        _tmpBrush = QBrush(Qt::blue);
        selfTextColor=Qt::white;
    }
    else if(c == "Gris"){
        _tmpBrush = QBrush(QColor(70,64,64));
        selfTextColor=Qt::white;
    }
    else{
        _tmpBrush = QBrush(QColor(92,64,51));
        selfTextColor=Qt::white;
    }
    this->selfColor=_tmpBrush;
    evalPresence(displaySetting);
    this->label->setDefaultTextColor(selfTextColor);
    this->label->setPlainText(clothItem->name);
    QRectF tb = label->boundingRect();
    label->setPos(-(tb.width()/2), -(tb.height()/2));
}

//TG
void rEllipse::setSelected()
{
    selected = true;
    this->setBrush(Qt::yellow);
    this->label->setDefaultTextColor(Qt::black);
    emit clicked(clothItem);

}

//TG
void rEllipse::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    setSelected();
}

//TG
QVariant rEllipse::itemChange(GraphicsItemChange change, const QVariant &value)
{
    if(change == QGraphicsItem::ItemSceneHasChanged){
        rScene* parentScene = dynamic_cast<rScene*>(scene());
        if(parentScene){
            connect(parentScene, &rScene::clearSelection, this, &rEllipse::clearSelected);
        }
    }
    return QGraphicsEllipseItem::itemChange(change,value);
}

//TG
void rEllipse::setup(int _rack, int _pos, QGraphicsTextItem* _label)
{
    selfColor = QBrush(Qt::transparent);
    rack=_rack;
    pos=_pos;
    label=_label;
    selfTextColor=Qt::white;
}

//TG
void rEllipse::clearSelected()
{
    this->setBrush(displayBrush);
    this->label->setDefaultTextColor(selfTextColor);

}

//TG
void rEllipse::evalPresence(int setting){
    if(!clothItem){displayBrush=QBrush(Qt::transparent);return;}


    switch(setting){
        case 0:{
            if(clothItem->present){displayBrush=selfColor;}
            else{displayBrush=QBrush(selfColor.color(),Qt::DiagCrossPattern);}
            break;
        }
        case 1:{
            if(clothItem->present){displayBrush=selfColor;}
            else{displayBrush=QBrush(Qt::transparent);}
            break;
        }
        case 2:{
            if(!clothItem->present){displayBrush=selfColor;}
            else{displayBrush=QBrush(Qt::transparent);}
            break;
        }
     }


    this->setBrush(displayBrush);
}





