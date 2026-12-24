#pragma once

#include <fstream>
#include <cstring>
#include <string>
#include <sstream>
#include <vector>

#define _USE_D3DX_MATH_

#ifdef _USE_D3DX_MATH_
#include <d3dx9math.h>
#endif

using namespace std;

namespace BVH_ACTOR
{
	//
	// 三维向量结构
	//
	typedef struct Vector3D
	{
		float x, y, z;
		Vector3D(float PosX = 0.0f, float PosY = 0.0f, float PosZ = 0.0f) : x(PosX), y(PosY), z(PosZ) {}
	} Point3D;

	//
	// 三维线段结构
	//
	typedef struct Segment3D
	{
		Vector3D p0, p1;
		Segment3D(void) {}
		Segment3D(const Vector3D & Point0, const Vector3D & Point1) : p0(Point0), p1(Point1) {}
		Vector3D Vector(void)
		{
			Vector3D Vec(p1.x-p0.x, p1.y-p0.y, p1.z-p0.z);
			return Vec;
		}
	} Line3D;

	//
	// 通道枚举值
	//
	enum CHANNLE_ENUM
	{
		None = 0,
		XPosition = 1, YPosition = 2, ZPosition = 3,
		XRotation = 4, YRotation = 5, ZRotation = 6
	};

	//
	// 不可拷贝基类
	//
	class IUnCopyable
	{
		IUnCopyable(const IUnCopyable & src) {}
		void operator = (const IUnCopyable & rhs) {}
	public:
		IUnCopyable(void) {}
		~IUnCopyable(void) {}
	};

	//
	// 关节结构
	//
	typedef struct Joint : public IUnCopyable
	{
		const string 		Name;
		Vector3D			Offset;
		vector<Vector3D>	Rotation;
		vector<Vector3D>	Translation;
		Joint *				Parent;
		Joint *				Brother;
		Joint *				Child;
		int					NumChildren;
		CHANNLE_ENUM		Channles[6];
		Joint(const string & JointName, const Vector3D & InitOffset, Joint * pParent) :
				Name(JointName), Offset(InitOffset), Translation(),
				Parent(pParent), Rotation(),
				Brother(NULL), Child(NULL),
				NumChildren(0) 
		{
			memset(Channles, 0, sizeof(CHANNLE_ENUM)*6);
		}
	} *PJOINT;


	//
	// 关节骨架资源管理器
	//
	typedef class CJointsManager : public IUnCopyable
	{
	private:
		Joint *			_Root;

		void _DeleteJoint(Joint * pJoint)
		{
			if (pJoint->Child)
				_DeleteJoint(pJoint->Child);
			if (pJoint->Brother)
				_DeleteJoint(pJoint->Brother);
			delete pJoint;
		}
	public:
		CJointsManager(Joint * pJoint) : _Root(pJoint) {}
		~CJointsManager(void)
		{
			_DeleteJoint(_Root);
		}

		Joint * GetRoot(void) const
		{
			return _Root;
		}
	} *PJOINTSMANAGER;

	
	
	const int DEFAULT_MAX_LINECOUNT = 1024;
	const int INVALID_CALL = -1;

	//
	// BVH动画类
	// 
	typedef class CBVHActor : public IUnCopyable
	{
	private:
		const string		_BVHName;
		bool				_HasValidData;
		float				_Scale;
		int					_NumFrames;
		float				_FrameTime;
		int					_NumBones;
		int					_NumJoints;
		const int			_MaxLineCount;
		PJOINTSMANAGER		_pJointManager;
		vector<pair<int, int>>		_JointAdjacency;
		vector<D3DXMATRIX>	_JointInitRotation;
		vector<float>		_BoneLength;

		Joint *				_ReadHierarchy(ifstream & FileStream, Joint * pParent, stringstream & LastLine);
		bool				_ReadMotions(ifstream & FileStream, Joint * pJoint);
		bool				_ReadChannles(ifstream & FileStream, Joint * pJoint, stringstream & DataLine);
		bool				_LoadFile(void);

		void				_CheckJointAdjacency(Joint * pJoint, vector<pair<int, int>> & Adjacency, int ParentID) const;
		void				_ComputeBoneInitInfo(Joint * pJoint, vector<D3DXMATRIX> & InitRotation, vector<float> & BoneLength);

		void				_ComputeTransform(Joint * pJoint, vector<D3DXMATRIX> & Trans,
												const D3DXMATRIX & ParentTrans, int FrameIndex); 
	public:
		CBVHActor(const string & FileName, float Scale = 1.0, int MaxLineCount = DEFAULT_MAX_LINECOUNT);
		~CBVHActor(void);

		bool				HasValidData(void) const;
		const Joint *		GetRootJoint(void) const;
		int					GetNumFrames(void) const;
		float				GetFrameTime(void) const;
		int					GetNumBones(void) const;
		int					GetNumJoints(void) const;

		// 输出关节邻接信息（索引以前序计算）
		// 父关节索引在前
		const vector<pair<int, int>> &	GetJointAdjacency(void) const;
		// 输出指定帧每个关节世界变换矩阵（前序）
		// 包含终关节
		// 0帧为初始动作
		bool							GetJointsTransform(D3DXMATRIX * pTrans, int FrameIndex);
		// 输出指定帧每个骨骼初始动作绝对旋转
		// 包含终关节
		// 终关节的旋转矩阵设为0矩阵
		const vector<D3DXMATRIX> &		GetBonesInitRotation(void) const;
		// 输出骨骼长度
		const vector<float> &			GetBonesLength(void) const;

	} *PBVHACTOR;

}