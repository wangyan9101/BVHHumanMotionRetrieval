#include "QSketchPadTest.h"
#include "node.h"
#include "edgeGV.h"

QSketchPadTest::QSketchPadTest(QWidget *parent) : QGraphicsView(parent)
	,_isDrawing(false)
{
	
	setAttribute(WA_NoSystemBackground, true);
	setAutoFillBackground(true);
	setMouseTracking(true);

	_SetDefaultParams();
	update();
	
	//@WY
	_InitialScene();
}


QSketchPadTest::~QSketchPadTest()
{
}

//@WY
void QSketchPadTest::_InitialScene()
{
	_pen.setStyle(Qt::SolidLine);
	_pen.setWidth(5);
	//_pen.setBrush(Qt::red);
	_pen.setCapStyle(Qt::RoundCap);
	_pen.setJoinStyle(Qt::RoundJoin);


	_scene = new QGraphicsScene(this);
	_scene->setItemIndexMethod(QGraphicsScene::NoIndex);
	//scene->setSceneRect(-200, -200, 400, 400);
	//_scene->setSceneRect(0, 0, 400, 640);
	_scene->setSceneRect(0, 0, 394, 634);
	setScene(_scene);

	setCacheMode(CacheBackground);
	setViewportUpdateMode(BoundingRectViewportUpdate);
	setRenderHint(QPainter::Antialiasing);
	setTransformationAnchor(AnchorUnderMouse);

	//测试
// 	QPainterPath path;
// 	path.addEllipse(0, 0, 50, 50);
// 	_scene->addPath(path,_pen);
// 
// 	Node *node1 = new Node(this);
// 	Node *node2 = new Node(this);
// 	
// 	node1->setPos(50, 50);
// 	node2->setPos(100, 100);
// 
// 	_scene->addItem(node1);
// 	_scene->addItem(node2);
// 	_scene->addItem(new EdgeGV(node1, node2));

	_preNode = NULL;
}

void QSketchPadTest::mouseMoveEvent(QMouseEvent * event)
{
	QGraphicsView::mouseMoveEvent(event);

	if (!_Drawable)
		return;

	if (event->buttons() & _DrawingButton){
		_CursorPos = event->position();
		_isDrawing = true;
		update();
		_Render();
	}

}


void QSketchPadTest::mousePressEvent(QMouseEvent * event)
{
	QGraphicsView::mousePressEvent(event);

	if (event->buttons() & RightButton){
		emit RightButtonClicked();
	}
	if (event->buttons() & LeftButton){
		emit LeftButtonClicked(_ID);
	}

}


void QSketchPadTest::mouseReleaseEvent(QMouseEvent * event)
{
	QGraphicsView::mouseReleaseEvent(event);

	if (!_Drawable){
		ClearSketchLine();
		emit AdjustedSkeleton();
		return;
	}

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
	_Render();

	
}


// void QSketchPadTest::paintEvent(QPaintEvent * event)
// {
// 	QPainter Painter(this);
// 	Painter.setRenderHint(QPainter::Antialiasing, true);
// 
// 	if (_isDrawing){
// 		if (!_CurrStrokePoints.empty()){
// 			Painter.setPen(QPen(_DrawingColor, _DrawingLineWidth, _DrawingStyle));
// 			Painter.drawLine(_CurrStrokePoints.back(), _CursorPos);
// 		}
// 		_CurrStrokePoints.push_back(_CursorPos);
// 	}
// 	else{
// 		_RenderStrokePaths(Painter);
// 	}
// 
// 	QGraphicsView::paintEvent(event);
// }

void QSketchPadTest::_Render()
{
	if (_isDrawing){
		if (!_CurrStrokePoints.empty()){
			_pen.setBrush(Qt::blue);
			_scene->addLine(QLineF(_CurrStrokePoints.back(),_CursorPos),_pen);
		}
		_CurrStrokePoints.push_back(_CursorPos);
	}
	else{
		_hasSketchLine = true;
 		_pen.setBrush(Qt::red);
		int i = 0;
 		for (auto & Path : _StrokePaths){
			if ( i == _MainLimbNum)
			{
				_pen.setBrush(Qt::blue);
				_scene->addPath(Path,_pen);
			}
			else
			{
				_pen.setBrush(Qt::red);
				_scene->addPath(Path,_pen);
			}
			i++;
		}
	}
}

void QSketchPadTest::AddNode(vector<QPointF> nodesPos)
{
	_preNode=NULL;
	for (auto &pos : nodesPos){
		Node *node = new Node(this);
		node->setPos(pos);
		_scene->addItem(node);
		if ( _preNode != NULL){
			EdgeGV *edge = new EdgeGV(_preNode, node);
			if ( _MainLimbNum+1 == _StrokePaths.size() )
			{
				edge->SetColor(Qt::blue);
			}
			_scene->addItem(edge);
		}
		_preNode = node;
	}
}

void QSketchPadTest::GetSkeletonNodesPos(vector<QPointF> &outSkeletonNodesPos)
{
	outSkeletonNodesPos.clear();
	foreach (QGraphicsItem *item, scene()->items()) {
		if (Node *node = qgraphicsitem_cast<Node *>(item))
			outSkeletonNodesPos.push_back(node->pos());
	}
}

void QSketchPadTest::ClearSketchLine()
{
	foreach (QGraphicsItem *item, scene()->items()) {
		if (QGraphicsLineItem *line = qgraphicsitem_cast<QGraphicsLineItem *>(item))
		{
			_scene->removeItem(item);
		}	
		else if (QGraphicsPathItem *line = qgraphicsitem_cast<QGraphicsPathItem *>(item))
		{
			_scene->removeItem(item);
		}
	}

	_hasSketchLine = false;
}


void QSketchPadTest::_RenderStrokePaths(QPainter & Painter)
{
	_ClearBackGround(Painter);
	Painter.setPen(QPen(_StrokeColor, _StrokeLineWidth, _StrokeStyle));
	for (auto & Path : _StrokePaths)
		Painter.drawPath(Path);
}


void QSketchPadTest::_ClearBackGround(QPainter & Painter)
{
	QRect rect = visibleRegion().boundingRect();
	Painter.fillRect(visibleRegion().boundingRect(), _BackGroundColor);

	if (_isDrawGrid)
		_DrawGrid(Painter);
}


void QSketchPadTest::_SetDefaultParams(void)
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
	_MainLimbNum        = -1;
	_hasSketchLine      = false;
}


void QSketchPadTest::Undo(void)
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


bool QSketchPadTest::GetStroke(uint StrokeOrder, Stroke & outStroke) const
{
	if (StrokeOrder < 0 || StrokeOrder >= _StrokePaths.size())
		return false;

	outStroke.StrokeOrder = StrokeOrder;
	outStroke.Points = _StrokePoints[StrokeOrder];
	return true;
}


bool QSketchPadTest::GetLastStroke(Stroke & outStroke)
{
	return GetStroke(_StrokePoints.size() - 1, outStroke);
}


void QSketchPadTest::Clear(void)
{
	if (_StrokePaths.empty())
		return;

	_StrokePaths.clear();
	_StrokePoints.clear();
	_scene->clear();
	_preNode = NULL;
	update();
	SetDrawable(true); 
	emit Cleared();
}


void QSketchPadTest::SetDrawingColor(const QColor & Color)
{
	_DrawingColor = Color;
}


void QSketchPadTest::SetDrawingLineWidth(float LineWidth)
{
	_DrawingLineWidth = LineWidth;
}


void QSketchPadTest::SetDrawingStyle(PenStyle PenStyle)
{
	_DrawingStyle = PenStyle;
}


void QSketchPadTest::SetStrokeColor(const QColor & Color)
{
	_StrokeColor = Color;
}


void QSketchPadTest::SetStrokeLineWidth(float LineWidth)
{
	_StrokeLineWidth = LineWidth;
}


void QSketchPadTest::SetStrokeStyle(PenStyle Style)
{
	_StrokeStyle = Style;
}


void QSketchPadTest::SetDrawable(bool Enable)
{
	if (_StrokePaths.size() < _MaxStrokeNum)
		_Drawable = Enable;
}


void QSketchPadTest::SetBackGroundColor(const QColor & Color)
{
	_BackGroundColor = Color;
}


void QSketchPadTest::SetMaxStrokeNum(uint Num)
{
	if (Num <= 0)
		return;

	_MaxStrokeNum = Num > _StrokePaths.size() ? Num : _StrokePaths.size();
}


uint QSketchPadTest::StrokesNum(void)
{
	return _StrokePaths.size();
}


bool QSketchPadTest::_AddStroke(const QPainterPath & Path, const list<QPointF> & Points)
{
	if (_StrokePaths.size() < _MaxStrokeNum){
		_StrokePaths.push_back(Path);
		_StrokePoints.push_back(Points);
		emit StrokeAdded();
	}
	else
		return false;

	if (_StrokePaths.size() == DEFAULT_MAXSTROKENUM){
			_Drawable = false;
			emit MaximumStrokeNumber();
			return false;
	}

	return true;
}


bool QSketchPadTest::AddStroke(const QPainterPath & Path, uint & outStrokeOrder)
{
	bool Res = _AddStroke(Path, list<QPointF>());
	if (Res)
		outStrokeOrder = _StrokePaths.size() - 1;
	
	return Res;
}


void QSketchPadTest::_DrawGrid(QPainter & Painter)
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

void QSketchPadTest::SetId(int id)
{
	_ID = id;
}

int QSketchPadTest::GetId()
{
	return _ID;
}

void QSketchPadTest::SetMainLimb(int limb)
{
	int i = 0;

	foreach (QGraphicsItem *item, scene()->items()) {
		if (EdgeGV *edge = qgraphicsitem_cast<EdgeGV *>(item)){
			if ( i >= _MainLimbNum*3 && i < (_MainLimbNum+1)*3 )
			{
				edge->SetColor(Qt::black);
			}
			if ( i >= limb*3 && i < (limb+1)*3 )
			{
				edge->SetColor(Qt::blue);
			}
			i++;
		}
	}
	scene()->update();

	_MainLimbNum = limb;
	if ( _hasSketchLine )
	{
		_Render();
	}	
}

