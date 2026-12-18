/**************************************************************************
*	IHyGuiBase.cpp
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#include "Afx/HyStdAfx.h"
#include "Gui/IHyGuiBase.h"
#include "Gui/Components/HyLayout.h"
#include "Gui/HyGui.h"
#include "Diagnostics/Console/IHyConsole.h"

IHyGuiBase::IHyGuiBase(HyEntity2d *pParent /*= nullptr*/) :
	HyEntity2d(pParent),
	m_vActualSize(0, 0),
	m_vMinSize(0, 0),
	m_vMaxSize(std::numeric_limits<int32>().max(), std::numeric_limits<int32>().max()),
	m_vSizeHint(0, 0),
	m_bSizeDirty(true),
	m_bLockProportions(false)
{
	m_uiFlags |= NODETYPE_IsGui;

	for(int32 i = 0; i < HYNUM_ORIENTATIONS; ++i)
		m_SizePolicies[i] = HYSIZEPOLICY_Fixed;
}

IHyGuiBase::IHyGuiBase(const IHyGuiBase &copyRef) :
	HyEntity2d(copyRef),
	m_vActualSize(copyRef.m_vActualSize),
	m_vMinSize(copyRef.m_vMinSize),
	m_vMaxSize(copyRef.m_vMaxSize),
	m_vSizeHint(copyRef.m_vSizeHint),
	m_bSizeDirty(copyRef.m_bSizeDirty),
	m_bLockProportions(copyRef.m_bLockProportions)
{
	for(int32 i = 0; i < HYNUM_ORIENTATIONS; ++i)
		m_SizePolicies[i] = copyRef.m_SizePolicies[i];
}

/*virtual*/ IHyGuiBase::~IHyGuiBase()
{
}

IHyGuiBase &IHyGuiBase::operator=(const IHyGuiBase &rhs)
{
	if(this != &rhs)
	{
		HyEntity2d::operator=(rhs);
		m_vActualSize = rhs.m_vActualSize;
		m_vMinSize = rhs.m_vMinSize;
		m_vMaxSize = rhs.m_vMaxSize;
		m_vSizeHint = rhs.m_vSizeHint;
		m_bSizeDirty = rhs.m_bSizeDirty;
		m_bLockProportions = rhs.m_bLockProportions;
		for(int32 i = 0; i < HYNUM_ORIENTATIONS; ++i)
			m_SizePolicies[i] = rhs.m_SizePolicies[i];
	}
	return *this;
}

/*virtual*/ float IHyGuiBase::GetWidth(float fPercent /*= 1.0f*/) /*override*/
{
	if(m_bSizeDirty)
		Resize(m_vActualSize.x, m_vActualSize.y);

	return m_vActualSize.x * fPercent;
}

/*virtual*/ float IHyGuiBase::GetHeight(float fPercent /*= 1.0f*/) /*override*/
{
	if(m_bSizeDirty)
		Resize(m_vActualSize.x, m_vActualSize.y);

	return m_vActualSize.y * fPercent;
}

/*virtual*/ void IHyGuiBase::CalcLocalBoundingShape(HyShape2d &shapeOut) /*override*/
{
	shapeOut.SetAsBox(GetWidth(), GetHeight());
}

float IHyGuiBase::GetSizeDimension(int32 iDimensionIndex, float fPercent /*= 1.0f*/)
{
	if(iDimensionIndex == HYORIENT_Horizontal)
		return GetWidth(fPercent);

	return GetHeight(fPercent);
}

glm::ivec2 IHyGuiBase::SetSizeDimension(int32 iDimensionIndex, uint32 uiSizeHint)
{
	if(iDimensionIndex == HYORIENT_Horizontal)
		return Resize(uiSizeHint, m_vActualSize.y);
	return Resize(m_vActualSize.x, uiSizeHint);
}

HySizePolicy IHyGuiBase::GetSizePolicy(HyOrientation eOrien) const
{
	return m_SizePolicies[eOrien];
}

bool IHyGuiBase::IsLockedProportions() const
{
	return m_bLockProportions;
}

bool IHyGuiBase::SetSizePolicy(HySizePolicy eHorizPolicy, HySizePolicy eVertPolicy, bool bLockProportions)
{
	if(eHorizPolicy != eVertPolicy && bLockProportions)
	{
		HyLogWarning("IHyGuiBase::SetSizePolicy() - Cannot lock proportions when horizontal and vertical size policies are different. Ignoring call.");
		return false;
	}

	if(m_SizePolicies[HYORIENT_Horizontal] == eHorizPolicy &&
	   m_SizePolicies[HYORIENT_Vertical] == eVertPolicy &&
	   m_bLockProportions == bLockProportions)
	{
		return true;
	}

	m_SizePolicies[HYORIENT_Horizontal] = eHorizPolicy;
	m_SizePolicies[HYORIENT_Vertical] = eVertPolicy;
	m_bLockProportions = bLockProportions;
	SetSizeDirty();
	return true;
}

glm::ivec2 IHyGuiBase::GetMinSize() const
{
	return m_vMinSize;

	//glm::ivec2 vSizeHint = GetPreferredSize();

	//glm::ivec2 vMinSize = m_vMinSize;
	//if((m_SizePolicies[HYORIENT_Horizontal] & HY_SIZEFLAG_SHRINK) == 0)
	//	vMinSize.x = vSizeHint.x;
	//else
	//	vMinSize.x = HyMath::Min(vMinSize.x, vSizeHint.x);

	//if((m_SizePolicies[HYORIENT_Vertical] & HY_SIZEFLAG_SHRINK) == 0)
	//	vMinSize.y = vSizeHint.y;
	//else
	//	vMinSize.y = HyMath::Min(vMinSize.y, vSizeHint.y);

	//return vMinSize;
}

void IHyGuiBase::SetMinSize(uint32 uiMinSizeX, uint32 uiMinSizeY)
{
	if(m_vMinSize.x == uiMinSizeX && m_vMinSize.y == uiMinSizeY)
		return;

	HySetVec(m_vMinSize, uiMinSizeX, uiMinSizeY);
	SetSizeDirty();
}

glm::ivec2 IHyGuiBase::GetMaxSize() const
{
	return m_vMaxSize;
	//glm::ivec2 vSizeHint = GetPreferredSize();

	//glm::ivec2 vMaxSize = m_vMaxSize;
	//if((m_SizePolicies[HYORIENT_Horizontal] & HY_SIZEFLAG_EXPAND) == 0)
	//	vMaxSize.x = vSizeHint.x;
	//else // Is expandable
	//	vMaxSize.x = HyMath::Max(vMaxSize.x, vSizeHint.x);

	//if((m_SizePolicies[HYORIENT_Vertical] & HY_SIZEFLAG_EXPAND) == 0)
	//	vMaxSize.y = vSizeHint.y;
	//else
	//	vMaxSize.y = HyMath::Max(vMaxSize.y, vSizeHint.y);

	//return vMaxSize;
}

void IHyGuiBase::SetMaxSize(uint32 uiMaxSizeX, uint32 uiMaxSizeY)
{
	if(m_vMaxSize.x == uiMaxSizeX && m_vMaxSize.y == uiMaxSizeY)
		return;

	HySetVec(m_vMaxSize, uiMaxSizeX, uiMaxSizeY);
	SetSizeDirty();
}

bool IHyGuiBase::IsSizeDirty() const
{
	return m_bSizeDirty;
}

glm::ivec2 IHyGuiBase::GetPreferredSize()
{
	if(m_bSizeDirty)
	{
		m_vSizeHint = OnCalcPreferredSize();
		HyAssert(m_vSizeHint.x >= m_vMinSize.x &&
				 m_vSizeHint.y >= m_vMinSize.y &&
				 m_vSizeHint.x <= m_vMaxSize.x &&
				 m_vSizeHint.y <= m_vMaxSize.y, "IHyGuiBase::GetPreferredSize() - OnCalcPreferredSize() returned a size hint that is outside the min/max size constraints");
	}

	return m_vSizeHint;
}

glm::ivec2 IHyGuiBase::Resize(uint32 uiNewWidth, uint32 uiNewHeight)
{
	glm::ivec2 vSizeHint = GetPreferredSize();
	glm::ivec2 vDiff = glm::ivec2(uiNewWidth, uiNewHeight) - vSizeHint;

	if(uiNewWidth != 0)
	{
		if(vDiff[HYORIENT_Horizontal] >= 0) // Grow by diff if policy allows
			uiNewWidth = vSizeHint.x + ((m_SizePolicies[HYORIENT_Horizontal] & HY_SIZEFLAG_EXPAND) * vDiff[HYORIENT_Horizontal]);
		else // Negative difference - shrink by diff if policy allows
			uiNewWidth = vSizeHint.x + (((m_SizePolicies[HYORIENT_Horizontal] & HY_SIZEFLAG_SHRINK) >> 1) * vDiff[HYORIENT_Horizontal]);
	}
	else
		uiNewWidth = vSizeHint.x;
	uiNewWidth = HyMath::Max(uiNewWidth, static_cast<uint32>(m_vMinSize.x));
	uiNewWidth = HyMath::Min(uiNewWidth, static_cast<uint32>(m_vMaxSize.x));

	if(uiNewHeight != 0)
	{
		if(vDiff[HYORIENT_Vertical] >= 0) // Grow by diff if policy allows
			uiNewHeight = vSizeHint.y + ((m_SizePolicies[HYORIENT_Vertical] & HY_SIZEFLAG_EXPAND) * vDiff[HYORIENT_Vertical]);
		else // Negative difference - shrink by diff if policy allows
			uiNewHeight = vSizeHint.y + (((m_SizePolicies[HYORIENT_Vertical] & HY_SIZEFLAG_SHRINK) >> 1) * vDiff[HYORIENT_Vertical]);
	}
	else
		uiNewHeight = vSizeHint.y;
	uiNewHeight = HyMath::Max(uiNewHeight, static_cast<uint32>(m_vMinSize.y));
	uiNewHeight = HyMath::Min(uiNewHeight, static_cast<uint32>(m_vMaxSize.y));

	if(m_bLockProportions && uiNewWidth != 0 && uiNewHeight != 0 && vSizeHint.x != 0 && vSizeHint.y != 0)
	{
		glm::ivec2 vProportionalSize = HyMath::LockAspectRatio(vSizeHint.x, vSizeHint.y, uiNewWidth, uiNewHeight);
		uiNewWidth = vProportionalSize.x;
		uiNewHeight = vProportionalSize.y;
	}

	m_vActualSize = OnResize(uiNewWidth, uiNewHeight);
	m_bSizeDirty = false;

	return m_vActualSize;
}

glm::ivec2 IHyGuiBase::Resize(glm::ivec2 vResize)
{
	return Resize(vResize.x, vResize.y);
}

void IHyGuiBase::SetSizeDirty()
{
	SetDirty(IHyNode::DIRTY_SceneAABB);

	m_bSizeDirty = true;

	// This will propagate upward if *this is nested in another layout
	if(m_pParent && (m_pParent->GetInternalFlags() & NODETYPE_IsGuiLayout) != 0)
	{
		static_cast<HyLayout *>(m_pParent)->SetSizeDirty();
		if(static_cast<HyLayout *>(m_pParent)->IsRootLayout())
			static_cast<HyGui *>(m_pParent->ParentGet())->SetSizeDirty();
	}
}
