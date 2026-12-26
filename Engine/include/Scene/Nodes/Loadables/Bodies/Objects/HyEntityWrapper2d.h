/**************************************************************************
 *	HyEntityWrapper2d.h
 *
 *	Harmony Engine
 *	Copyright (c) 2024 Jason Knobler
 *
 *	MIT License:
 *	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
 *************************************************************************/
#ifndef HyEntityWrapper2d_h__
#define HyEntityWrapper2d_h__

#include "Afx/HyStdAfx.h"
#include "Scene/Nodes/Loadables/Bodies/Objects/HyEntity2d.h"

template<typename NODE2D>
class HyEntityWrapper2d : public HyEntity2d
{
protected:
	NODE2D				m_FusedNode;			// The scene node2d item to be wrapped as an entity
	int					m_iFusedNodeChildIndex;	// The index of 'm_FusedNode' in *this's (HyEntity2d) children list

public:
	HyEntityWrapper2d(HyEntity2d *pParent = nullptr) :
		HyEntity2d(pParent),
		m_FusedNode(HyNodePath(), this),
		m_iFusedNodeChildIndex(0)
	{ }

	HyEntityWrapper2d(const HyNodePath &leafNodePath, HyEntity2d *pParent = nullptr) :
		HyEntity2d(pParent),
		m_FusedNode(leafNodePath, this),
		m_iFusedNodeChildIndex(0)
	{ }

	HyEntityWrapper2d(const char *szLeafPrefix, const char *szLeafName, HyEntity2d *pParent) :
		HyEntity2d(pParent),
		m_iFusedNodeChildIndex(0)
	{
		m_FusedNode.Init(szLeafPrefix, szLeafName, this);
	}

	HyEntityWrapper2d(const HyEntityWrapper2d<NODE2D> &copyRef) :
		HyEntity2d(copyRef),
		m_FusedNode(copyRef.m_FusedNode.GetPath(), this),
		m_iFusedNodeChildIndex(0)
	{
		operator=(copyRef);
	}

	virtual ~HyEntityWrapper2d()
	{
		// Manually remove the defining fused item here so it doesn't assert when 'm_FusedNode' destructs and removes itself from this class
		HyEntity2d::ChildRemove(&m_FusedNode);
	}

	HyEntityWrapper2d<NODE2D> &operator=(const HyEntityWrapper2d<NODE2D> &rhs)
	{
		HyEntity2d::operator=(rhs);
		m_FusedNode = rhs.m_FusedNode;
		return *this;
	}

	NODE2D &operator *()
	{
		return m_FusedNode;
	}

	NODE2D &operator->()
	{
		return m_FusedNode;
	}

	NODE2D &GetFusedNode()
	{
		return m_FusedNode;
	}

	const NODE2D &GetFusedNode() const
	{
		return m_FusedNode;
	}

	virtual uint32 GetState() const override
	{
		return m_FusedNode.GetState();
	}

	virtual bool SetState(uint32 uiStateIndex) override
	{
		uint32 uiPrevState = m_FusedNode.GetState();
		if(m_FusedNode.SetState(uiStateIndex) == false)
			return false;
		
		if(IHyLoadable::SetState(uiStateIndex) == false)
		{
			m_FusedNode.SetState(uiPrevState);
			return false;
		}

		return true;
	}

	virtual void Init(const HyNodePath &nodePath, HyEntity2d *pParent) override
	{
		m_FusedNode.Init(nodePath, this);

		if(m_pParent != pParent)
		{
			if(pParent != nullptr)
				pParent->ChildAppend(*this);
			else
				ParentDetach();
		}
	}
	virtual void Init(const char *szPrefix, const char *szName, HyEntity2d *pParent) override
	{
		m_FusedNode.Init(HyNodePath(szPrefix, szName), this);

		if(m_pParent != pParent)
		{
			if(pParent != nullptr)
				pParent->ChildAppend(*this);
			else
				ParentDetach();
		}
	}
	virtual void Uninit()
	{
		m_FusedNode.Uninit();
	}

	virtual bool IsLoadDataValid() override
	{
		return m_FusedNode.IsLoadDataValid();
	}

	virtual void ChildPrepend(IHyNode2d &childRef)
	{
		HyEntity2d::ChildPrepend(childRef);
		m_iFusedNodeChildIndex += 1;
	}

	virtual bool ChildInsert(IHyNode2d &insertBefore, IHyNode2d &childInst) override
	{
		if(&insertBefore == &m_FusedNode)
			m_iFusedNodeChildIndex += 1;
		else if(m_iFusedNodeChildIndex > 0)
		{
			// Check if insertBefore is before m_iFusedNodeChildIndex
			int iInsertBeforeIndex = 0;
			for(; iInsertBeforeIndex < m_ChildList.size(); ++iInsertBeforeIndex)
			{
				if(&insertBefore == m_ChildList[iInsertBeforeIndex])
					break;
			}
			if(iInsertBeforeIndex < m_iFusedNodeChildIndex)
				m_iFusedNodeChildIndex += 1;
		}

		return HyEntity2d::ChildInsert(insertBefore, childInst);
	}

	virtual bool ChildInsertAfter(IHyNode2d &insertAfter, IHyNode2d &childRef) override
	{
		if(m_iFusedNodeChildIndex > 0)
		{
			// Check if insertAfter is before m_iFusedNodeChildIndex
			int iInsertAfterIndex = 0;
			for(; iInsertAfterIndex < m_ChildList.size(); ++iInsertAfterIndex)
			{
				if(&insertAfter == m_ChildList[iInsertAfterIndex])
					break;
			}
			if(iInsertAfterIndex < m_iFusedNodeChildIndex)
				m_iFusedNodeChildIndex += 1;
		}

		return HyEntity2d::ChildInsertAfter(insertAfter, childRef);
	}

	virtual bool ChildRemove(IHyNode2d *pChild) override
	{
		HyAssert(pChild != &m_FusedNode, "HyEntityWrapper2d::ChildRemove cannot remove its defining fused item");
		if(pChild == &m_FusedNode)
			return false;

		// Determine what index this child is in the list
		int iChildIndex = 0;
		for(; iChildIndex < m_ChildList.size(); ++iChildIndex)
		{
			if(pChild == m_ChildList[iChildIndex])
				break;
		}
		if(iChildIndex < m_iFusedNodeChildIndex)
			m_iFusedNodeChildIndex -= 1;

		return HyEntity2d::ChildRemove(pChild);
	}

	// Will not transfer its defining fused item, but will transfer all other children
	virtual void ChildrenTransfer(HyEntity2d &newParent) override
	{
		while(m_ChildList.size() > 1)
		{
			if(&m_FusedNode == m_ChildList[0])
				newParent.ChildAppend(*m_ChildList[1]);
			else
				newParent.ChildPrepend(*m_ChildList[0]);
		}
		m_iFusedNodeChildIndex = 0;
	}

	virtual uint32 ChildCount() override
	{
		return static_cast<uint32>(m_ChildList.size() - 1);	// -1 because the defining fused item doesn't count as it's permanently attached to this entity
	}

	virtual IHyNode2d *ChildGet(uint32 uiIndex) override
	{
		HyAssert(uiIndex < static_cast<uint32>(m_ChildList.size() - 1), "HyEntityWrapper2d::ChildGet passed an invalid index");

		// Don't return the defining fused item, and offset uiIndex depending on what 'm_iFusedNodeChildIndex' is
		if(m_iFusedNodeChildIndex == 0)
			return m_ChildList[uiIndex + 1];
		else
		{
			if(uiIndex < m_iFusedNodeChildIndex)
				return m_ChildList[uiIndex];
			else
				return m_ChildList[uiIndex + 1];
		}
	}

protected:
	virtual IHyNode2d *OnClone() override
	{
		HyEntityWrapper2d<NODE2D> *pClonedEnt = HY_NEW HyEntityWrapper2d<NODE2D>(*this);
		if(IsLoaded())
			pClonedEnt->Load();
		
		return pClonedEnt;
	}
};

#endif /* HyEntityWrapper2d_h__ */
