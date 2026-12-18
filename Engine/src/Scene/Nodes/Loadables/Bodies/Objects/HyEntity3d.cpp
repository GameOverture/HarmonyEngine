/**************************************************************************
 *	HyEntity2d.cpp
 *	
 *	Harmony Engine
 *	Copyright (c) 2014 Jason Knobler
 *
 *	MIT License:
 *	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
 *************************************************************************/
#include "Afx/HyStdAfx.h"
#include "Scene/Nodes/Loadables/Bodies/Objects/HyEntity3d.h"
#include "Scene/HyScene.h"
#include "Renderer/Effects/HyStencil.h"
#include "HyEngine.h"

HyEntity3d::HyEntity3d(HyEntity3d *pParent /*= nullptr*/) :
	IHyBody3d(HYTYPE_Entity, HyNodePath(), pParent)
{
}

// NOTE: This copy constructor does NOT copy children or fixtures, only the entity's attributes.
HyEntity3d::HyEntity3d(const HyEntity3d &copyRef) :
	IHyBody3d(copyRef)
{
}

HyEntity3d::~HyEntity3d(void)
{
	//while(m_ChildList.empty() == false)
	//	m_ChildList[m_ChildList.size() - 1]->ParentDetach();
}

HyEntity3d &HyEntity3d::operator=(const HyEntity3d &rhs)
{
	IHyBody3d::operator=(rhs);
	return *this;
}


void HyEntity3d::ChildAppend(IHyNode3d &childRef)
{
	HyAssert(&childRef != this, "HyEntity3d::ChildAppend was passed a child that was itself!");

	childRef.ParentDetach();
	childRef.m_pParent = this;

	m_ChildList.push_back(&childRef);
	SetNewChildAttributes(childRef);
}

void HyEntity3d::ChildPrepend(IHyNode3d &childRef)
{
	HyAssert(&childRef != this, "HyEntity3d::ChildPrepend was passed a child that was itself!");

	childRef.ParentDetach();
	childRef.m_pParent = this;

	m_ChildList.insert(m_ChildList.begin(), &childRef);
	SetNewChildAttributes(childRef);
}

/*virtual*/ bool HyEntity3d::ChildInsert(IHyNode3d &insertBefore, IHyNode3d &childRef)
{
	for(auto iter = m_ChildList.begin(); iter != m_ChildList.end(); ++iter)
	{
		if((*iter) == &insertBefore || 
		   ((*iter)->GetType() == HYTYPE_Entity && static_cast<HyEntity3d *>(*iter)->ChildExists(insertBefore)))
		{
			childRef.ParentDetach();
			childRef.m_pParent = this;

			m_ChildList.insert(iter, &childRef);
			SetNewChildAttributes(childRef);

			return true;
		}
	}

	return false;
}

bool HyEntity3d::ChildInsertAfter(IHyNode3d &insertAfter, IHyNode3d &childRef)
{
	for(auto iter = m_ChildList.begin(); iter != m_ChildList.end(); ++iter)
	{
		if((*iter) == &insertAfter ||
			((*iter)->GetType() == HYTYPE_Entity && static_cast<HyEntity3d *>(*iter)->ChildExists(insertAfter)))
		{
			childRef.ParentDetach();
			childRef.m_pParent = this;

			m_ChildList.insert(iter + 1, &childRef);
			SetNewChildAttributes(childRef);

			return true;
		}
	}

	return false;
}

bool HyEntity3d::ChildExists(IHyNode3d &childRef)
{
	for(auto iter = m_ChildList.begin(); iter != m_ChildList.end(); ++iter)
	{
		if((*iter) == &childRef ||
		   ((*iter)->GetType() == HYTYPE_Entity && static_cast<HyEntity3d *>(*iter)->ChildExists(childRef)))
		{
			return true;
		}
	}

	return false;
}

/*virtual*/ bool HyEntity3d::ChildRemove(IHyNode3d *pChild)
{
	for(auto iter = m_ChildList.begin(); iter != m_ChildList.end(); ++iter)
	{
		if(*iter == pChild)
		{
			(*iter)->m_pParent = nullptr;
			m_ChildList.erase(iter);
			return true;
		}
	}

	return false;
}

/*virtual*/ void HyEntity3d::ChildrenTransfer(HyEntity3d &newParent)
{
	while(m_ChildList.empty() == false)
		newParent.ChildAppend(*m_ChildList[0]);
}

/*virtual*/ uint32 HyEntity3d::ChildCount()
{
	return static_cast<uint32>(m_ChildList.size());
}

/*virtual*/ IHyNode3d *HyEntity3d::ChildGet(uint32 uiIndex)
{
	HyAssert(uiIndex < static_cast<uint32>(m_ChildList.size()), "HyEntity3d::ChildGet passed an invalid index");
	return m_ChildList[uiIndex];
}

void HyEntity3d::ForEachChild(std::function<void(IHyNode3d *)> func)
{
	func(this);

	for(uint32 i = 0; i < m_ChildList.size(); ++i)
	{
		if(m_ChildList[i]->GetType() == HYTYPE_Entity)
			static_cast<HyEntity3d *>(m_ChildList[i])->ForEachChild(func);
	}
}

/*virtual*/ void HyEntity3d::Update() /*override final*/
{
	IHyBody3d::Update();
	OnUpdate();
}

/*virtual*/ bool HyEntity3d::IsChildrenLoaded() const /*override final*/
{
	for(uint32 i = 0; i < m_ChildList.size(); ++i)
	{
		if(0 != (m_ChildList[i]->m_uiFlags & NODETYPE_IsLoadable))
		{
			if(static_cast<IHyLoadable3d *>(m_ChildList[i])->IsLoadDataValid() != false && static_cast<IHyLoadable3d *>(m_ChildList[i])->IsLoaded() == false)
				return false;
		}
	}

	return true;
}

void HyEntity3d::SetNewChildAttributes(IHyNode3d &childRef)
{
	SetDirty(DIRTY_ALL);
	childRef.SetParentsVisible(GetInternalFlags() & EXPLICIT_ParentsVisible);
	childRef._setPauseUpdate(IsPauseUpdate(), false);

	if(childRef.GetInternalFlags() & NODETYPE_IsBody)
	{
		static_cast<IHyBody3d &>(childRef)._setCoordinateSystem(GetWindowIndex(), false);

		if(IsStencilSet())
			static_cast<IHyBody3d &>(childRef)._setStencil(m_hStencil, false);
	}

	if(sm_pHyAssets)
		sm_pHyAssets->SetEntityLoaded(this);
}

/*virtual*/ void HyEntity3d::SetDirty(uint32 uiDirtyFlags)
{
	IHyNode3d::SetDirty(uiDirtyFlags);

	for(uint32 i = 0; i < m_ChildList.size(); ++i)
		m_ChildList[i]->SetDirty(uiDirtyFlags);
}

/*friend*/ void HyNodeCtorAppend(HyEntity3d *pEntity, IHyNode3d *pChildNode)
{
	pEntity->m_ChildList.push_back(pChildNode);
	pEntity->SetDirty(HyEntity3d::DIRTY_ALL);
}
