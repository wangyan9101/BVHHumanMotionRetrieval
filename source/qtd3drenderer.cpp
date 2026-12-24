#include "qtd3drenderer.h"

QtD3DRenderer::QtD3DRenderer(QWidget * TargetWidget) :
	_pWidget(TargetWidget),
	_hWnd(NULL),
	_Camera()
{
	_ResetProperties();
}


QtD3DRenderer::~QtD3DRenderer()
{
	if (_isInitialized)
		_Terminate();
}

// 初始化D3D资源
BOOL QtD3DRenderer::_Initialize()
{
	_pWidget->setAttribute(Qt::WA_PaintOnScreen, TRUE);
	_pWidget->setAttribute(Qt::WA_NoSystemBackground, TRUE);
	_pWidget->setAutoFillBackground(FALSE);

	LPDIRECT3D9 pd3d = Direct3DCreate9(D3D_SDK_VERSION);
	if (!pd3d)
		return FALSE;
	_spd3d = S_PTR(IDirect3D9)(pd3d, [] (IDirect3D9 * p) { SAFE_RELEASE(p) });

	// 检验兼容性
	D3DCAPS9 caps;
	pd3d->GetDeviceCaps(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps);
	if (!(caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT))
		return FALSE;
	DWORD AvailableLevel;
	if (_isAntialiased){
		if (FAILED(pd3d->CheckDeviceMultiSampleType(D3DADAPTER_DEFAULT,
													D3DDEVTYPE_HAL, _DEFAULT_BACKBUFFER_FORMAT, TRUE,
													D3DMULTISAMPLE_4_SAMPLES, &AvailableLevel)))
			return FALSE;

		if (AvailableLevel < 4)
			return FALSE;
	}

	// 绘图创建设备
	D3DPRESENT_PARAMETERS d3dpp;
	d3dpp.BackBufferWidth			= _pWidget->size().width();
	d3dpp.BackBufferHeight			= _pWidget->size().height();
	d3dpp.BackBufferFormat			= _DEFAULT_BACKBUFFER_FORMAT;
	d3dpp.BackBufferCount			= 1;
	d3dpp.MultiSampleType			= _isAntialiased ? D3DMULTISAMPLE_4_SAMPLES : D3DMULTISAMPLE_NONE;
	d3dpp.MultiSampleQuality		= _isAntialiased ? AvailableLevel : 0;
	d3dpp.SwapEffect				= D3DSWAPEFFECT_DISCARD;
	d3dpp.hDeviceWindow				= _hWnd;
	d3dpp.Windowed					= TRUE;
	d3dpp.EnableAutoDepthStencil	= TRUE;
	d3dpp.AutoDepthStencilFormat	= _DEFAULT_DS_FORMAT;
	d3dpp.Flags						= 0;
	d3dpp.FullScreen_RefreshRateInHz	= D3DPRESENT_RATE_DEFAULT;
	d3dpp.PresentationInterval		= D3DPRESENT_INTERVAL_IMMEDIATE;

	LPDIRECT3DDEVICE9 pd3dDevice;
	if (FAILED(pd3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, _hWnd,
		D3DCREATE_HARDWARE_VERTEXPROCESSING, &d3dpp, &pd3dDevice)))
		return FALSE;
	_spd3dDevice =  S_PTR(IDirect3DDevice9)(pd3dDevice, [] (IDirect3DDevice9 * p) { SAFE_RELEASE(p) });

	return TRUE;
}

// 初始化绘图环境
BOOL QtD3DRenderer::Initialize(BOOL isAntialiased)
{
	if (_isInitialized)
		return TRUE;

	_isAntialiased	= isAntialiased;
	_hWnd			= (HWND)_pWidget->winId();

	BOOL Res;
	if (Res = _Initialize())
		_isInitialized = TRUE;
	return Res;
}

// 释放D3D资源
BOOL QtD3DRenderer::_Terminate(void)
{
	_spd3dDevice.reset();
	_spd3d.reset();

	// 释放网格
	for (auto & pObj : _pObjects)
		SAFE_RELEASE(pObj._pMesh)
	_pObjects.clear();

	// 释放纹理
	for (auto & pTex : _pTextures)
		SAFE_RELEASE(pTex)
	_pTextures.clear();

	_ResetProperties();
	
	return TRUE;
}

// 销毁绘图环境
BOOL QtD3DRenderer::Terminate(void)
{
	if (!_isInitialized)
		return FALSE;

	BOOL Res;
	if (Res = _Terminate())
		_isInitialized = FALSE;
	return Res;
}


VOID QtD3DRenderer::_ResetProperties(void)
{
	_isInitialized		= FALSE;
	_isAntialiased		= FALSE;
	_RenderSpecular		= FALSE;
	_LightingEnable		= TRUE;
	_BackGrounColor		= _DEFAULT_BACKGROUND_COLOR;
	_CastShadow			= FALSE;
}


VOID QtD3DRenderer::_PreRender(void)
{
	_Camera.OnPreRender(_spd3dDevice.get());

	_spd3dDevice->SetRenderState(D3DRS_LIGHTING, _LightingEnable);
	_spd3dDevice->SetRenderState(D3DRS_SPECULARENABLE, _RenderSpecular);
	_spd3dDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
}


BOOL QtD3DRenderer::_Render(void)
{
	IDirect3DDevice9 * pDevice = _spd3dDevice.get();
	pDevice->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, _BackGrounColor, 1.0f, 0);
	pDevice->BeginScene();

	UINT Index = 0;
	for (auto & Obj : _pObjects){
		if (!Obj._Visible) continue;

		if (NULL != _pTextures[Index])
			_spd3dDevice->SetTexture(0, _pTextures[Index]);

		_spd3dDevice->SetMaterial(&Obj._Material.MatD3D);

		_spd3dDevice->SetTransform(D3DTS_WORLD, &Obj._Transform);
		for (UINT SubsetID = 0; SubsetID < Obj._NumSubSets; ++SubsetID)
			Obj._pMesh->DrawSubset(SubsetID);

		Index++;
	}

	pDevice->EndScene();
	HRESULT hr = pDevice->Present(0, 0, 0, 0);

	if (FAILED(hr)) return FALSE;
	else return TRUE;
}


BOOL QtD3DRenderer::Update(void)
{
	if (!_isInitialized)
		return FALSE;

	_PreRender();
	return _Render();
}


D3DOBJECT QtD3DRenderer::_CreateObject(const _QtD3DObject & Object, IDirect3DTexture9 * pTexture)
{
	if (!_isInitialized)
		return -1;

	_pObjects.push_back(Object);
	_pTextures.push_back(pTexture);

	return _pObjects.size() - 1;
}


D3DOBJECT QtD3DRenderer::CreateTeapot(const D3DXVECTOR3 & Pos, D3DXCOLOR DiffuseColor)
{
	ID3DXMesh * pTeapot;
	IDirect3DDevice9 * pd3dDevice = _spd3dDevice.get();
	if (FAILED(D3DXCreateTeapot(pd3dDevice, &pTeapot, NULL)))
		return -1;

	_QtD3DObject Obj(pTeapot, 1);
	Obj._Material = _CreateDefaultMaterial(DiffuseColor);

	D3DXMATRIX Translation;
	D3DXMatrixTranslation(&Translation, Pos.x, Pos.y, Pos.z);
	Obj._Transform = Translation;

	return _CreateObject(Obj, NULL);
}


D3DLIGHT QtD3DRenderer::_CreateLight(const D3DLIGHT9 & Light)
{
	if (!_isInitialized)
		return -1;

	if (_Lights.size() == _MAX_ACTIVE_LIGHT_NUMBER)
		return -1;

	HRESULT hr;
	hr = _spd3dDevice->SetLight(_Lights.size(), &Light);
	if (FAILED(hr))
		return -1;

	_spd3dDevice->LightEnable(_Lights.size(), TRUE);
	_Lights.push_back(Light);
	return _Lights.size() - 1;
}


D3DLIGHT QtD3DRenderer::CreateDirectionalLight(const D3DXVECTOR3 & Dir, D3DXCOLOR Color)
{
	D3DLIGHT9 Light;
	ZeroMemory(&Light, sizeof(D3DLIGHT9));
	Light.Type = D3DLIGHT_DIRECTIONAL;
	Light.Diffuse.r = Color.r;
	Light.Diffuse.g = Color.g;
	Light.Diffuse.b = Color.b;
	Light.Ambient.r = Color.r * 0.3f;
	Light.Ambient.g = Color.g * 0.3f;
	Light.Ambient.b = Color.b * 0.3f;
	Light.Specular.r = 0.8f;
	Light.Specular.g = 0.8f;
	Light.Specular.b = 0.8f;
	D3DXVECTOR3 NLightVec;
	D3DXVec3Normalize(&NLightVec, &Dir);
	Light.Direction = NLightVec;
	return _CreateLight(Light);
}


_QtD3DCamera & QtD3DRenderer::Camera(void)
{
	return _Camera;
}


BOOL QtD3DRenderer::SetObjectTransform(D3DOBJECT Object, const D3DXMATRIX & Transform)
{
	if (Object >= _pObjects.size())
		return false;

	_pObjects[Object]._Transform = Transform;
	return true;
}


D3DOBJECT QtD3DRenderer::CreateCylinder(const D3DXVECTOR3 & Pos, float Radius1, float Radius2, float Length,
										UINT Slices, UINT Stacks, D3DXCOLOR DiffuseColor)
{
	ID3DXMesh * pCylinder;
	IDirect3DDevice9 * pd3dDevice = _spd3dDevice.get();
	if (FAILED(D3DXCreateCylinder(pd3dDevice, Radius1, Radius2, Length, Slices, Stacks, &pCylinder, NULL)))
		return -1;

	_QtD3DObject Obj(pCylinder, 1);
	Obj._Material = _CreateDefaultMaterial(DiffuseColor);

	D3DXMATRIX Translation;
	D3DXMatrixTranslation(&Translation, Pos.x, Pos.y, Pos.z);
	Obj._Transform = Translation;

	return _CreateObject(Obj, NULL);
}


D3DOBJECT QtD3DRenderer::CreateSphere(const D3DXVECTOR3 & Pos, float Radius, UINT Slices, UINT Stacks, D3DXCOLOR DiffuseColor)
{
	ID3DXMesh * pSphere;
	IDirect3DDevice9 * pd3dDevice = _spd3dDevice.get();
	if (FAILED(D3DXCreateSphere(pd3dDevice, Radius, Slices, Stacks, &pSphere, NULL)))
		return -1;

	_QtD3DObject Obj(pSphere, 1);
	Obj._Material = _CreateDefaultMaterial(DiffuseColor);

	D3DXMATRIX Translation;
	D3DXMatrixTranslation(&Translation, Pos.x, Pos.y, Pos.z);
	Obj._Transform = Translation;

	return _CreateObject(Obj, NULL);
}


D3DXMATERIAL QtD3DRenderer::_CreateDefaultMaterial(D3DXCOLOR DiffuseColor)
{
	D3DXMATERIAL mtrl;
	ZeroMemory(&mtrl, sizeof(D3DXMATERIAL));
	mtrl.pTextureFilename = NULL;
	mtrl.MatD3D.Ambient.a = 1.0f;
	mtrl.MatD3D.Ambient.r = 0.5f;
	mtrl.MatD3D.Ambient.g = 0.5f;
	mtrl.MatD3D.Ambient.b = 0.5f;
	mtrl.MatD3D.Diffuse.a = DiffuseColor.a;
	mtrl.MatD3D.Diffuse.r = DiffuseColor.r;
	mtrl.MatD3D.Diffuse.g = DiffuseColor.g;
	mtrl.MatD3D.Diffuse.b = DiffuseColor.b;
	mtrl.MatD3D.Specular.a = 1.0f;
	mtrl.MatD3D.Specular.r = 0.8f;
	mtrl.MatD3D.Specular.g = 0.8f;
	mtrl.MatD3D.Specular.b = 0.8f;
	mtrl.MatD3D.Power = 50.0f;
	return mtrl;
}


BOOL QtD3DRenderer::Clear(void)
{
	if (_pObjects.empty())
		return FALSE;

	// 释放网格
	for (auto & pObj : _pObjects)
		SAFE_RELEASE(pObj._pMesh)
	_pObjects.clear();

	// 释放纹理
	for (auto & pTex : _pTextures)
		SAFE_RELEASE(pTex)
	_pTextures.clear();
	
	return TRUE;
}


VOID QtD3DRenderer::SetBackGroundColor(D3DCOLOR Color)
{
	_BackGrounColor = Color;
}