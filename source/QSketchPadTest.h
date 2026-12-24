#pragma once
#include <list>
#include <QWidget>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include "QSketchPad.h"
#include "node.h"

using namespace std;
using namespace Qt;

// const MouseButton	DEFAULT_DRAWINGBUTTON		= LeftButton;
// const QColor		DEFAULT_DRAWINGCOLOR		= blue;//red //blue
// const float			DEFAULT_DRAWINGLINGWIDTH	= 3.0;
// const PenStyle		DEFAULT_DRAWSTYLE			= SolidLine;
// const QColor		DEFAULT_STROKECOLOR			= black;
// const float			DEFAULT_STROKEWIDTH			= 3.0;
// const PenStyle		DEFAULT_STROKESTYLE			= SolidLine;
// const QColor		DEFAULT_BACKGROUNDCOLOR		= white;
// const uint			DEFAULT_MAXSTROKENUM		= 6;
// const QColor		DEFAULT_PRESSED_COLOR		= gray;



//
// 笔画结构，由鼠标轨迹点组成
//
// struct Stroke
// {
// 	list<QPointF>	Points;					// 笔画的所有鼠标轨迹点
// 	uint			StrokeOrder;			// 标记此笔画的出现次序
// };



//
// 用户草绘板
//
class QSketchPadTest : public QGraphicsView
{
	Q_OBJECT
public:
	QSketchPadTest(QWidget *parent = 0);
	~QSketchPadTest();

protected:
	void						mouseMoveEvent(QMouseEvent * event);
	void						mouseReleaseEvent(QMouseEvent * event);
	void						mousePressEvent(QMouseEvent * event);
//	void						paintEvent(QPaintEvent * event);

private:
	vector<QPainterPath>		_StrokePaths;		// 绘图用的笔画路径
	vector< list<QPointF> >		_StrokePoints;      // 笔画路径点
	list<QPointF>				_CurrStrokePoints;	// 当前笔画路径点
	QPointF						_CursorPos;
	bool						_isDrawing;			// 标记用户是否在绘制
	//@wy
	uint						_ID;				// 标识哪个显示板
	QGraphicsScene*				_scene;				//实例 QGraphicsScene
	QPen						_pen;
	Node*						_preNode;			//记录绘制时候前一时刻的关节点
	// 状态属性
	MouseButton					_DrawingButton;		// 指定用户用哪个按键画
	QColor						_DrawingColor;		// 正在绘制的笔画样式
	float						_DrawingLineWidth;
	PenStyle					_DrawingStyle;
	QColor						_StrokeColor;		// 静态的笔画样式
	float						_StrokeLineWidth;
	PenStyle					_StrokeStyle;
	QColor						_BackGroundColor;	
	uint						_MaxStrokeNum;
	bool						_Drawable;			// 是否可画
	bool						_isDrawGrid;
	//@wy
	int							_MainLimbNum;		//主要运动肢体
	bool						_hasSketchLine;
	
	void						_RenderStrokePaths(QPainter & Painter);
	void						_DrawGrid(QPainter & Painter);
	void						_ClearBackGround(QPainter & Painter);
	void						_SetDefaultParams(void);
	bool						_AddStroke(const QPainterPath & Path, const list<QPointF> & Points);
	//@wy
	void						_Render();
	void						_InitialScene();
public:

	// 公共接口
	bool			GetStroke(uint StrokeOrder, Stroke & outStroke) const;	// 获取笔画
	bool			GetLastStroke(Stroke & outStroke);				// 获取上一次笔画
	void			SetDrawingColor(const QColor & Color);
	void			SetDrawingLineWidth(float LineWidth);
	void			SetDrawingStyle(PenStyle PenStyle);
	void			SetStrokeColor(const QColor & Color);
	void			SetStrokeLineWidth(float LineWidth);
	void			SetStrokeStyle(PenStyle Style);
	void			SetBackGroundColor(const QColor & Color);
	void			SetMaxStrokeNum(uint Num);			// 设置笔画数限制，不能小于当前笔画数量
	uint			StrokesNum(void);					
	bool			AddStroke(const QPainterPath & Path, uint & outStrokeOrder);	
														// 添加一条笔画（通过此方法添加的笔画不会有鼠标路径点,不会触发StrokeDraw）
	//@wy
	void			SetId(int id);
	int             GetId();
	void			AddNode(vector<QPointF> nodesPos);
	void			GetSkeletonNodesPos(vector<QPointF> &outSkeletonNodesPos);
	void			ClearSketchLine();					//清空草绘线条
	void			SetMainLimb(int limb);
signals:
	void			StrokeDrawn(void);					// 笔画被绘制时发出的信号
	void			StrokeAdded(void);					// 笔画被添加时的信号
	void			MaximumStrokeNumber(void);			// 笔画数达到上限时发出的信号
	void			Cleared(void);						// 与clear()连接会导致死循环

	/*@wy*/
	void			RightButtonClicked(void);			//清空键信号
	void			LeftButtonClicked(int);             //左键点击信号,返回Id
	void			AdjustedSkeleton();					//调整骨架信息
public slots:
	void			Undo(void);							// 撤销上一次笔画
	void			Clear(void);						// 清空画板
	void			SetDrawable(bool Enable);			// 设置是否可画(当笔画数达到上限时此函数无效)
};


