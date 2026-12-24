#include "QD3DScene.h"

QD3DScene::QD3DScene(QWidget *parent) : QWidget(parent),
					 _pRenderer(NULL)
{
	_pRenderer = new QtD3DRenderer(this);

	setMouseTracking(TRUE);
}


QD3DScene::~QD3DScene()
{
	if (_pRenderer)
		delete _pRenderer;
}


QPaintEngine * QD3DScene::paintEngine() const
{
	return NULL;
}


VOID QD3DScene::mousePressEvent(QMouseEvent * event)
{
}


VOID QD3DScene::mouseMoveEvent(QMouseEvent * event)
{
	
}


VOID QD3DScene::keyPressEvent(QKeyEvent * event)
{
	int DirX = 0, DirY = 0;
	if (event->key() == Qt::Key_W)
		DirY = 1;
	if (event->key() == Qt::Key_S)
		DirY = -1;
	if (event->key() == Qt::Key_A)
		DirX = -1;
	if (event->key() == Qt::Key_D)
		DirX = 1;

	float Speed = D3DX_PI / 90.0f;
	_pRenderer->Camera().RotateOnVertical(DirY * Speed);
	_pRenderer->Camera().RotateOnHorizontal(DirX * Speed);
	update();
}


VOID QD3DScene::wheelEvent(QWheelEvent * event)
{
	if (event->angleDelta().y() > 0)
		_pRenderer->Camera().MoveOnRollAxis(0.8f);
	else if (event->angleDelta().y() < 0)
		_pRenderer->Camera().MoveOnRollAxis(1.1f);

	update();
}


VOID QD3DScene::paintEvent(QPaintEvent * event)
{
	_pRenderer->Update();
}


QtD3DRenderer &	QD3DScene::D3DRenderer(void)
{
	return *_pRenderer;
}

BOOL QD3DScene::Initialize(void)
{
	if (_pRenderer->Initialize()){
		_pRenderer->CreateTeapot(D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXCOLOR(1.0f, 0.0f, 0.0f, 1.0f));
		_pRenderer->CreateDirectionalLight(D3DXVECTOR3(0.0, -1.0f, 1.0f), D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f));
		return TRUE;
	}
	else
		return FALSE;
}