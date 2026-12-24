#include "MyGraphWidget.h"
#include <QPainterPath>


MyGraphWidget::MyGraphWidget(QWidget *parent) :
	QGraphicsView(parent)
{
	QGraphicsScene *scene = new QGraphicsScene(this);
	scene->setItemIndexMethod(QGraphicsScene::NoIndex);
	scene->setSceneRect(-200, -200, 400, 400);
	setScene(scene);

	QPainterPath path;
	path.addEllipse(-10, -10, 50, 50);
	scene->addPath(path);
}


MyGraphWidget::~MyGraphWidget(void)
{
}
