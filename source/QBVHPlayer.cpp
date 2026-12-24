#include "QBVHPlayer.h"
QBVHPlayer::QBVHPlayer(const QRect & Geometry, QWidget *parent,
					   float JointSphereRadius, float BoneCylinderRadius,
					   const D3DXCOLOR & JointColor,
					   const D3DXCOLOR & BoneColor) : QWidget(parent),
					   _JointsSphereRadius(JointSphereRadius), _BoneCylinderRadius(BoneCylinderRadius),
					   _JointSphereColor(JointColor), _BoneCylinderColor(BoneColor)
					   
{
	_ResetProperties();
	_Initialize(Geometry);
}


VOID QBVHPlayer::_Initialize(const QRect & Geometry)
{
	setGeometry(Geometry);
	// 初始化渲染器
	QtD3DRenderer * pRenderer = new QtD3DRenderer(this);
	_spRenderer = S_PTR(QtD3DRenderer)(pRenderer, [](QtD3DRenderer * p){ if (p) { delete p; p = NULL; } });
	_Initialized = _spRenderer->Initialize();
	// 初始化场景
	// 添加一个平行光源
	_spRenderer->CreateDirectionalLight(D3DXVECTOR3(0.0f, -1.0f, 1.0f), D3DXCOLOR(1.0f, 1.0f, 1.0f, 1.0f));

	// 建立连接
	connect(&_Timer, SIGNAL(timeout()), this, SLOT(_OnTimeOut()));

	setMouseTracking(TRUE);
}


QBVHPlayer::~QBVHPlayer()
{
}


QPaintEngine * QBVHPlayer::paintEngine() const
{
	return NULL;
}


VOID QBVHPlayer::paintEvent(QPaintEvent * event)
{
	if (_HasData)
		_UpdateTransforms();
	if (_Initialized)
		_spRenderer->Update();

}


BOOL QBVHPlayer::Load(const string & FileName, float Scale)
{
	_Timer.stop();
	_CurrFrame = 0;

	// 释放之前的bvh数据
	_spBVHActor.reset();
	_spJointTransform.reset();

	CBVHActor * pBVHActor = new CBVHActor(FileName, Scale);
	if (!(_HasData = pBVHActor->HasValidData()))
		return FALSE;
	_spBVHActor = S_PTR(CBVHActor)(pBVHActor, [](CBVHActor * p){ if (p) { delete p; p = NULL; } });

	D3DXMATRIX * pTransforms = new D3DXMATRIX[_spBVHActor->GetNumJoints()];
	if (!pTransforms){
		_HasData = FALSE;
		_spBVHActor.reset();
		return FALSE;
	}
	_spJointTransform = S_PTR(D3DXMATRIX)(pTransforms, [](D3DXMATRIX * p){ if (p) { delete [] p; p = NULL; } });
	emit DataLoaded(0, _spBVHActor->GetNumFrames() - 1);

	_GenerateSkeleton();
	_InitScene();

	update();
	return TRUE;
}


BOOL QBVHPlayer::_GenerateSkeleton(void)
{

	// 释放渲染器中的网格资源
	_spRenderer->Clear();

	int NumJoints = _spBVHActor->GetNumJoints();
	int NumBones = _spBVHActor->GetNumBones();
	vector<float> BoneLength = _spBVHActor->GetBonesLength();

	D3DXVECTOR3 Origin(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < NumJoints; ++i){
		_spRenderer->CreateSphere(Origin, _JointsSphereRadius, 
								  _DEFAULT_JOINT_SPHERE_SLICES, _DEFAULT_JOINT_SPHERE_STACKS,
								  _JointSphereColor);
	}

	for (int i = 0; i < NumBones; ++i){
		_spRenderer->CreateCylinder(Origin, _BoneCylinderRadius, _BoneCylinderRadius, BoneLength[i], 
									_DEFAULT_BONE_CYLINDER_SLICES, _DEFAULT_BONE_CYLINDER_STACKS, _BoneCylinderColor);
	}

	return TRUE;
}


BOOL QBVHPlayer::_InitScene(void)
{
	int NumJoints = _spBVHActor->GetNumJoints();
	int NumBones = _spBVHActor->GetNumBones();

	_spRenderer->CreateCylinder(D3DXVECTOR3(0.0f, -0.5f, 0.0f), 64.0f, 64.0f, 1.0f, 32, 2, D3DXCOLOR(0.7f, 0.7f, 0.7f, 1.0f));
	D3DXMATRIX RotMat;
	D3DXMatrixRotationX(&RotMat, -D3DX_PI * 0.5f);
	_spRenderer->SetObjectTransform(NumJoints + NumBones, RotMat);
	return TRUE;
}


VOID QBVHPlayer::_ResetProperties(void)
{
	_Initialized	= FALSE;
	_HasData		= FALSE;
	_PlayLoop		= TRUE;
	_PlaySpeedScale	= 1.0f;
	_CurrFrame		= 0;
	_AcceptMouseControl = TRUE;
}


VOID QBVHPlayer::_UpdateTransforms(void)
{
	

	D3DXMATRIX * pJointTransform = _spJointTransform.get();
	_spBVHActor->GetJointsTransform(pJointTransform, _CurrFrame);
	int NumJoint = _spBVHActor->GetNumJoints(), NumBone = _spBVHActor->GetNumBones();

	// 更新关节变换
	for (UINT i = 0; i < NumJoint; ++i){
		_spRenderer->SetObjectTransform(i, pJointTransform[i]);
	}

	// 更新骨骼变换
	for (UINT i = 0; i < NumBone; ++i){
		D3DXMATRIX Offset, InitRotMat, TransformMat;
		D3DXMatrixTranslation(&Offset, 0.0f, 0.0f, _spBVHActor->GetBonesLength()[i] * 0.5f);
		InitRotMat = _spBVHActor->GetBonesInitRotation()[i];
		TransformMat = pJointTransform[_spBVHActor->GetJointAdjacency()[i].first];
		D3DXMATRIX FinalMat = Offset * InitRotMat * TransformMat;
		_spRenderer->SetObjectTransform(NumJoint + i, FinalMat);
	}

	// 将摄像机对准骨骼根结点
	D3DXVECTOR3 RootPos(pJointTransform[0]._41, pJointTransform[0]._42, pJointTransform[0]._43);
	_spRenderer->Camera().SetTarget(RootPos);
}


void QBVHPlayer::_OnTimeOut(void)
{
	_PlayNextFrame();
}


BOOL QBVHPlayer::Play(float SpeedScale)
{
	if (!_HasData)
		return FALSE;

	UINT Interval = _spBVHActor->GetFrameTime() * 1000.0f / SpeedScale;
	// 建立计时循环
	_Timer.start(Interval);
	return TRUE;
}


BOOL QBVHPlayer::Stop(void)
{
	if (!_HasData)
		return FALSE;

	_Timer.stop();
	_CurrFrame = 0;
	emit FramePlayed(0);
	update();
	return TRUE;
}


BOOL QBVHPlayer::Pause(void)
{
	if (!_HasData)
		return FALSE;

	_Timer.stop();
	return TRUE;
}


BOOL QBVHPlayer::NextFrame(void)
{
	if (!_HasData)
		return FALSE;

	_PlayNextFrame();
	return TRUE;
}


BOOL QBVHPlayer::LastFrame(void)
{
	if (!_HasData)
		return FALSE;

	if (_CurrFrame > 0) --_CurrFrame;
	emit FramePlayed(_CurrFrame);

	update();
	return TRUE;
}


BOOL QBVHPlayer::GotoFrame(int Frame)
{
	if (!_HasData)
		return FALSE;

	//Pause();

	if (Frame >= 0 && Frame < _spBVHActor->GetNumFrames())
		_CurrFrame = Frame;

	update();
	return TRUE;
}


VOID QBVHPlayer::_PlayNextFrame(void)
{
	update();
	_CurrFrame++;
	if (_CurrFrame == _spBVHActor->GetNumFrames()){
		if (_PlayLoop)
			_CurrFrame = 0;
		else
			Stop();
	}
	emit FramePlayed(_CurrFrame);
}


QtD3DRenderer &	QBVHPlayer::Renderer(void)
{
	return *_spRenderer;
}


VOID QBVHPlayer::mouseMoveEvent(QMouseEvent * event)
{
	static BOOL InitFlag = TRUE;
	static QPointF p0, p1;

	if (!InitFlag){
		p0 = p1;
		p1 = event->position();
	}
	else{
		p1 = event->position();
		p0 = p1;
		InitFlag = FALSE;
	}

	if (_AcceptMouseControl){
		if (event->buttons() & Qt::LeftButton){
			QPointF Delta = p1 - p0;
			_spRenderer->Camera().RotateOnHorizontal(Delta.x() * D3DX_PI / 180.0f);
			_spRenderer->Camera().RotateOnVertical(-Delta.y() * D3DX_PI / 180.0f);
			update();
		}
		else if(event->buttons() & Qt::RightButton){
			_spRenderer->Camera().ResetView();
			//_spRenderer->Camera().RotateOnHorizontal(30* D3DX_PI/ 180.0f );
		}
	}
}


VOID QBVHPlayer::wheelEvent(QWheelEvent * event)
{
	if (_AcceptMouseControl){
		if (event->angleDelta().y() > 0)
		_spRenderer->Camera().MoveOnRollAxis(0.8f);
	else if (event->angleDelta().y() < 0)
		_spRenderer->Camera().MoveOnRollAxis(1.1f);

	update();
	}
}