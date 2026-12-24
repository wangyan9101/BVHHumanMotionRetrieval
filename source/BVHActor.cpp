#pragma warning (disable : 4100)

#include "BVHActor.h"

using namespace BVH_ACTOR;

CBVHActor::CBVHActor(const string & FileName, float Scale, int MaxLineCount) :
					_BVHName(FileName), _HasValidData(false),
					_pJointManager(NULL), _Scale(Scale),
					_NumFrames(0), _FrameTime(0.0f), _MaxLineCount(MaxLineCount), _NumBones(0), _NumJoints(0),
					_JointAdjacency()				
{
	if (_LoadFile())
		_HasValidData = true;

	if (_HasValidData)
		_CheckJointAdjacency(_pJointManager->GetRoot(), _JointAdjacency, -1);

	if (_HasValidData)
		_ComputeBoneInitInfo(_pJointManager->GetRoot(), _JointInitRotation, _BoneLength);
}


CBVHActor::~CBVHActor(void)
{
	if (_pJointManager)
		delete _pJointManager;
}

bool CBVHActor::_LoadFile(void)
{
	ifstream File;
	File.open(_BVHName, ifstream::in);
	if (!File)
		return false;

	char * Line = new char[_MaxLineCount];
	if (!Line) 
	{
		File.close();
		return false;
	}

	string Substr;
	while(File.getline(Line, _MaxLineCount))
	{
		stringstream LineStream(Line);
		LineStream >> Substr;
		if ("HIERARCHY" == Substr)
		{
			File.getline(Line, _MaxLineCount);
			stringstream JointHead(Line);
			Joint * Root = _ReadHierarchy(File, NULL, JointHead);
			if (!Root)
			{
				File.close();
				delete [] Line;
				return false;
			}
			_pJointManager = new CJointsManager(Root);
		}
		else if("MOTION" == Substr)
		{
			if (!_ReadMotions(File, _pJointManager->GetRoot()))
			{
				File.close();
				delete [] Line;
				return false;
			}
		}
		else
		{
			// 未知的信息
		}
	}

	File.close();
	delete [] Line;
	return true;
}

Joint *	CBVHActor::_ReadHierarchy(ifstream & FileStream, Joint * pParent, stringstream & LastLine)
{
	char * Line = new char[_MaxLineCount];
	if (!Line)
		return NULL;

	Joint * pCurrJoint = NULL;
	Vector3D Offset;
	string SubStr, JointName;

	LastLine >> SubStr >> JointName;

	while(FileStream.getline(Line, _MaxLineCount))
	{
		stringstream OriginStream(Line);
		OriginStream >> SubStr;
		if ("OFFSET" == SubStr)				// offset
		{
			stringstream LineStream(Line);
			LineStream >> SubStr >> Offset.x >> Offset.y >> Offset.z;
			Offset.x *= _Scale;
			Offset.y *= _Scale;
			Offset.z *= _Scale;
			pCurrJoint = new Joint(JointName, Offset, pParent);
			_NumJoints++;
		}
		else if ("CHANNELS" == SubStr)			// channles
		{
			int NumChannle;
			stringstream LineStream(Line);
			LineStream >> SubStr >> NumChannle;
			for (int i = 0; i < NumChannle; ++i)
			{
				LineStream >> SubStr;
				if ("Xposition" == SubStr)
					pCurrJoint->Channles[i] = XPosition;
				else if ("Yposition" == SubStr)
					pCurrJoint->Channles[i] = YPosition;
				else if ("Zposition" == SubStr)
					pCurrJoint->Channles[i] = ZPosition;
				else if ("Xrotation" == SubStr)
					pCurrJoint->Channles[i] = XRotation;
				else if ("Yrotation" == SubStr)
					pCurrJoint->Channles[i] = YRotation;
				else if ("Zrotation" == SubStr)
					pCurrJoint->Channles[i] = ZRotation;
			}
		}
		else if ("JOINT" == SubStr || "End" == SubStr)				// New Child Joint
		{
			stringstream JointHead(Line);
			Joint ** ppc = &(pCurrJoint->Child);
			for (int i = 0; i < pCurrJoint->NumChildren; ++i)
				ppc = &(*ppc)->Brother;
			*ppc = _ReadHierarchy(FileStream, pCurrJoint, JointHead);
			pCurrJoint->NumChildren++;
		}
		else if ("}" == SubStr)
			break;
	}

	_NumBones += pCurrJoint->NumChildren;
	delete [] Line;
	return pCurrJoint;
}


bool CBVHActor::_ReadMotions(ifstream & FileStream, Joint * pJoint)
{
	char * Line = new char[_MaxLineCount];
	if (!Line)
		return false;
	string SubStr;

	FileStream.getline(Line, 32);
	{
		stringstream LineStream(Line);
		LineStream >> SubStr >> _NumFrames;
	}
	FileStream.getline(Line, 32);
	{
		stringstream LineStream(Line);
		LineStream >> SubStr >> SubStr >> _FrameTime;
	}

	for (int i = 0; i < _NumFrames; ++i)
	{
		FileStream.getline(Line, _MaxLineCount);
		stringstream DataStream(Line);
		if (!_ReadChannles(FileStream, pJoint, DataStream))
		{
			delete [] Line;
			return false;
		}
	}
	delete [] Line;
	return true;
}

bool CBVHActor::_ReadChannles(ifstream & FileStream, Joint * pJoint, stringstream & DataLine)
{
	if ("Site" == pJoint->Name)							// 若是尾节点则退出
		return true;

	Vector3D Rot, Trans;
	for (int i = 0; i < 6; ++i)
	{
		switch (pJoint->Channles[i])
		{
		case XRotation:
			DataLine >> Rot.x;
			break;
		case YRotation:
			DataLine >> Rot.y;
			break;
		case ZRotation:
			DataLine >> Rot.z;
			break;
		case XPosition:
			DataLine >> Trans.x;
			break;
		case YPosition:
			DataLine >> Trans.y;
			break;
		case ZPosition:
			DataLine >> Trans.z;
			break;
		default:
			break;
		}
	}
	Trans.x *= _Scale;
	Trans.y *= _Scale;
	Trans.z *= _Scale;
	// 判断是否是根节点
	if (!pJoint->Parent)
		pJoint->Translation.push_back(Trans);			// 若为根节点 把每帧位移添加
	pJoint->Rotation.push_back(Rot);

	int res = 1;
	if (pJoint->Child) 
		res = _ReadChannles(FileStream, pJoint->Child, DataLine);

	if (pJoint->Brother)
		res *= _ReadChannles(FileStream, pJoint->Brother, DataLine);

	return res;
}

bool CBVHActor::HasValidData(void) const
{
	return _HasValidData;
}

const Joint * CBVHActor::GetRootJoint(void) const
{
	if (!_HasValidData)
		return NULL;

	return _pJointManager->GetRoot();
}

int	CBVHActor::GetNumFrames(void) const
{
	if (!_HasValidData)
		return INVALID_CALL;

	return _NumFrames;
}

float CBVHActor::GetFrameTime(void) const
{
	if (!_HasValidData)
		return (float)INVALID_CALL;

	return _FrameTime;
}

int	CBVHActor::GetNumBones(void) const
{
	if (!_HasValidData)
		return INVALID_CALL;

	return _NumBones;
}

int	CBVHActor::GetNumJoints(void) const
{
	if (!_HasValidData)
		return INVALID_CALL;

	return _NumJoints;
}



void CBVHActor::_CheckJointAdjacency(Joint * pJoint, vector<pair<int, int>> & Adjacency, int ParentID) const
{
	// 根节点的父节点索引为-1
	// 每个节点向上匹配构造骨骼信息
	if (-1 != ParentID)
		Adjacency.push_back(make_pair(ParentID, (int)Adjacency.size()+1));

	if (pJoint->Child)
		_CheckJointAdjacency(pJoint->Child, Adjacency, (int)Adjacency.size());

	if (pJoint->Brother)
		_CheckJointAdjacency(pJoint->Brother, Adjacency, ParentID);
}

const vector<pair<int, int>> & CBVHActor::GetJointAdjacency(void) const
{
	return _JointAdjacency;
}

void CBVHActor::_ComputeTransform(Joint * pJoint, vector<D3DXMATRIX> & Trans,
								  const D3DXMATRIX & ParentTrans, int FrameIndex)
{
	D3DXMATRIX TransMat;
	D3DXMatrixIdentity(&TransMat);
	Vector3D CurrOffset;

	if (FrameIndex > 0 && !pJoint->Parent)
	{
		// 如果是根节点
		CurrOffset = pJoint->Translation[FrameIndex-1];
	}
	else
		CurrOffset = pJoint->Offset;

	
	if (FrameIndex > 0)
	{
		D3DXMATRIX Rot[3];
		int CurrRot = 0;
		for (int i = 0; i < 6; ++i)
		{
			switch (pJoint->Channles[i])
			{
			case XRotation:
				D3DXMatrixRotationX(&Rot[CurrRot], D3DXToRadian(pJoint->Rotation[FrameIndex-1].x));
				CurrRot++;
				break;
			case YRotation:
				D3DXMatrixRotationY(&Rot[CurrRot], D3DXToRadian(pJoint->Rotation[FrameIndex-1].y));
				CurrRot++;
				break;
			case ZRotation:
				D3DXMatrixRotationZ(&Rot[CurrRot], D3DXToRadian(pJoint->Rotation[FrameIndex-1].z));
				CurrRot++;
				break;
			default:
				break;
			}
		}
		if (CurrRot)
			TransMat = Rot[2] * Rot[1] * Rot[0] * TransMat;
	}
	TransMat._41 = CurrOffset.x;
	TransMat._42 = CurrOffset.y;
	TransMat._43 = CurrOffset.z;
	// 与父矩阵相乘得到世界变换矩阵
	TransMat = TransMat * ParentTrans;
	Trans.push_back(TransMat);
	
	if (pJoint->Child)
		_ComputeTransform(pJoint->Child, Trans, TransMat, FrameIndex);

	if (pJoint->Brother)
		_ComputeTransform(pJoint->Brother, Trans, ParentTrans, FrameIndex);

}

bool CBVHActor::GetJointsTransform(D3DXMATRIX * pTrans, int FrameIndex)
{
	vector<D3DXMATRIX> JointTrans;

	if (!pTrans)
		return false;

	if (!_HasValidData)
		return false;

	if (FrameIndex < 0 || FrameIndex >= _NumFrames)
		return false;
	
	D3DXMATRIX WorldIdentity;
	D3DXMatrixIdentity(&WorldIdentity);
	WorldIdentity._33 = -1.0f;
	_ComputeTransform(_pJointManager->GetRoot(), JointTrans, WorldIdentity, FrameIndex);

	memcpy_s(pTrans, sizeof(D3DXMATRIX)*JointTrans.size(), &JointTrans[0], sizeof(D3DXMATRIX)*JointTrans.size());
	return true;
}


const vector<D3DXMATRIX> & CBVHActor::GetBonesInitRotation(void) const
{
	return _JointInitRotation;
}

void CBVHActor::_ComputeBoneInitInfo(Joint * pJoint, vector<D3DXMATRIX> & InitRotation, vector<float> & BoneLength)
{
	D3DXMATRIX Mat;
	if (pJoint->Parent)
	{
		D3DXVECTOR3 VecForward(0.0f, 0.0f, 1.0f), VecRight(1.0f, 0.0f, 0.0f),
					VecSeg(pJoint->Offset.x, pJoint->Offset.y, pJoint->Offset.z);

		BoneLength.push_back(D3DXVec3Length(&VecSeg));

		// 可以把任何一个向量看成Up向量在XOY平面上旋转theta角，后在XOZ平面
		// 上转动beta角所得

		D3DXVec3Normalize(&VecSeg, &VecSeg);
		float theta = D3DXVec3Dot(&VecForward, &VecSeg);
		VecSeg.z = 0.0f;
		D3DXVec3Normalize(&VecSeg, &VecSeg);
		float beta = D3DXVec3Dot(&VecRight, &VecSeg);

		theta = acosf(theta);
		beta = acosf(beta);
		if (VecSeg.y < 0.0f)
			beta = -beta;

		D3DXMATRIX Rtheta, Rbeta;
		D3DXMatrixRotationY(&Rtheta, theta);
		D3DXMatrixRotationZ(&Rbeta, beta);

		Mat = Rtheta * Rbeta;
		InitRotation.push_back(Mat);
	}

	if (pJoint->Child)
		_ComputeBoneInitInfo(pJoint->Child, InitRotation, BoneLength);

	if (pJoint->Brother)
		_ComputeBoneInitInfo(pJoint->Brother, InitRotation, BoneLength);
	
}

const vector<float> & CBVHActor::GetBonesLength(void) const
{
	return _BoneLength;
}
