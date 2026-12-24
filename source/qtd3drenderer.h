#pragma once

#include <QtWidgets/QWidget>
#include <d3d9.h>
#include <d3dx9.h>
#include <vector>
#include <memory>

#define SAFE_RELEASE(p) { if (p) { (p)->Release(); (p) = NULL; } }
#define S_PTR(t) shared_ptr<t>

const D3DFORMAT _DEFAULT_BACKBUFFER_FORMAT	= D3DFMT_X8R8G8B8;
const D3DFORMAT _DEFAULT_DS_FORMAT			= D3DFMT_D24S8;
const D3DCOLOR _DEFAULT_BACKGROUND_COLOR	=  D3DCOLOR_ARGB(255, 0, 0, 255);
const UINT _MAX_ACTIVE_LIGHT_NUMBER			= 8;

typedef UINT D3DOBJECT;
typedef UINT D3DLIGHT;

using namespace std;




//
// D3DObject
//
struct _QtD3DObject
{
	LPD3DXMESH		_pMesh;
	UINT			_NumSubSets;
	D3DXMATRIX		_Transform;
	D3DXMATERIAL	_Material;
	BOOL			_Visible;

	_QtD3DObject(LPD3DXMESH pMesh, UINT NumSubsets) : 
				 _pMesh(pMesh),
				 _NumSubSets(NumSubsets),
				 _Visible(TRUE)
	{
		D3DXMatrixIdentity(&_Transform);
	}
};



//
// 一个卫星式摄像机
//
class _QtD3DCamera
{
private:
	D3DXMATRIX	_ViewMat;
	D3DXMATRIX	_ProjMat;
	float		_Aspect, _FarClip, _NearClip, _FOV;
	D3DXVECTOR3 _Pos, _Target, _VecUp;						// _pos是以_target为原点的相对位置

	VOID _Update(void)
	{
		D3DXVECTOR3 AbsPos = _Target + _Pos;
		D3DXMatrixLookAtLH(&_ViewMat, & AbsPos, &_Target, &_VecUp);
		D3DXMatrixPerspectiveFovLH(&_ProjMat, _FOV, _Aspect, _NearClip, _FarClip);
	}

public:
	_QtD3DCamera(D3DXVECTOR3 Pos = D3DXVECTOR3(0.0f, 10.0f, -30.0f),
				 D3DXVECTOR3 Target = D3DXVECTOR3(0.0f, 10.0f, 0.0f),
				 D3DXVECTOR3 VecUp = D3DXVECTOR3(0.0f, 1.0f, 0.0f),
				 float Aspect = 4.0f / 3.0f, float FarClip = 1000.0f, float NearClip = 1.0f, float FOV = D3DX_PI * 0.5f) :
				 _Pos(Pos), _Target(Target), _VecUp(VecUp),
				 _Aspect(Aspect), _FarClip(FarClip), _NearClip(NearClip), _FOV(FOV)
	{
		_Update();
	}

	const D3DXMATRIX & GetViewMatrix(void) const
	{
		return _ViewMat;
	}

	const D3DXMATRIX & GetProjMatrix(void) const
	{
		return _ViewMat;
	}

	VOID OnPreRender(IDirect3DDevice9 * pd3dDevice)
	{
		pd3dDevice->SetTransform(D3DTS_VIEW, &_ViewMat);
		pd3dDevice->SetTransform(D3DTS_PROJECTION, &_ProjMat);
	}
	/*@wy 重置摄像机视角 */
	VOID ResetView()
	{
		_Pos = D3DXVECTOR3(0.0f, 10.0f, -30.0f);
		_VecUp = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
		_Update();
	}
	// 在水平面上公转
	VOID RotateOnHorizontal(float DeltaRad)
	{
		D3DXMATRIX Rot;
		D3DXMatrixRotationY(&Rot, DeltaRad);
		D3DXVECTOR4 Vec;
		// 更新位置
		D3DXVec3Transform(&Vec, &_Pos, &Rot);
		_Pos.x = Vec.x; _Pos.y = Vec.y; _Pos.z = Vec.z;
		// 更新up向量
		D3DXVec3Transform(&Vec, &_VecUp, &Rot);
		_VecUp.x = Vec.x; _VecUp.y = Vec.y; _VecUp.z = Vec.z;
		_Update();
	}
	// 在垂直面上公转
	VOID RotateOnVertical(float DeltaRad)
	{
		// 计算出旋转轴
		D3DXVECTOR3 RotVec;
		D3DXVec3Cross(&RotVec, &_VecUp, &_Pos);
		D3DXVec3Normalize(&RotVec, &RotVec);
		// 构造旋转矩阵
		D3DXMATRIX RotMat;
		D3DXMatrixRotationAxis(&RotMat, &RotVec, DeltaRad);
		D3DXVECTOR4 Vec;
		// 更新位置
		D3DXVec3Transform(&Vec, &_Pos, &RotMat);
		_Pos.x = Vec.x; _Pos.y = Vec.y; _Pos.z = Vec.z;
		// 更新up向量
		D3DXVec3Transform(&Vec, &_VecUp, &RotMat);
		_VecUp.x = Vec.x; _VecUp.y = Vec.y; _VecUp.z = Vec.z;
		_Update();
	}
	// 在摄像机的前（roll）轴上移动
	VOID MoveOnRollAxis(float ScaleFactor)
	{
		_Pos *= ScaleFactor;
		_Update();
	}
	// 设置fov
	VOID SetFOV(float fov)
	{
		if (fov < 0.0f || fov >= D3DX_PI)
			return;
		_FOV = fov;
		_Update();
	}
	// 设置长宽比
	VOID SetAspect(float Aspect)
	{
		if (Aspect <= 0.0f)
			return;
		_Aspect = Aspect;
		_Update();
	}
	// 设置注视目标
	VOID SetTarget(const D3DXVECTOR3 & Target)
	{
		_Target = Target;
		_Update();
	}

	const D3DXVECTOR3 & Position(void)
	{
		return _Pos;
	}
};



//
// 这个类负责在Widget上渲染D3D图像
//
class QtD3DRenderer
{
private:
	QWidget *				_pWidget;
	HWND					_hWnd;
	S_PTR(IDirect3D9)		_spd3d;
	S_PTR(IDirect3DDevice9)	_spd3dDevice;
	vector<_QtD3DObject>	_pObjects;
	vector<LPDIRECT3DTEXTURE9>	_pTextures;
	vector<D3DLIGHT9>		_Lights;
	_QtD3DCamera			_Camera;

	// 状态属性
	BOOL					_isInitialized;
	BOOL					_isAntialiased;
	BOOL					_RenderSpecular;
	BOOL					_LightingEnable;
	D3DCOLOR				_BackGrounColor;
	BOOL					_CastShadow;

	// 内部函数
	BOOL					_Initialize(void);
	BOOL					_Terminate(void);
	VOID					_ResetProperties(void);
	VOID					_PreRender(void);
	BOOL					_Render(void);
	D3DOBJECT				_CreateObject(const _QtD3DObject & Object, IDirect3DTexture9 * pTexture);
	D3DLIGHT				_CreateLight(const D3DLIGHT9 & Light);
	D3DXMATERIAL 			_CreateDefaultMaterial(D3DXCOLOR DiffuseColor);

public:
	QtD3DRenderer(QWidget * TargetWidget);
	~QtD3DRenderer();

	// 公共接口
	BOOL		Initialize(BOOL isAntialiased = FALSE);
	BOOL		Terminate(void);
	D3DOBJECT	CreateTeapot(const D3DXVECTOR3 & Pos, D3DXCOLOR DiffuseColor);
	D3DOBJECT	CreateCylinder(const D3DXVECTOR3 & Pos, float Radius1, float Radius2, float Length,
							   UINT Slices, UINT Stacks, D3DXCOLOR DiffuseColor);
	D3DOBJECT	CreateSphere(const D3DXVECTOR3 & Pos, float Radius, UINT Slices, UINT Stacks, D3DXCOLOR DiffuseColor);
	D3DLIGHT	CreateDirectionalLight(const D3DXVECTOR3 & Dir, D3DXCOLOR Color);
	BOOL		SetObjectTransform(D3DOBJECT Object, const D3DXMATRIX & Transform);
	VOID		SetBackGroundColor(D3DCOLOR Color);

	_QtD3DCamera &		Camera(void);

public slots:
	BOOL		Update(void);
	BOOL		Clear(void);
};


