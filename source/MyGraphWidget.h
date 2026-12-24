#pragma once
#include <QGraphicsView>

class MyGraphWidget :
	public QGraphicsView
{
	Q_OBJECT
public:
	MyGraphWidget(QWidget *parent = 0);
	~MyGraphWidget(void);
};

