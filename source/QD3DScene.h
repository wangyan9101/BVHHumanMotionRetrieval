#pragma once
#include "qtd3drenderer.h"
#include <QMouseEvent>
#include <QKeyEvent>
#include <QWheelEvent>



class QD3DScene : public QWidget
{
	Q_OBJECT

protected:
	VOID			mousePressEvent(QMouseEvent * event);
	VOID			mouseMoveEvent(QMouseEvent * event);
	VOID			keyPressEvent(QKeyEvent * event);
	VOID			wheelEvent(QWheelEvent * event);
	VOID			paintEvent(QPaintEvent * event);

private:
	QtD3DRenderer *		_pRenderer;
public:
	QD3DScene(QWidget *parent = 0);
	~QD3DScene();

	QtD3DRenderer &		D3DRenderer(void);
	BOOL				Initialize(void);

	QPaintEngine *		paintEngine() const;
	
};


