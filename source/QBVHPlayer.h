#pragma once

#include <QWidget>
#include <QTimer>
#include <QMouseEvent>
#include <QWheelEvent>
#include "BVHActor.h"
#include "qtd3drenderer.h"

using namespace BVH_ACTOR;

const UINT _DEFAULT_JOINT_SPHERE_SLICES = 8;
const UINT _DEFAULT_JOINT_SPHERE_STACKS = 8;
const UINT _DEFAULT_BONE_CYLINDER_SLICES = 5;
const UINT _DEFAULT_BONE_CYLINDER_STACKS = 5;
const D3DXCOLOR _DEFAULT_JOINT_SPHERE_COLOR(1.0f, 1.0f, 0.0f, 1.0f);
const D3DXCOLOR _DEFAULT_BONE_CYLINDER_COLOR(1.0f, 0.0f, 0.0f, 1.0f);



class QBVHPlayer : public QWidget
{
	Q_OBJECT

protected:
	QPaintEngine *			paintEngine() const;
	VOID					paintEvent(QPaintEvent * event);
	VOID					mouseMoveEvent(QMouseEvent * event);
	VOID					wheelEvent(QWheelEvent * event);
private:
	S_PTR(CBVHActor)		_spBVHActor;
	S_PTR(QtD3DRenderer)	_spRenderer;
	QTimer					_Timer;
	S_PTR(D3DXMATRIX)		_spJointTransform;

	BOOL					_GenerateSkeleton(void);				// 生成骨架模型输入渲染器
	BOOL					_InitScene(void);
	VOID					_UpdateTransforms(void);				// 更新骨架变换至渲染器
	VOID					_Initialize(const QRect & Geometry);
	VOID					_ResetProperties(void);
	VOID					_PlayNextFrame(void);

	// 属性状态
	BOOL					_Initialized;
	BOOL					_HasData;								// 是否拥有有效数据
	BOOL					_PlayLoop;								// 是否循环播放
	float					_PlaySpeedScale;
	float					_JointsSphereRadius;
	float					_BoneCylinderRadius;
	D3DXCOLOR				_JointSphereColor;
	D3DXCOLOR				_BoneCylinderColor;
	UINT					_CurrFrame;
	BOOL					_AcceptMouseControl;					// 相应鼠标操作

public:
	QBVHPlayer(const QRect & Geometry, QWidget *parent,
			   float JointSphereRadius, float BoneCylinderRadius,
		       const D3DXCOLOR & JointColor = _DEFAULT_JOINT_SPHERE_COLOR,
		       const D3DXCOLOR & BoneColor = _DEFAULT_BONE_CYLINDER_COLOR);

	~QBVHPlayer();

	// 公共接口
	BOOL					Load(const string & FileName, float Scale = 1.0f);
	QtD3DRenderer &			Renderer(void);

signals:
	void					DataLoaded(void);						// 不能在定义信号时使用VOID宏
	void					DataLoaded(int, int);					// 携带动画的帧区间
	void					PlayFinished(void);						// 播放完毕的信号
	void					FramePlayed(int);						// 当一帧被播放时				

private slots:
	void					_OnTimeOut(void);

public slots:
	BOOL					Play(float SpeedScale = 3.0f);
	BOOL					Stop(void);
	BOOL					Pause(void);
	BOOL					LastFrame(void);
	BOOL					NextFrame(void);
	BOOL					GotoFrame(int Frame);
};


