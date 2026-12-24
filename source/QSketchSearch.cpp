#include "QSketchSearch.h"

QSketchSearch::QSketchSearch()
{
	_MaxStrokeNum = 5;
	_Style = "NULL";
	_LimbNum = 0;
}

QSketchSearch::~QSketchSearch()
{

};

//读取特征数据库文件
bool QSketchSearch::ReadDataBase(const string & FileName)
{
	KeyFrameData tempKFD;
	_DataBase.clear();
	_ResKeyFrames.clear();
	_ResKeyFramesPaths.clear();

	//读取特征数据集
	ifstream File;
	File.open(FileName, ifstream::in);
	if (!File){
		cout<<"cannot open file:"+FileName+"!"<<endl;
		return false;
	}

	char * Line = new char[1024];

	string Label;
	while(File.getline(Line, 1024))
	{
		stringstream LineStream(Line);
		LineStream >> Label;
		if ("FileName" == Label)
		{
			//LineStream>>tempKFD.name;
			//为了解决 包含空格字符 的文件名，选择读取一行的方法
			File.getline(Line, 1024);
			stringstream LineStream(Line);
			tempKFD.name = LineStream.str();
		}
		else if ("Style" == Label)
		{
			LineStream>>tempKFD.style;
		}
		else if ("KeyFrameIndex" == Label)
		{
			LineStream>>tempKFD.index;
		}
		else if ("ViewAngle" == Label)
		{
			LineStream>>tempKFD.viewangle;
		}
		else if ("2DFeaturesData" == Label)
		{
			for(int i=0;i<17;i++){
				LineStream>>tempKFD.data[i].rx()>>tempKFD.data[i].ry();
			}
			_DataBase.push_back(tempKFD);
		}
	}
	File.close();
	delete [] Line;

	//单位化15个向量
	_NormalizeDataBase();
	_PrintData();
	return !_DataBase.empty();
}

void QSketchSearch::_NormalizeDataBase()
{
	double len;
	for(int i=0;i < _DataBase.size();i++){
		for(int j=1;j<16;j++){
			len=_DataBase[i].data[j].rx()*_DataBase[i].data[j].rx()
				+_DataBase[i].data[j].ry()*_DataBase[i].data[j].ry();
			len=sqrt(len);
			_DataBase[i].data[j].rx()/=len;
			_DataBase[i].data[j].ry()/=len;
		}
	}
}

void QSketchSearch::_PrintData()
{
	ofstream OutBvhData("./OutBvhData.txt");
	//调试输出
	for(int i=0;i<_DataBase.size();i++){
		OutBvhData<<"name:"<<_DataBase[i].name<<endl;
		OutBvhData<<"index:"<<_DataBase[i].index<<endl;
		OutBvhData<<"Data:";
		for(int j=0;j<17;j++){
			OutBvhData<<_DataBase[i].data[j].rx()<<" "<<_DataBase[i].data[j].ry()<<" ";
		}
		OutBvhData<<endl;
	}

	OutBvhData.close();
}

void QSketchSearch::_ComputeStrokeFeaturePoints(const Stroke & inStroke,vector<QPointF> & outFeaturePoints)//计算每一笔的4个特征点
{
	
	float   maxDis;
	QPointF beginPoint;
	QPointF endPoint;
	QPointF farthestPoint1;
	QPointF farthestPoint2;

	outFeaturePoints.clear();

	if ( inStroke.StrokeOrder > 4)
			return;

	if ( 4 < inStroke.Points.size()){
		beginPoint = inStroke.Points.front();
		endPoint   = inStroke.Points.back();

		float Dis;//点到线的距离
		float k;//斜率
		QPointF tempPoint;
		int indexPoint1=-1;

		//求第一个最远点
		k=(beginPoint.y()-endPoint.y())/(beginPoint.x()-endPoint.x());
		maxDis = 0.01;
		list<QPointF>::const_iterator p = inStroke.Points.cbegin();
		++p;
		for (; p != inStroke.Points.end(); ++p){
			indexPoint1++;
			tempPoint=(*p);

			Dis = k*tempPoint.x()-tempPoint.y()+beginPoint.y()-k*beginPoint.x();//距离公式正相关

			if ( maxDis < abs(Dis)){
				maxDis = abs(Dis);
				farthestPoint1 = tempPoint;
			}
		}

		farthestPoint2 = farthestPoint1;

		//求第二个最远点,先算出前后两段的拉格朗日点
		QPointF Point2_1;
		QPointF Point2_2;
		
		list<QPointF>::const_iterator p0 = inStroke.Points.cbegin();
		++p0;
		bool    isFormer=true;//判断遍历是否为前半段
		k=(beginPoint.y()-farthestPoint1.y())/(beginPoint.x()-farthestPoint1.x());
		maxDis = 0.01;
		for (; p0 != inStroke.Points.end(); ++p0){
			tempPoint=(*p0);

			if( isFormer){//取出前段拉格朗日点
				Dis = k*tempPoint.x()-tempPoint.y()+beginPoint.y()-k*beginPoint.x();

				if ( maxDis < abs(Dis)){
					maxDis = abs(Dis);
					Point2_1 = tempPoint;
				}

				if ( tempPoint == farthestPoint1){
					k=(endPoint.y()-farthestPoint1.y())/(endPoint.x()-farthestPoint1.x());
					maxDis = 0.01;
					isFormer = false;
				}
			}
			else{
				Dis = k*tempPoint.x()-tempPoint.y()+endPoint.y()-k*endPoint.x();

				if ( maxDis < abs(Dis)){
					maxDis = abs(Dis);
					Point2_2 = tempPoint;
				}
			}
		}

		/*
		float disFormer;
		float disLatter;//拉格朗日与两端点的距离
		disFormer = (beginPoint.x()-farthestPoint1.x())*(beginPoint.x()-farthestPoint1.x())+
			(beginPoint.y()-farthestPoint1.y())*(beginPoint.y()-farthestPoint1.y());

		disLatter = (endPoint.x()-farthestPoint1.x())*(endPoint.x()-farthestPoint1.x())+
			(endPoint.y()-farthestPoint1.y())*(endPoint.y()-farthestPoint1.y());

		
		if ( disFormer > disLatter){
			outFeaturePoints.push_back(beginPoint);
			outFeaturePoints.push_back(Point2_1);
			outFeaturePoints.push_back(farthestPoint1);
			outFeaturePoints.push_back(endPoint);
		}
		else{
			outFeaturePoints.push_back(beginPoint);
			outFeaturePoints.push_back(farthestPoint1);
			outFeaturePoints.push_back(Point2_2);
			outFeaturePoints.push_back(endPoint);
		}
		*/

		outFeaturePoints.push_back(beginPoint);
		outFeaturePoints.push_back(beginPoint);
		outFeaturePoints.push_back(farthestPoint1);
		outFeaturePoints.push_back(endPoint);
		
	}
	
}

void QSketchSearch::_ComputeStrokeFeatureData(uint StrokeOrder,vector<QPointF> & inFeaturePoints)//计算每一笔的特征向量数据，并保存
{
	QPointF tempDir;
	double  len;

	if (  4 <= inFeaturePoints.size() ){

		for (int i = 0; i < 3; i++){
			tempDir.rx() = inFeaturePoints[i+1].x() - inFeaturePoints[i].x();
			tempDir.ry() = inFeaturePoints[i+1].y() - inFeaturePoints[i].y();
			len=tempDir.rx()*tempDir.rx()
				+tempDir.ry()*tempDir.ry();
			len=sqrt(len);
			tempDir.rx()/=len;
			tempDir.ry()/=len;

			//得到计算数据:把显示数据 y坐标要相对 画板倒置
			tempDir.ry() = -tempDir.ry();
			_SketchKeyFrame.data[3*StrokeOrder+1+i] = tempDir;//存到草绘关键帧
		}

	}
	
}

//3.从数据库匹配出搜索结果(最相近的6帧)
void  QSketchSearch::_Search(uint StrokeOrder,KeyFrameData  SketchKeyFrame,vector<KeyFrameData> & outResKeyFrames)
{
	outResKeyFrames.clear();
	if ( 6 < _DataBase.size()){
		list<pair<int,float>> resIDs;//第first帧，距离为second
		float tempDis;
		//按从小到大的顺序插入前6个
		for (int i = 0; i < 6; i++){

			//if(_DataBase[i].style != "run")
			//	continue;

			tempDis = _ComputeFrameDis(StrokeOrder,SketchKeyFrame,_DataBase[i]);
			list<pair<int,float>>::iterator p = resIDs.begin();
			for( ; p != resIDs.end(); p++){
				if( tempDis < (*p).second ){
					resIDs.insert(p,make_pair(i,tempDis));
					break;
				}
			}
			if ( p == resIDs.end() ){
				resIDs.push_back(make_pair(i,tempDis));
			}
		}

		//后面与Res结果集合中的比较，有更小距离的则更新
		for (int i = 6; i < _DataBase.size(); i++){
			
			if ( "NULL" != _Style)
			{
				if(_DataBase[i].style != _Style)
					continue;
			}

			tempDis = _ComputeFrameDis(StrokeOrder,SketchKeyFrame,_DataBase[i]);
			list<pair<int,float>>::iterator p = resIDs.begin();
			for( ; p != resIDs.end(); p++){
				if( tempDis < (*p).second ){
					(*p) = make_pair(i,tempDis);
					break;
				}
			}
		}
		//返回结果帧
		list<pair<int,float>>::iterator p = resIDs.begin();
		for( ; p != resIDs.end(); p++){
			outResKeyFrames.push_back(_DataBase[(*p).first]);
		}
	}
	else{
		outResKeyFrames = _DataBase;
	}
	
}

float QSketchSearch::_ComputeFrameDis(uint StrokeOrder,KeyFrameData Frame1,KeyFrameData Frame2)//计算2个特征之间的距离
{
	float dis=0;

	if ( _LimbNum == 0 ){
		for (int i = 0; i < StrokeOrder+1; i++){
			for (int j = 1; j < 3; j++){
				dis+=1-(Frame1.data[3*i+1+j].x()*Frame2.data[3*i+1+j].x()+Frame1.data[3*i+1+j].y()*Frame2.data[3*i+1+j].y());
			}
		}
	}
	else {
		float lowWeight = 0.8;
		float highWeight = 1+4*(1 - lowWeight);
		float tempdis = 0;
		for (int i = 0; i < StrokeOrder+1; i++){
			for (int j = 1; j < 3; j++){
				tempdis=1-(Frame1.data[3*i+1+j].x()*Frame2.data[3*i+1+j].x()+Frame1.data[3*i+1+j].y()*Frame2.data[3*i+1+j].y());
				if ( i == _LimbNum-1 )
				{
					tempdis*=highWeight;
				} 
				else
				{
					tempdis*=lowWeight;
				}
				dis+=tempdis;
			}
		}
	}
	return dis;
}

//4.搜索结果计算为Path
void QSketchSearch::_ComputeStrokePath(KeyFrameData ResKeyFrame,vector<QPainterPath> & PathStrokes)//关键帧计算为路径
{
	PathStrokes.clear();
	QPointF tempPoint[16];
	//tempPoint[3].rx()=ResKeyFrame.data[0].rx();
	//tempPoint[3].ry()=ResKeyFrame.data[0].ry();

	//关节长度比例
	float boneLength=30;
	float shortscale=0.25;
	//计算躯干4个点
	tempPoint[3]=ResKeyFrame.data[0];
	tempPoint[3].rx()+=100;
	tempPoint[3].ry()+=80;

	tempPoint[2].rx()=tempPoint[3].rx()-ResKeyFrame.data[3].rx()*boneLength;
	tempPoint[2].ry()=tempPoint[3].ry()-ResKeyFrame.data[3].ry()*boneLength;

	tempPoint[1].rx()=tempPoint[2].rx()-ResKeyFrame.data[2].rx()*boneLength;
	tempPoint[1].ry()=tempPoint[2].ry()-ResKeyFrame.data[2].ry()*boneLength;

	tempPoint[0].rx()=tempPoint[1].rx()-ResKeyFrame.data[1].rx()*boneLength;
	tempPoint[0].ry()=tempPoint[1].ry()-ResKeyFrame.data[1].ry()*boneLength;

	//计算右肢3个点
	tempPoint[4].rx()=tempPoint[1].rx()+ResKeyFrame.data[4].rx()*boneLength*shortscale;
	tempPoint[4].ry()=tempPoint[1].ry()+ResKeyFrame.data[4].ry()*boneLength*0.2;

	tempPoint[5].rx()=tempPoint[4].rx()+ResKeyFrame.data[5].rx()*boneLength;
	tempPoint[5].ry()=tempPoint[4].ry()+ResKeyFrame.data[5].ry()*boneLength;

	tempPoint[6].rx()=tempPoint[5].rx()+ResKeyFrame.data[6].rx()*boneLength;
	tempPoint[6].ry()=tempPoint[5].ry()+ResKeyFrame.data[6].ry()*boneLength;

	//计算左肢3个点
	tempPoint[7].rx()=tempPoint[1].rx()+ResKeyFrame.data[7].rx()*boneLength*shortscale;
	tempPoint[7].ry()=tempPoint[1].ry()+ResKeyFrame.data[7].ry()*boneLength*shortscale;

	tempPoint[8].rx()=tempPoint[7].rx()+ResKeyFrame.data[8].rx()*boneLength;
	tempPoint[8].ry()=tempPoint[7].ry()+ResKeyFrame.data[8].ry()*boneLength;

	tempPoint[9].rx()=tempPoint[8].rx()+ResKeyFrame.data[9].rx()*boneLength;
	tempPoint[9].ry()=tempPoint[8].ry()+ResKeyFrame.data[9].ry()*boneLength;

	//计算右腿
	tempPoint[10].rx()=tempPoint[3].rx()+ResKeyFrame.data[10].rx()*boneLength*shortscale;
	tempPoint[10].ry()=tempPoint[3].ry()+ResKeyFrame.data[10].ry()*boneLength*shortscale;

	tempPoint[11].rx()=tempPoint[10].rx()+ResKeyFrame.data[11].rx()*boneLength;
	tempPoint[11].ry()=tempPoint[10].ry()+ResKeyFrame.data[11].ry()*boneLength;

	tempPoint[12].rx()=tempPoint[11].rx()+ResKeyFrame.data[12].rx()*boneLength;
	tempPoint[12].ry()=tempPoint[11].ry()+ResKeyFrame.data[12].ry()*boneLength;

	//计算左腿
	tempPoint[13].rx()=tempPoint[3].rx()+ResKeyFrame.data[13].rx()*boneLength*shortscale;
	tempPoint[13].ry()=tempPoint[3].ry()+ResKeyFrame.data[13].ry()*boneLength*shortscale;

	tempPoint[14].rx()=tempPoint[13].rx()+ResKeyFrame.data[14].rx()*boneLength;
	tempPoint[14].ry()=tempPoint[13].ry()+ResKeyFrame.data[14].ry()*boneLength;

	tempPoint[15].rx()=tempPoint[14].rx()+ResKeyFrame.data[15].rx()*boneLength;
	tempPoint[15].ry()=tempPoint[14].ry()+ResKeyFrame.data[15].ry()*boneLength;

	//得到显示数据:把计算数据 y坐标要相对 画板倒置
	for (int i = 0; i < 16; i++){
		tempPoint[i].ry() = 210 - tempPoint[i].ry();
	}

	QPainterPath Path;
	vector<QPointF> crlPoints;


	Path.moveTo(tempPoint[0]);
	//Path.cubicTo(tempPoint[1],tempPoint[2],tempPoint[3]);
	//Path.lineTo(tempPoint[1]);Path.lineTo(tempPoint[2]);Path.lineTo(tempPoint[3]);


// 	_Computecontrol4Points(tempPoint[0],tempPoint[1],tempPoint[2],tempPoint[3],crlPoints);
// 	if ( crlPoints.size() >= 4){
// 		Path.quadTo(crlPoints[0],tempPoint[1]);
// 		//Path.cubicTo(crlPoints[1],crlPoints[2],tempPoint[2]);
// 		Path.quadTo(crlPoints[1],tempPoint[2]);
// 		Path.quadTo(crlPoints[3],tempPoint[3]);
// 	}
	Path.lineTo(tempPoint[1]);Path.quadTo(tempPoint[2],tempPoint[3]);
	PathStrokes.push_back(Path);

	Path=Path.subtracted(Path);
	Path.moveTo(tempPoint[1]);
	//Path.cubicTo(tempPoint[4],tempPoint[5],tempPoint[6]);
//	Path.lineTo(tempPoint[4]);Path.lineTo(tempPoint[5]);Path.lineTo(tempPoint[6]);

// 	Path.moveTo(tempPoint[1]);
// 	_Computecontrol4Points(tempPoint[1],tempPoint[4],tempPoint[5],tempPoint[6],crlPoints);
// 	if ( crlPoints.size() >= 4){
// 		Path.quadTo(crlPoints[0],tempPoint[4]);
// 		//Path.cubicTo(crlPoints[1],crlPoints[2],tempPoint[2]);
// 		Path.quadTo(crlPoints[1],tempPoint[5]);
// 		Path.quadTo(crlPoints[3],tempPoint[6]);
// 	}
	Path.lineTo(tempPoint[4]);Path.quadTo(tempPoint[5],tempPoint[6]);
	PathStrokes.push_back(Path);

	Path=Path.subtracted(Path);
	Path.moveTo(tempPoint[1]);
	//Path.cubicTo(tempPoint[7],tempPoint[8],tempPoint[9]);
	//Path.lineTo(tempPoint[7]);Path.lineTo(tempPoint[8]);Path.lineTo(tempPoint[9]);
	Path.lineTo(tempPoint[7]);Path.quadTo(tempPoint[8],tempPoint[9]);
	PathStrokes.push_back(Path);

	Path=Path.subtracted(Path);
	Path.moveTo(tempPoint[3]);
	//Path.cubicTo(tempPoint[10],tempPoint[11],tempPoint[12]);
	//Path.lineTo(tempPoint[10]);Path.lineTo(tempPoint[11]);Path.lineTo(tempPoint[12]);
	Path.lineTo(tempPoint[10]);Path.quadTo(tempPoint[11],tempPoint[12]);
	PathStrokes.push_back(Path);

	Path=Path.subtracted(Path);
	Path.moveTo(tempPoint[3]);
	//Path.cubicTo(tempPoint[13],tempPoint[14],tempPoint[15]);
	//Path.lineTo(tempPoint[13]);Path.lineTo(tempPoint[14]);Path.lineTo(tempPoint[15]);
	Path.lineTo(tempPoint[13]);Path.quadTo(tempPoint[14],tempPoint[15]);
	PathStrokes.push_back(Path);
}

void QSketchSearch::_Computecontrol4Points(QPointF point0,QPointF point1,QPointF point2,QPointF point3,vector<QPointF> & outPoints)
{
	QPointF midPoints[3];
	QPointF ctrPoints[4];
	QPointF offset;
	midPoints[0] = (point0+point1)/2;
	midPoints[1] = (point1+point2)/2;
	midPoints[2] = (point2+point3)/2;


	QPointF midmidPoint;
	midmidPoint = (midPoints[0]+midPoints[1])/2;
	offset = point1 - midmidPoint;

	ctrPoints[0] = midPoints[0] + offset;
	ctrPoints[1] = midPoints[1] + offset;

	midmidPoint = (midPoints[1]+midPoints[2])/2;
	offset = point2 - midmidPoint;

	ctrPoints[2] = midPoints[1] + offset;
	ctrPoints[3] = midPoints[2] + offset;

	outPoints.clear();
	outPoints.push_back(ctrPoints[0]);
	outPoints.push_back(ctrPoints[1]);
	outPoints.push_back(ctrPoints[2]);
	outPoints.push_back(ctrPoints[3]);

}


void QSketchSearch::AddStroke(const Stroke & inStroke)
{
	if ( inStroke.StrokeOrder < _MaxStrokeNum && !inStroke.Points.empty() ){
		ofstream OutBvhData("./OutBvhData2.txt");
		//调试输出
		OutBvhData<<"Sketch AddStroke!"<<endl;
		OutBvhData<<"笔画:"<<inStroke.StrokeOrder<<"\n第一个点:"<<inStroke.Points.front().x()<<","<<inStroke.Points.front().y()<<endl;
		OutBvhData<<"笔画:"<<inStroke.StrokeOrder<<"\n最后一个点:"<<inStroke.Points.back().x()<<","<<inStroke.Points.back().y()<<endl;

		//vector<QPointF> tempFeaturePoints;
		_ComputeStrokeFeaturePoints(inStroke,_tempFeaturePoints);

		for (int i= 0; i < _tempFeaturePoints.size(); i++){
			OutBvhData<<i<<":"<<_tempFeaturePoints[i].x()<<","<<_tempFeaturePoints[i].y()<<endl;
		}

		_ComputeStrokeFeatureData(inStroke.StrokeOrder,_tempFeaturePoints);
		for (int i= 0; i < inStroke.StrokeOrder+1; i++){
			OutBvhData<<i*3+1<<" SketchKeyFrame:"<<_SketchKeyFrame.data[i*3+1].x()<<","<<_SketchKeyFrame.data[i*3+1].y()<<endl;
			OutBvhData<<i*3+2<<" SketchKeyFrame:"<<_SketchKeyFrame.data[i*3+2].x()<<","<<_SketchKeyFrame.data[i*3+2].y()<<endl;
			OutBvhData<<i*3+3<<" SketchKeyFrame:"<<_SketchKeyFrame.data[i*3+3].x()<<","<<_SketchKeyFrame.data[i*3+3].y()<<endl;
		}
		_Search(inStroke.StrokeOrder,_SketchKeyFrame,_ResKeyFrames);

		OutBvhData.close();
	}
	
}

void QSketchSearch::GetResPath(vector<vector<QPainterPath>> & outPaths)
{
	vector<QPainterPath> tempPathStrokes;

	_ResKeyFramesPaths.clear();
	for(size_t i = 0; i < _ResKeyFrames.size() && i < 6; i++){
		_ComputeStrokePath(_ResKeyFrames[i],tempPathStrokes);
		_ResKeyFramesPaths.push_back(tempPathStrokes);
	}

	outPaths=_ResKeyFramesPaths;
}

bool QSketchSearch::GetFile(int idPad,string & filename,int & frameindex,float & viewangle)
{
	if (idPad < 0 || static_cast<size_t>(idPad) >= _ResKeyFrames.size())
		return false;
	filename=_ResKeyFrames[idPad].name;
	frameindex=_ResKeyFrames[idPad].index;
	viewangle=_ResKeyFrames[idPad].viewangle;
	return true;
}

vector<QPointF> QSketchSearch::GetTempNodes()
{
	return _tempFeaturePoints;
}

void QSketchSearch::SkeletonNodesPosToKeyFrame(vector<QPointF> inSkeletonNodesPos)
{
	ofstream OutBvhData("./SkeletonNodesPosToKeyFrame.txt");


	int maxOrder = inSkeletonNodesPos.size()/4-1;

	vector<QPointF> tempStrokeNodesPos;
	for (int StrokeOrder = 0 ; StrokeOrder < maxOrder+1 ; StrokeOrder++){
		tempStrokeNodesPos.clear();
		for (int j = 0; j < 4 ; j++){
			tempStrokeNodesPos.push_back(inSkeletonNodesPos[StrokeOrder*4+j]);
		}
		_ComputeStrokeFeatureData(StrokeOrder,tempStrokeNodesPos);
	}

	_Search(maxOrder,_SketchKeyFrame,_ResKeyFrames);

	OutBvhData.close();
}

void QSketchSearch::SetStyle(string str)
{
	_Style = str;
}

void QSketchSearch::UpdateKeyWord(uint StrokeOrder)
{
	if ( StrokeOrder >= _MaxStrokeNum)
	{
		StrokeOrder = _MaxStrokeNum-1;
	}
	_Search(StrokeOrder,_SketchKeyFrame,_ResKeyFrames);
}

void QSketchSearch::SetLimb(int limb)
{
	_LimbNum = limb;
}

void QSketchSearch::LimbSearch(uint StrokeOrder)
{
	if ( StrokeOrder >= _MaxStrokeNum)
	{
		StrokeOrder = _MaxStrokeNum-1;
	}
	_Search(StrokeOrder,_SketchKeyFrame,_ResKeyFrames);
}
