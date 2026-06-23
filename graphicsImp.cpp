#include "graphicsImp.h"
#include "ellipseImp.h"
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsItem>

//TG
void rScene::mousePressEvent(QGraphicsSceneMouseEvent *event)   //TG
{
    emit clearSelection();
    QGraphicsItem *item = itemAt(event->scenePos(), QTransform());
    if(rEllipse* ellipse = dynamic_cast<rEllipse*>(item)){
        ellipse->mousePressEvent(event);
    }

}
