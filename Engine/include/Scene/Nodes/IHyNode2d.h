/**************************************************************************
*	IHyNode2d.h
*
*	Harmony Engine
*	Copyright (c) 2016 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#ifndef IHyNode2d_h__
#define IHyNode2d_h__

#include "Afx/HyStdAfx.h"
#include "Scene/Nodes/IHyNode.h"
#include "Scene/AnimFloats/HyAnimVec1.h"
#include "Scene/AnimFloats/HyAnimVec2.h"

class HyEntity2d;

class IHyNode2d : public IHyNode
{
	friend class HyEntity2d;

protected:
	HyEntity2d *					m_pParent;

	glm::mat4						m_mtxCached;

public:
	HyAnimVec2						pos;
	HyAnimVec1						rot;
	glm::vec2						rot_pivot;
	HyAnimVec2						scale;
	glm::vec2						scale_pivot;

public:
	IHyNode2d(HyType eNodeType, HyEntity2d *pParent);
	IHyNode2d(const IHyNode2d &copyRef); // NOTE: This copy constructor does not set the parent. Use Clone() if you want more control
	IHyNode2d(IHyNode2d &&donor) noexcept = delete;
	virtual ~IHyNode2d();

	IHyNode2d &operator=(const IHyNode2d &rhs);
	IHyNode2d &operator=(IHyNode2d &&donor) = delete;

	IHyNode2d *Clone(uint32 uiCloneFlags = HYCLONE_Default);

	void ParentDetach();
	HyEntity2d *ParentGet() const;

	IHyNode2d *FindNextSibling() const;

	void GetLocalTransform(glm::mat4 &mtxOut, float fExtrapolatePercent) const;
	const glm::mat4 &GetSceneTransform(float fExtrapolatePercent);

protected:
	virtual IHyNode2d *OnClone(uint32 uiCloneFlags) = 0;
};

#endif /* IHyNode2d_h__ */
