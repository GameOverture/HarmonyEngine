/**************************************************************************
*	IHyNode2d.cpp
*
*	Harmony Engine
*	Copyright (c) 2016 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#include "Afx/HyStdAfx.h"
#include "Scene/Nodes/IHyNode2d.h"
#include "Scene/Nodes/Loadables/Bodies/Objects/HyEntity2d.h"
#include "HyEngine.h"

extern void HyNodeCtorAppend(HyEntity2d *pEntity, IHyNode2d *pChildNode);

IHyNode2d::IHyNode2d(HyType eNodeType, HyEntity2d *pParent) :
	IHyNode(eNodeType),
	m_pParent(pParent),
	pos(*this, DIRTY_Transform | DIRTY_ScissorStencil | DIRTY_SceneAABB),
	rot(*this, DIRTY_Transform | DIRTY_ScissorStencil | DIRTY_SceneAABB),
	rot_pivot(0.0f, 0.0f),
	scale(*this, DIRTY_Transform | DIRTY_ScissorStencil | DIRTY_SceneAABB),
	scale_pivot(0.0f, 0.0f)
{
	m_uiFlags |= NODETYPE_Is2d;

	scale.SetAll(1.0f);

	if(m_pParent)
	{
		HyNodeCtorAppend(m_pParent, this);

		SetParentsVisible(m_pParent->IsVisible() && m_pParent->GetInternalFlags() & EXPLICIT_ParentsVisible);

		if(m_pParent->IsPauseUpdate())
		{
			m_uiFlags |= SETTING_IsPauseUpdate;
			HyScene::AddNode_PauseUpdate(this);
		}
	}
}

IHyNode2d::IHyNode2d(const IHyNode2d &copyRef) :
	IHyNode(copyRef),
	m_pParent(nullptr),
	m_mtxCached(copyRef.m_mtxCached),
	pos(*this, DIRTY_Transform | DIRTY_ScissorStencil | DIRTY_SceneAABB),
	rot(*this, DIRTY_Transform | DIRTY_ScissorStencil | DIRTY_SceneAABB),
	rot_pivot(0.0f, 0.0f),
	scale(*this, DIRTY_Transform | DIRTY_ScissorStencil | DIRTY_SceneAABB),
	scale_pivot(0.0f, 0.0f)
{
	m_uiFlags |= NODETYPE_Is2d;

	pos = copyRef.pos;
	rot = copyRef.rot;
	rot_pivot = copyRef.rot_pivot;
	scale = copyRef.scale;
	scale_pivot = copyRef.scale_pivot;
}

/*virtual*/ IHyNode2d::~IHyNode2d()
{
	ParentDetach();
}

IHyNode2d &IHyNode2d::operator=(const IHyNode2d &rhs)
{
	IHyNode::operator=(rhs);
	
	pos = rhs.pos;
	rot = rhs.rot;
	rot_pivot = rhs.rot_pivot;
	scale = rhs.scale;
	scale_pivot = rhs.scale_pivot;

	return *this;
}

IHyNode2d *IHyNode2d::Clone(HyCloneProcess eProcess)
{
	IHyNode2d *pNewClone = OnClone();

	switch(eProcess)
	{
	case HYCLONE_Detached:
		break;
	case HYCLONE_InsertIntoParent:
		if(m_pParent)
			m_pParent->ChildInsert(*this, *pNewClone);
		break;
	case HYCLONE_InsertAfterInParent:
		if(m_pParent)
			m_pParent->ChildInsertAfter(*this, *pNewClone);
		break;
	case HYCLONE_AppendIntoParent:
		if(m_pParent)
			m_pParent->ChildAppend(*pNewClone);
		break;
	case HYCLONE_PrependIntoParent:
		if(m_pParent)
			m_pParent->ChildPrepend(*pNewClone);
		break;
	}
	return pNewClone;
}

void IHyNode2d::ParentDetach()
{
	if(m_pParent == nullptr)
		return;

	m_pParent->ChildRemove(this);
}

HyEntity2d *IHyNode2d::ParentGet() const
{
	return m_pParent;
}

void IHyNode2d::GetLocalTransform(glm::mat4 &mtxOut, float fExtrapolatePercent) const
{
	mtxOut = glm::mat4(1.0f);

	glm::vec3 ptPos = pos.Extrapolate(fExtrapolatePercent);
	glm::vec3 vScale = scale.Extrapolate(fExtrapolatePercent);
	vScale.z = 1.0f;
	glm::vec3 ptRotPivot(rot_pivot, 0.0f);
	glm::vec3 ptScalePivot(scale_pivot, 0.0f);
	
	mtxOut = glm::translate(mtxOut, ptPos);

	mtxOut = glm::translate(mtxOut, ptRotPivot);
	mtxOut = glm::rotate(mtxOut, glm::radians(rot.Extrapolate(fExtrapolatePercent)), glm::vec3(0, 0, 1));
	mtxOut = glm::translate(mtxOut, ptRotPivot * -1.0f);

	mtxOut = glm::translate(mtxOut, ptScalePivot);
	mtxOut = glm::scale(mtxOut, vScale);
	mtxOut = glm::translate(mtxOut, ptScalePivot * -1.0f);
}

const glm::mat4 &IHyNode2d::GetSceneTransform(float fExtrapolatePercent)
{
	if(IsDirty(DIRTY_Transform) || fExtrapolatePercent != 0.0f)
	{
		if(m_pParent)
		{
			m_mtxCached = m_pParent->GetSceneTransform(fExtrapolatePercent);

			glm::mat4 mtxLocal;
			GetLocalTransform(mtxLocal, fExtrapolatePercent);

			m_mtxCached *= mtxLocal;
		}
		else
			GetLocalTransform(m_mtxCached, fExtrapolatePercent);

		ClearDirty(DIRTY_Transform);
	}

	return m_mtxCached;
}
