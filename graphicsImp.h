#pragma once

#include <QGraphicsScene>

class rEllipse;

class rScene : public QGraphicsScene {

    Q_OBJECT

public:
    using QGraphicsScene::QGraphicsScene;

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;

signals:
    void clearSelection();
};
