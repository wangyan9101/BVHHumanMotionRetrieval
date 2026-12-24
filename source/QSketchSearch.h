#pragma once

/*匹配速算法 @wy */
#include <QWidget>
#include <QPointF>
#include <vector>
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include "QSketchPad.h"

using namespace std;
using namespace Qt;

struct KeyFrameData{
	string name;
	string style;
	int index;
	float viewangle;
	QPointF data[17];
};

enum Limb{Null,Body,RArm,LAam,RLeg,LLeg};

class QSketchSearch : public QWidget
{
	Q_OBJECT
private:
	vector<KeyFrameData> _DataBase;//存储特征数据
	
	KeyFrameData		 _SketchKeyFrame;//草绘特征数据
	vector<KeyFrameData> _ResKeyFrames;//搜索结果特征数据
	vector<vector<QPainterPath>> _ResKeyFramesPaths;//绘制路径
	vector<QPointF>		 _tempFeaturePoints;//临时关节点位置
	//uint				 _SearchOrder;//当累计画到的笔画序号
	uint				 _MaxStrokeNum;
	string				 _Style;
	int				     _LimbNum;

	//1.读取数据库
	void  _NormalizeDataBase();//单位化15个特征向量
	void  _PrintData();//输出数据

	//2.计算草绘特征点、检索关键帧
	void  _ComputeStrokeFeaturePoints(const Stroke & inStroke,vector<QPointF> & outFeaturePoints);//计算每一笔的4个特征点
	void  _ComputeStrokeFeatureData(uint StrokeOrder,vector<QPointF> & inFeaturePoints);//计算每一笔的特征向量数据，并保存
	//3.从数据库匹配出搜索结果(最相近的6帧)
	void  _Search(uint StrokeOrder,KeyFrameData  SketchKeyFrame,vector<KeyFrameData> & outResKeyFrames);
	float _ComputeFrameDis(uint StrokeOrder,KeyFrameData Frame1,KeyFrameData Frame2);//计算2个特征之间的距离
	
	//4.搜索结果计算为Path
	void _ComputeStrokePath(KeyFrameData ResKeyFrame,vector<QPainterPath> & PathStrokes);//关键帧计算为路径
	void _Computecontrol4Points(QPointF point0,QPointF point1,QPointF point2,QPointF point3,vector<QPointF> & outPoints);
public:
	QSketchSearch();
	~QSketchSearch();

	bool ReadDataBase(const string & FileName);//读取特征数据库文件 
	void AddStroke(const Stroke & inStroke);//添加一笔画
	void GetResPath(vector<vector<QPainterPath>> & outPaths);
	bool GetFile(int idPad,string & filename,int & frameindex,float & viewangle);
	vector<QPointF> GetTempNodes();
	void SkeletonNodesPosToKeyFrame(vector<QPointF> inSkeletonNodesPos);

	void SetStyle(string str);
	void UpdateKeyWord(uint StrokeOrder);//更新关键词，更新_SketchKeyFrame的风格

	void SetLimb(int limb);
	void LimbSearch(uint StrokeOrder);//侧重局部肢体特征检索
};
