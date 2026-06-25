#pragma once

#include <QObject>
#include <QGraphicsEllipseItem>
#include <QBrush>
#include <QColor>
#include <QRgb>
#include "sqldatabase.h"
#include "graphicsImp.h"

class rScene;

class rEllipse : public QObject, public QGraphicsEllipseItem {

    Q_OBJECT

public:
    using QGraphicsEllipseItem::QGraphicsEllipseItem;

    rEllipse(qreal x, qreal y, qreal w, qreal h, QGraphicsItem *parent = nullptr);

    entry* clothItem=nullptr;
    QGraphicsTextItem* label;
    QColor selfTextColor;
    int rack;
    int pos;


    void setup(int _rack,int _pos, QGraphicsTextItem* label);
    void linkEntry();                   //Overload for clearing link
    void linkEntry(entry* newEntry, int displaySetting);
    void setSelected();
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void evalPresence(int setting);

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

private:
    bool selected=0;
    QBrush selfColor;
    QBrush displayBrush;


signals:
    void clicked(entry*);


public slots:
    void clearSelected();
};
