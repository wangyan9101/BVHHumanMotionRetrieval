#include "QSketchPad.h"

QSketchPad::QSketchPad(QWidget *parent) : QWidget(parent),
	_isDrawing(false)
{

	setAttribute(WA_NoSystemBackground, true);
	setAutoFillBackground(true);
	setMouseTracking(true);
	
	_SetDefaultParams();
	update();

	/*
	//实例 QGraphicsScene
	QGraphicsScene *scene = new QGraphicsScene;
	//QPen 属性
	QPen pen;
	pen.setStyle(Qt::DashDotLine);
	pen.setWidth(10);
	pen.setBrush(Qt::red);
	pen.setCapStyle(Qt::RoundCap);
	pen.setJoinStyle(Qt::RoundJoin);
	//绘制线条
	scene->addLine(30,30,500,30,pen);
	setScene(scene);
	
	QGraphicsScene *scene = new QGraphicsScene(this);
	scene->setItemIndexMethod(QGraphicsScene::NoIndex);
	scene->setSceneRect(-200, -200, 400, 400);
	setScene(scene);

	QPainterPath path;
	path.addEllipse(-10, -10, 50, 50);
	scene->addPath(path);
	*/
}


QSketchPad::~QSketchPad()
{
}


void QSketchPad::mouseMoveEvent(QMouseEvent * event)
{

	if (!_Drawable)
		return;

	if (event->buttons() & _DrawingButton){
		_CursorPos = event->position();
		_isDrawing = true;
		update();
	}
	
}


void QSketchPad::mousePressEvent(QMouseEvent * event)
{
	if (event->buttons() & RightButton){
		emit RightButtonClicked();
	}
	if (event->buttons() & LeftButton){
		emit LeftButtonClicked(_ID);
	}
}


void QSketchPad::mouseReleaseEvent(QMouseEvent * event)
{
	if (!_Drawable)
		return;

	if (_isDrawing && !_CurrStrokePoints.empty()){
		QPainterPath Path;
		Path.moveTo(_CurrStrokePoints.front());
		
		list<QPointF>::const_iterator p = _CurrStrokePoints.cbegin();
		++p;
		for (; p != _CurrStrokePoints.end(); ++p)
			Path.lineTo(*p);
		
		if (_AddStroke(Path, _CurrStrokePoints))
			emit StrokeDrawn();

		_CurrStrokePoints.clear();
		_isDrawing = false;
	}
	update();
}


void QSketchPad::paintEvent(QPaintEvent * event)
{
	QPainter Painter(this);
	Painter.setRenderHint(QPainter::Antialiasing, true);

	if (_isDrawing){
		if (!_CurrStrokePoints.empty()){
			Painter.setPen(QPen(_DrawingColor, _DrawingLineWidth, _DrawingStyle));
			Painter.drawLine(_CurrStrokePoints.back(), _CursorPos);
		}
		_CurrStrokePoints.push_back(_CursorPos);
	}
	else{
		_RenderStrokePaths(Painter);
	}
}


void QSketchPad::_RenderStrokePaths(QPainter & Painter)
{
	_ClearBackGround(Painter);
	Painter.setPen(QPen(_StrokeColor, _StrokeLineWidth, _StrokeStyle));
	int i = 0;
	for (auto & Path : _StrokePaths){
		if ( i == _MainLimbNum)
		{
			Painter.setPen(QPen(blue, _StrokeLineWidth, _StrokeStyle));
		}
		else
		{
			Painter.setPen(QPen(_StrokeColor, _StrokeLineWidth, _StrokeStyle));
		}
		Painter.drawPath(Path);
		i++;
	}
}


void QSketchPad::_ClearBackGround(QPainter & Painter)
{
	QRect rect = visibleRegion().boundingRect();
	Painter.fillRect(visibleRegion().boundingRect(), _BackGroundColor);

	if (_isDrawGrid)
		_DrawGrid(Painter);
}


void QSketchPad::_SetDefaultParams(void)
{
	_DrawingButton		= DEFAULT_DRAWINGBUTTON;
	_DrawingColor		= DEFAULT_DRAWINGCOLOR;
	_DrawingLineWidth	= DEFAULT_DRAWINGLINGWIDTH;
	_DrawingStyle		= DEFAULT_DRAWSTYLE;
	_StrokeColor		= DEFAULT_STROKECOLOR;
	_StrokeLineWidth	= DEFAULT_STROKEWIDTH;
	_StrokeStyle		= DEFAULT_STROKESTYLE;
	_BackGroundColor	= DEFAULT_BACKGROUNDCOLOR;
	_MaxStrokeNum		= DEFAULT_MAXSTROKENUM;
	_Drawable			= true;
	_isDrawGrid			= true;
	_ID					= -1;
	_MainLimbNum		= -1;
}


void QSketchPad::Undo(void)
{
	if (_StrokePaths.empty())
		return;

	_StrokePaths.pop_back();
	_StrokePoints.pop_back();
	update();
	SetDrawable(true); 

	if (_StrokePaths.empty())
		emit Cleared();
}


bool QSketchPad::GetStroke(uint StrokeOrder, Stroke & outStroke) const
{
	if (StrokeOrder < 0 || StrokeOrder >= _StrokePaths.size())
		return false;

	outStroke.StrokeOrder = StrokeOrder;
	outStroke.Points = _StrokePoints[StrokeOrder];
	return true;
}


bool QSketchPad::GetLastStroke(Stroke & outStroke)
{
	return GetStroke(_StrokePoints.size() - 1, outStroke);
}


void QSketchPad::Clear(void)
{
	if (_StrokePaths.empty())
		return;

	_StrokePaths.clear();
	_StrokePoints.clear();
	update();
	SetDrawable(true); 
	emit Cleared();
}


void QSketchPad::SetDrawingColor(const QColor & Color)
{
	_DrawingColor = Color;
}


void QSketchPad::SetDrawingLineWidth(float LineWidth)
{
	_DrawingLineWidth = LineWidth;
}


void QSketchPad::SetDrawingStyle(PenStyle PenStyle)
{
	_DrawingStyle = PenStyle;
}


void QSketchPad::SetStrokeColor(const QColor & Color)
{
	_StrokeColor = Color;
}


void QSketchPad::SetStrokeLineWidth(float LineWidth)
{
	_StrokeLineWidth = LineWidth;
}


void QSketchPad::SetStrokeStyle(PenStyle Style)
{
	_StrokeStyle = Style;
}


void QSketchPad::SetDrawable(bool Enable)
{
	if (_StrokePaths.size() < _MaxStrokeNum)
		_Drawable = Enable;
}


void QSketchPad::SetBackGroundColor(const QColor & Color)
{
	_BackGroundColor = Color;
}


void QSketchPad::SetMaxStrokeNum(uint Num)
{
	if (Num <= 0)
		return;

	_MaxStrokeNum = Num > _StrokePaths.size() ? Num : _StrokePaths.size();
}


uint QSketchPad::StrokesNum(void)
{
	return _StrokePaths.size();
}


bool QSketchPad::_AddStroke(const QPainterPath & Path, const list<QPointF> & Points)
{
	if (_StrokePaths.size() < _MaxStrokeNum){
		_StrokePaths.push_back(Path);
		_StrokePoints.push_back(Points);
		emit StrokeAdded();
	}
	else
		return false;

	if (_StrokePaths.size() == _MaxStrokeNum){
			_Drawable = false;
			emit MaximumStrokeNumber();
			return false;
	}

	return true;
}


bool QSketchPad::AddStroke(const QPainterPath & Path, uint & outStrokeOrder)
{
	bool Res = _AddStroke(Path, list<QPointF>());
	if (Res)
		outStrokeOrder = _StrokePaths.size() - 1;
	
	return Res;
}


void QSketchPad::_DrawGrid(QPainter & Painter)
{
	QRect Rec = visibleRegion().boundingRect();
	int DeltaX = (int)((float)Rec.width() / 4.0f + 0.5f);
	int DeltaY = (int)((float)Rec.height() / 4.0f + 0.5f);
	Painter.setPen(QPen(gray, 1.0f, DotLine));
	for (int i = 0; i < 5; ++i){
		Painter.drawLine(i * DeltaX, 0, i * DeltaX, Rec.height());
	}
	for (int i = 0; i < 5; ++i){
		Painter.drawLine(0, i * DeltaY, Rec.width(), i * DeltaY);
	}
}

void QSketchPad::SetId(int id)
{
	_ID = id;
}

int QSketchPad::GetId()
{
	return _ID;
}

void QSketchPad::SetMainLimb(int limb)
{
	_MainLimbNum = limb;
}