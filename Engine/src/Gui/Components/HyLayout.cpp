/**************************************************************************
*	HyLayout.cpp
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#include "Afx/HyStdAfx.h"
#include "Gui/Components/HyLayout.h"
#include "Gui/HyGui.h"
#include "Gui/Widgets/IHyWidget.h"
#include "Diagnostics/Console/IHyConsole.h"
#include "Window/HyWindow.h"
#include "Scene/Nodes/Objects/HyCamera.h"

HyLayout::HyLayout(HyOrientation eLayoutType, int32 iWidgetSpacing, HyEntity2d *pParent /*= nullptr*/) :
	IHyGuiBase(pParent),
	m_bIsRootLayout(false),
	m_bReverse(false),
	m_eLayoutType(eLayoutType),
	m_iWidgetSpacing(iWidgetSpacing)
{
	m_uiFlags |= NODETYPE_IsGuiLayout;
	SetSizePolicy(HYSIZEPOLICY_Flexible, HYSIZEPOLICY_Flexible, false);
	m_SizePolicyManifest[HYORIENT_Horizontal] = {};
	m_SizePolicyManifest[HYORIENT_Vertical] = {};
}

/*virtual*/ HyLayout::~HyLayout()
{
}

bool HyLayout::IsRootLayout() const
{
	return m_bIsRootLayout;
}

void HyLayout::SetAsRootLayout(bool bIsRootLayout)
{
	m_bIsRootLayout = bIsRootLayout;
}

HyOrientation HyLayout::GetLayoutType() const
{
	return m_eLayoutType;
}

void HyLayout::SetLayoutType(HyOrientation eLayoutType)
{
	if(m_eLayoutType == eLayoutType)
		return;

	m_eLayoutType = eLayoutType;
	SetSizeDirty();
}

///*virtual*/ HySizePolicy HyLayout::GetSizePolicy(HyOrientation eOrien) const /*override*/
//{
//	uint32 uiSizePolicy = 0;// HYSIZEPOLICY_Fixed;
//	bool bShrinkValid = true;
//	for(int32 i = 0; i < static_cast<int32>(m_ChildList.size()); ++i)
//	{
//		HyAssert(m_ChildList[i]->GetInternalFlags() & NODETYPE_IsGui, "HyLayout::GetSizePolicy() - m_ChildList contains a non-Gui item");
//
//		// Children are guaranteed to be IHyGuiBase
//		IHyGuiBase *pItem = static_cast<IHyGuiBase *>(m_ChildList[i]);
//
//		if(pItem->GetSizePolicy(eOrien) & HY_SIZEFLAG_EXPAND)
//			uiSizePolicy |= HY_SIZEFLAG_EXPAND;
//		if((pItem->GetSizePolicy(eOrien) & HY_SIZEFLAG_SHRINK) >> 1)
//			uiSizePolicy |= HY_SIZEFLAG_SHRINK;
//	}
//
//	return static_cast<HySizePolicy>(uiSizePolicy);
//}

void HyLayout::AppendItem(IHyGuiBase &itemRef)
{
	ChildAppend(itemRef);
	SetSizeDirty();
}

bool HyLayout::RemoveItem(IHyGuiBase &itemRef)
{
	if(ChildRemove(&itemRef))
	{
		SetSizeDirty();
		return true;
	}

	return false;
}

void HyLayout::DetachAllItems()
{
	while(m_ChildList.empty() == false)
		m_ChildList[m_ChildList.size() - 1]->ParentDetach();

	SetSizeDirty();
}

bool HyLayout::IsReverseOrder() const
{
	return m_bReverse;
}

void HyLayout::SetReverseOrder(bool bReverse)
{
	m_bReverse = bReverse;
	SetSizeDirty();
}

const HyMargins<int16> &HyLayout::GetMargins() const
{
	return m_Margins;
}

void HyLayout::SetMargins(int16 iLeft, int16 iBottom, int16 iRight, int16 iTop)
{
	m_Margins.Set(iLeft, iBottom, iRight, iTop);
	SetSizeDirty();
}

void HyLayout::SetMargins(const HyMargins<int16> &newMargins)
{
	m_Margins = newMargins;
	SetSizeDirty();
}

int32 HyLayout::GetWidgetSpacing() const
{
	return m_iWidgetSpacing;
}

void HyLayout::SetWidgetSpacing(int32 iWidgetSpacing)
{
	m_iWidgetSpacing = iWidgetSpacing;
	SetSizeDirty();
}

int32 HyLayout::GetNumSpacers() const
{
	int32 iNumSpacers = 0;
	for(uint32 i = 0; i < static_cast<uint32>(m_ChildList.size()); ++i)
	{
		if((m_ChildList[i]->GetInternalFlags() & NODETYPE_IsGuiSpacer) != 0)
			iNumSpacers++;
	}
	return iNumSpacers;
}

bool HyLayout::RequestWidgetFocus(IHyWidget *pWidget)
{
	// Propagate upward if this is nested in another layout
	if(m_pParent)
	{
		if((m_pParent->GetInternalFlags() & NODETYPE_IsGuiLayout) != 0)
			return static_cast<HyLayout *>(m_pParent)->RequestWidgetFocus(pWidget);
		else // m_pParent must be the container (and *this is the root layout)
			return static_cast<HyGui *>(m_pParent)->RequestWidgetFocus(pWidget);
	}
	return false;
}

bool HyLayout::IsWidgetInputAllowed()
{
	// Propagate upward if this is nested in another layout
	if(m_pParent)
	{
		if((m_pParent->GetInternalFlags() & NODETYPE_IsGuiLayout) != 0)
			return static_cast<HyLayout *>(m_pParent)->IsWidgetInputAllowed();
		else // m_pParent must be the container (and *this is the root layout)
			return static_cast<HyGui *>(m_pParent)->IsInputAllowed();
	}

	// This shouldn't happen
	return false;
}

void HyLayout::SetDebugBox(HyPrimitive2d &debugBox, HyCamera2d *pCamera)
{
	if(GetWindowIndex() >= 0 && GetWindowIndex() != pCamera->GetWindow().GetIndex())
	{
		HyLogWarning("HyLayout::SetDebugBox was passed a camera that is incompatible with this layout");
		return;
	}

	const glm::mat4 &mtxSceneRef = GetSceneTransform(0.0f);
	glm::vec3 ptTranslation = mtxSceneRef[3];
	glm::vec3 vScale = glm::vec3(glm::length(mtxSceneRef[0]), glm::length(mtxSceneRef[1]), glm::length(mtxSceneRef[2]));
	double dRotation = glm::atan(mtxSceneRef[0][1], mtxSceneRef[0][0]);
	float fWidth = GetWidth(vScale.x);
	float fHeight = GetHeight(vScale.y);

	glm::vec2 pt1, pt2, pt3, pt4; // Counter-clockwise winding order of box dimensions
	pt1 = { ptTranslation.x, ptTranslation.y };
	pt2 = { ptTranslation.x + (fWidth * glm::cos(dRotation)), ptTranslation.y + (fWidth * glm::sin(dRotation)) };
	pt3 = { ptTranslation.x + (fWidth * glm::cos(dRotation)) - (fHeight * glm::sin(dRotation)), ptTranslation.y + (fWidth * glm::sin(dRotation)) + (fHeight * glm::cos(dRotation)) };
	pt4 = { ptTranslation.x - (fHeight * glm::sin(dRotation)), ptTranslation.y + (fHeight * glm::cos(dRotation)) };

	if(m_bIsRootLayout)
	{
		glm::vec2 vOffset(fWidth * 0.5f, fHeight * 0.5f);
		pt1 -= vOffset;
		pt2 -= vOffset;
		pt3 -= vOffset;
		pt4 -= vOffset;
	}

	glm::vec2 vDir1 = glm::normalize(pt2 - pt1); // left-right
	glm::vec2 vDir2 = glm::normalize(pt4 - pt1); // up-down
	glm::vec2 ptMargin1, ptMargin2, ptMargin3, ptMargin4;
	ptMargin1 = { pt1.x + (m_Margins.left * vDir1.x) + (m_Margins.bottom * vDir2.x), pt1.y + (m_Margins.left * vDir1.y) + (m_Margins.bottom * vDir2.y) };
	ptMargin2 = { pt2.x - (m_Margins.right * vDir1.x) + (m_Margins.bottom * vDir2.x), pt2.y - (m_Margins.right * vDir1.y) + (m_Margins.bottom * vDir2.y) };
	ptMargin3 = { pt3.x - (m_Margins.right * vDir1.x) - (m_Margins.top * vDir2.x), pt3.y - (m_Margins.right * vDir1.y) - (m_Margins.top * vDir2.y) };
	ptMargin4 = { pt4.x + (m_Margins.left * vDir1.x) - (m_Margins.top * vDir2.x), pt4.y + (m_Margins.left * vDir1.y) - (m_Margins.top * vDir2.y) };

	if(GetWindowIndex() < 0) // Worldspace
	{
		pCamera->ProjectToCamera(pt1, pt1);
		pCamera->ProjectToCamera(pt2, pt2);
		pCamera->ProjectToCamera(pt3, pt3);
		pCamera->ProjectToCamera(pt4, pt4);

		pCamera->ProjectToCamera(ptMargin1, ptMargin1);
		pCamera->ProjectToCamera(ptMargin2, ptMargin2);
		pCamera->ProjectToCamera(ptMargin3, ptMargin3);
		pCamera->ProjectToCamera(ptMargin4, ptMargin4);
	}

	debugBox.UseWindowCoordinates(pCamera->GetWindow().GetIndex());
	debugBox.SetDisplayOrder(GetDisplayOrder() + 1);
	debugBox.SetVisible(IsVisible() && (GetInternalFlags() & EXPLICIT_ParentsVisible));

	debugBox.SetAsBox(LAYER_Border, HyRect(pt1, pt2, pt3, pt4), 1.0f);
	debugBox.SetLayerColor(LAYER_Border, HyColor::Green);

	debugBox.SetAsBox(LAYER_Margin, HyRect(ptMargin1, ptMargin2, ptMargin3, ptMargin4), 1.0f);
	debugBox.SetLayerColor(LAYER_Margin, HyColor::DarkGreen);
	if(m_Margins.left == 0 && m_Margins.right == 0 && m_Margins.top == 0 && m_Margins.bottom == 0)
		debugBox.SetLayerVisible(LAYER_Margin, false);
	else
		debugBox.SetLayerVisible(LAYER_Margin, true);
}

/*virtual*/ glm::ivec2 HyLayout::OnCalcPreferredSize() /*override*/
{
	glm::ivec2 vSizeHint(m_Margins.left + m_Margins.right, m_Margins.bottom + m_Margins.top);

	uint32 uiNumChildren = ChildCount();
	if(uiNumChildren == 0)
		return vSizeHint;

	HyOrientation eOrientation, eInverseOrien;
	int32 uiInverseMargins = 0;
	if(m_eLayoutType == HYORIENT_Horizontal)
	{
		eOrientation = HYORIENT_Horizontal;
		eInverseOrien = HYORIENT_Vertical;
		uiInverseMargins = m_Margins.bottom + m_Margins.top;
	}
	else
	{
		eOrientation = HYORIENT_Vertical;
		eInverseOrien = HYORIENT_Horizontal;
		uiInverseMargins = m_Margins.left + m_Margins.right;
	}

	m_SizePolicyManifest[HYORIENT_Horizontal] = {};
	m_SizePolicyManifest[HYORIENT_Vertical] = {};
	m_DistributedSizeList.resize(m_ChildList.size());

	IHyGuiBase *pPrevItem = nullptr;
	for(uint32 i = 0; i < static_cast<uint32>(m_ChildList.size()); ++i)
	{
		// Match OnResize logic with spacers and checking the previous child to add to vSizeHint/vMinSize
		if(pPrevItem &&
			0 == (pPrevItem->GetInternalFlags() & NODETYPE_IsGuiSpacer) &&
			0 == (m_ChildList[i]->GetInternalFlags() & NODETYPE_IsGuiSpacer))
		{
			vSizeHint[eOrientation] += GetWidgetSpacing();
		}

		// Children are guaranteed to be IHyGuiBase
		HyAssert(m_ChildList[i]->GetInternalFlags() & NODETYPE_IsGui, "HyLayout::OnCalcPreferredSize() - m_ChildList contains a non-Gui item");
		IHyGuiBase *pItem = static_cast<IHyGuiBase *>(m_ChildList[i]);

		// Update m_SizePolicyManifest by incrementing by respective policy
		HySizePolicy eOrientSizePolicy = pItem->GetSizePolicy(eOrientation);
		HySizePolicy eInverseSizePolicy = pItem->GetSizePolicy(eInverseOrien);

		m_SizePolicyManifest[eOrientation].m_uiNumExpand += (eOrientSizePolicy & HY_SIZEFLAG_EXPAND) != 0 &&
															(eOrientSizePolicy & HY_SIZEFLAG_PRIORITY) == 0;		// Adds 1 or 0
		m_SizePolicyManifest[eOrientation].m_uiNumShrink += (eOrientSizePolicy & HY_SIZEFLAG_SHRINK) != 0 &&
															(eOrientSizePolicy & HY_SIZEFLAG_PRIORITY) == 0;		// Adds 1 or 0
		m_SizePolicyManifest[eOrientation].m_uiNumPriorityExpand += (eOrientSizePolicy & (HY_SIZEFLAG_EXPAND | HY_SIZEFLAG_PRIORITY)) == (HY_SIZEFLAG_EXPAND | HY_SIZEFLAG_PRIORITY);	// Adds 1 or 0
		m_SizePolicyManifest[eOrientation].m_uiNumPriorityShrink += (eOrientSizePolicy & (HY_SIZEFLAG_SHRINK | HY_SIZEFLAG_PRIORITY)) == (HY_SIZEFLAG_SHRINK | HY_SIZEFLAG_PRIORITY);	// Adds 1 or 0

		m_SizePolicyManifest[eInverseOrien].m_uiNumExpand += (eInverseSizePolicy & HY_SIZEFLAG_EXPAND) != 0 &&
															 (eInverseSizePolicy & HY_SIZEFLAG_PRIORITY) == 0;		// Adds 1 or 0
		m_SizePolicyManifest[eInverseOrien].m_uiNumShrink += (eInverseSizePolicy & HY_SIZEFLAG_SHRINK) != 0 &&
															 (eInverseSizePolicy & HY_SIZEFLAG_PRIORITY) == 0;		// Adds 1 or 0
		m_SizePolicyManifest[eInverseOrien].m_uiNumPriorityExpand += (eInverseSizePolicy & (HY_SIZEFLAG_EXPAND | HY_SIZEFLAG_PRIORITY)) == (HY_SIZEFLAG_EXPAND | HY_SIZEFLAG_PRIORITY);	// Adds 1 or 0
		m_SizePolicyManifest[eInverseOrien].m_uiNumPriorityShrink += (eInverseSizePolicy & (HY_SIZEFLAG_SHRINK | HY_SIZEFLAG_PRIORITY)) == (HY_SIZEFLAG_SHRINK | HY_SIZEFLAG_PRIORITY);	// Adds 1 or 0

		m_DistributedSizeList[i] = pItem->GetPreferredSize();
		vSizeHint[eOrientation] += m_DistributedSizeList[i][eOrientation];
		vSizeHint[eInverseOrien] = HyMath::Max(vSizeHint[eInverseOrien], m_DistributedSizeList[i][eInverseOrien] + uiInverseMargins);

		pPrevItem = pItem;
	}

	return vSizeHint;
}

/*virtual*/ glm::ivec2 HyLayout::OnResize(uint32 uiNewWidth, uint32 uiNewHeight) /*override*/
{
	glm::ivec2 vTargetSize(uiNewWidth, uiNewHeight);
	if(m_vActualSize == vTargetSize && IsSizeDirty() == false)
		return m_vActualSize;

	HyOrientation eOrientation, eInverseOrien;
	int32 iOrienClosingMargin, iInverseOrienMargin;
	if(m_eLayoutType == HYORIENT_Horizontal)
	{
		eOrientation = HYORIENT_Horizontal;
		eInverseOrien = HYORIENT_Vertical;
		iOrienClosingMargin = m_Margins.right;
		iInverseOrienMargin = m_Margins.top + m_Margins.bottom;
	}
	else
	{
		eOrientation = HYORIENT_Vertical;
		eInverseOrien = HYORIENT_Horizontal;
		iOrienClosingMargin = m_Margins.top;
		iInverseOrienMargin = m_Margins.left + m_Margins.right;
	}

	glm::ivec2 vSizeHint = GetPreferredSize(); // NOTE: GetPreferredSize() sets/updates `m_SizePolicyManifest` and `m_DistributedSizeList` to each items' preferred size
	
	int iInverseDifference = vTargetSize[eInverseOrien] - vSizeHint[eInverseOrien];

	// Account for size constraints (non-zero values don't autosize)
	if(vTargetSize[eOrientation] != 0)
	{
		int iOrienDifference = vTargetSize[eOrientation] - vSizeHint[eOrientation];
		DistributeSizeOffsetsAlongOrien(eOrientation, eInverseOrien, iOrienDifference, true);
	}
	if(vTargetSize[eInverseOrien] != 0)
	{
		//if(iNumScalableItems > 0 && iInverseDifference != 0)
		//{
		//}
	}

	// Go through each child item and set its position and Resize()
	glm::vec2 ptCurPos(m_Margins.left, m_Margins.bottom);
	int32 iMaxInverse = 0; // Used to determine the m_vActualSize when the inverse dimension was specified as '0'
	//bool bNeedsResize = false;
	IHyGuiBase *pPrevItem = nullptr;
	int iChildIndex = 0;
	auto fpPositionAndResize = [&](IHyNode2d *&pChildItem) // Lambda func used to iterate over 'm_ChildList'
	{
		// Children are guaranteed to be IHyGuiBase
		HyAssert(pChildItem->GetInternalFlags() & NODETYPE_IsGui, "HyLayout::OnResize() - fpPositionAndResize was passed a non-Gui item");
		IHyGuiBase *pItem = static_cast<IHyGuiBase *>(pChildItem);

		// Pad the widget spacing if the previous item was a non-spacer (widget/layout)
		if(pPrevItem && 
			0 == (pPrevItem->GetInternalFlags() & NODETYPE_IsGuiSpacer) &&
			0 == (pItem->GetInternalFlags() & NODETYPE_IsGuiSpacer))
		{
			ptCurPos[eOrientation] += GetWidgetSpacing();
		}

		// Set item to the ptCurPos
		pItem->pos.Set(ptCurPos);

		// Item's target resize
		glm::ivec2 vResize = m_DistributedSizeList[iChildIndex];
		if(pItem->GetInternalFlags() & NODETYPE_IsGuiLayout)
		{
			// If 'pItem' is a nested layout, it should pass '0' to Resize where appropriate
			if(vTargetSize.x == 0)
				vResize.x = 0;
			if(vTargetSize.y == 0)
				vResize.y = 0;
		}
		glm::ivec2 vActualItemSize = pItem->Resize(vResize.x, vResize.y);
		//glm::ivec2 vActualItemSize = pItem->Resize(m_DistributedSizeList[iChildIndex]);

		iMaxInverse = HyMath::Max(iMaxInverse, vActualItemSize[eInverseOrien] + iInverseOrienMargin);

		//if(vTargetSize[eOrientation] != 0 && vActualItemSize != vItemSize)
		//	bNeedsResize = true;

		if(0 == (pItem->GetInternalFlags() & NODETYPE_IsGuiLayout)) // Position non-layout items to their bottom-lefts
			pItem->pos.Offset(pItem->GetWidth(0.5f), pItem->GetHeight(0.5f));

		ptCurPos[eOrientation] += vActualItemSize[eOrientation];
		pPrevItem = pItem;

		iChildIndex += 1 - (2 * static_cast<int>(m_bReverse)); // Increment or decrement 'iChildIndex' without using conditional branching
	};
	if(m_bReverse)
	{
		iChildIndex = static_cast<int>(m_ChildList.size()) - 1;
		std::for_each(m_ChildList.rbegin(), m_ChildList.rend(), fpPositionAndResize);
	}
	else
	{
		iChildIndex = 0;
		std::for_each(m_ChildList.begin(), m_ChildList.end(), fpPositionAndResize);
	}

	if(vTargetSize[eInverseOrien] == 0)
		vTargetSize[eInverseOrien] = iMaxInverse;

	glm::vec2 vNudgeAmt(0.0f, 0.0f);
	if((ptCurPos[eOrientation] + iOrienClosingMargin) < vTargetSize[eOrientation])
	{
		// Along orientation, more available space remains, nudge over by half amount to center
		vNudgeAmt[eOrientation] = 0.5f * (vTargetSize[eOrientation] - (ptCurPos[eOrientation] + iOrienClosingMargin));
	}

	std::for_each(m_ChildList.begin(), m_ChildList.end(),
		[&](IHyNode2d *pNode)
		{
			glm::ivec2 vOffset = vNudgeAmt;

			HyAssert(pNode->GetInternalFlags() & NODETYPE_IsGui, "HyLayout::OnResize() - m_ChildList contained a non-Gui item");
			IHyGuiBase *pItem = static_cast<IHyGuiBase *>(pNode);

			// Center within available inverse orien space
			glm::ivec2 vActualItemSize(static_cast<int>(pItem->GetWidth()), static_cast<int>(pItem->GetHeight()));
			if(vActualItemSize[eInverseOrien] < (vTargetSize[eInverseOrien] - iInverseOrienMargin))
				vOffset[eInverseOrien] += 0.5f * ((vTargetSize[eInverseOrien] - iInverseOrienMargin) - vActualItemSize[eInverseOrien]);

			pNode->pos.Offset(vOffset);
		});

	//if(bNeedsResize) // TODO: Investigate this
	//{
	//	vTargetSize[eOrientation] = static_cast<int32>(ptCurPos[eOrientation]);
	//	
	//	pPrevItem = nullptr;
	//	HySetVec(ptCurPos, m_Margins.left, m_Margins.bottom);
	//	GetDistributedScalingAmts(vTargetSize[eOrientation], GetPreferredSize()[eOrientation], fExpandAmt, fShrinkAmt);
	//	if(m_bReverse)
	//		std::for_each(m_ChildList.rbegin(), m_ChildList.rend(), fpPositionAndResize);
	//	else
	//		std::for_each(m_ChildList.begin(), m_ChildList.end(), fpPositionAndResize);
	//}

	m_vActualSize[eOrientation] = HyMath::Max(vTargetSize[eOrientation], static_cast<int32>(ptCurPos[eOrientation]));
	m_vActualSize[eInverseOrien] = vTargetSize[eInverseOrien];

	// If this is the root layout, offset all the children by half of m_vActualSize to center everything
	// Also, if this is a vertical layout (that isn't reversed), start from the top (offset everything upward if there is extra room)
	if(m_bIsRootLayout)
	{
		glm::vec2 vOffset(m_vActualSize.x * 0.5f, m_vActualSize.y * 0.5f);
		std::for_each(m_ChildList.begin(), m_ChildList.end(), 
			[vOffset](IHyNode2d *pNode)
			{
				pNode->pos.Offset(-vOffset.x, -vOffset.y);
			});

		if(m_eLayoutType == HYORIENT_Vertical && !m_bReverse)
		{
			// TODO: TOP TO BOTTOM
			// 
			//vOffset.y = static_cast<float>(m_vActualSize.y);
			//std::for_each(m_ChildList.begin(), m_ChildList.end(),
			//	[vOffset](IHyNode2d *pNode)
			//	{
			//		pNode->pos.Offset(0.0f, vOffset.y);
			//	});
		}
	}

	return m_vActualSize;
}


void HyLayout::DistributeSizeOffsetsAlongOrien(HyOrientation eOrientation, HyOrientation eInverseOrien, int iOrienDifference, bool bPriorityItemsOnly)
{
	uint16 uiNumScalableItems;
	int32 iSizePolicyFlags;
	int32 iRemainderSignMultiplier;
	if(iOrienDifference >= 0)
	{
		if(bPriorityItemsOnly)
		{
			uiNumScalableItems = m_SizePolicyManifest[eOrientation].m_uiNumPriorityExpand;
			iSizePolicyFlags = HY_SIZEFLAG_EXPAND | HY_SIZEFLAG_PRIORITY;
		}
		else
		{
			uiNumScalableItems = m_SizePolicyManifest[eOrientation].m_uiNumExpand;
			iSizePolicyFlags = HY_SIZEFLAG_EXPAND;
		}
		iRemainderSignMultiplier = 1;
	}
	else
	{
		if(bPriorityItemsOnly)
		{
			uiNumScalableItems = m_SizePolicyManifest[eOrientation].m_uiNumPriorityShrink;
			iSizePolicyFlags = HY_SIZEFLAG_SHRINK | HY_SIZEFLAG_PRIORITY;
		}
		else
		{
			uiNumScalableItems = m_SizePolicyManifest[eOrientation].m_uiNumShrink;
			iSizePolicyFlags = HY_SIZEFLAG_SHRINK;
		}
		iRemainderSignMultiplier = -1;
	}

	if(uiNumScalableItems == 0 || iOrienDifference == 0)
		return;

	// Distribute the `iOrienDifference` to all children with an appropriate size policy (`iSizePolicyFlag`)
	int iSizeOffset = iOrienDifference / uiNumScalableItems;
	int iRemainderLeft = glm::abs(iOrienDifference) % uiNumScalableItems;

	int iScalableItemsLeft = uiNumScalableItems;
	for(int i = 0; i < static_cast<int>(m_ChildList.size()); ++i)
	{
		HyAssert(m_ChildList[i]->GetInternalFlags() & NODETYPE_IsGui, "HyLayout::GetDistributedSizeOffsets() - m_ChildList contains a non-Gui item");
		IHyGuiBase *pItem = static_cast<IHyGuiBase *>(m_ChildList[i]);
		if((pItem->GetSizePolicy(eOrientation) & iSizePolicyFlags) == iSizePolicyFlags)
		{
			int iDistributedRemainder = 0;
			if(iRemainderLeft > 0)
				iDistributedRemainder = (HyMath::Max(1, iRemainderLeft / iScalableItemsLeft) * iRemainderSignMultiplier);
						
			int iMin = pItem->GetMinSize()[eOrientation];
			int iMax = pItem->GetMaxSize()[eOrientation];
			if(vTargetSize[eInverseOrien] > 0 && pItem->IsLockedProportions())
			{
				// Update iMin and iMax if it's larger/smaller because of inverse dimension constraints
				glm::ivec2 vItemProportionalSize = HyMath::LockAspectRatio(m_DistributedSizeList[i].x, m_DistributedSizeList[i].y, vTargetSize.x, vTargetSize.y);
				iMin = HyMath::Min(m_DistributedSizeList[i][eOrientation], HyMath::Max(iMin, vItemProportionalSize[eOrientation]));
				iMax = HyMath::Max(m_DistributedSizeList[i][eOrientation], HyMath::Min(iMax, vItemProportionalSize[eOrientation]));
			}
			HyAssert(m_DistributedSizeList[i][eOrientation] >= iMin, "HyLayout::GetDistributedSizeOffsets() - Distributed size fell below min size constraint");
			HyAssert(m_DistributedSizeList[i][eOrientation] <= iMax, "HyLayout::GetDistributedSizeOffsets() - Distributed size exceeded max size constraint");

			if(m_DistributedSizeList[i][eOrientation] + (iSizeOffset + iDistributedRemainder) <= iMax &&
				m_DistributedSizeList[i][eOrientation] + (iSizeOffset + iDistributedRemainder) >= iMin)
			{
				m_DistributedSizeList[i][eOrientation] += (iSizeOffset + iDistributedRemainder);
			}
			else if(m_DistributedSizeList[i][eOrientation] + iDistributedRemainder <= iMax &&
					m_DistributedSizeList[i][eOrientation] + iDistributedRemainder >= iMin)
			{
				if(iOrienDifference >= 0)
					m_DistributedSizeList[i][eOrientation] = iMax;
				else
					m_DistributedSizeList[i][eOrientation] = iMin;
			}
			else
			{
				if(iOrienDifference >= 0)
				{
					iDistributedRemainder = iMax - m_DistributedSizeList[i][eOrientation];
					m_DistributedSizeList[i][eOrientation] = iMax;
				}
				else
				{
					iDistributedRemainder = iMin - m_DistributedSizeList[i][eOrientation];
					m_DistributedSizeList[i][eOrientation] = iMin;
				}
			}

			iRemainderLeft -= glm::abs(iDistributedRemainder);
			iScalableItemsLeft--;
		}
	}
	HyAssert(iScalableItemsLeft == 0, "HyLayout::GetDistributedSizeOffsets() - Not all scalable items were accounted for");
	
}

///*inline*/ void HyLayout::GetDistributedSizeOffsets(glm::ivec2 vTargetSize, glm::ivec2 vSizeHint, HyOrientation eOrientation, HyOrientation eInverseOrien)
//{
//	
//	
//	fExpandAmtOut = 0.0f;
//	fShrinkAmtOut = 0.0f;
//
//	// Distribute positive difference to all 'expanding' size policies
//	if(fDifference >= 0)
//	{
//		if(m_uiNumExpandItems > 0)
//			fExpandAmtOut = fDifference / m_uiNumExpandItems;
//	}
//	else // Distribute negative difference to all 'shrink' size policies
//	{
//		if(m_uiNumShrinkItems > 0)
//			fShrinkAmtOut = fDifference / m_uiNumShrinkItems;
//	}
//
//
//
//
//			//// Along 'eOrientation', distribute either 'fExpandAmt' or 'fShrinkAmt' among those with those size policies (FIRST PASS)
//		//if(vTargetSize[eOrientation] != 0)
//		//{
//		//	HySizePolicy eSizePolicy = pItem->GetSizePolicy(eOrientation);
//		//	vItemSize[eOrientation] += static_cast<int32>(fExpandAmt * (eSizePolicy & HY_SIZEFLAG_EXPAND));
//		//	vItemSize[eOrientation] += static_cast<int32>(fShrinkAmt * ((eSizePolicy & HY_SIZEFLAG_SHRINK) >> 1));
//		//}
//		//vItemSize[eOrientation] = HyMath::Clamp(vItemSize[eOrientation], vItemMinSize[eOrientation], vItemMaxSize[eOrientation]);
//
//
//	// TODO: Needs to also account for inverse constraints when the item has 'locked proportions'
//	asdf;
//
//		// Along 'eInverseOrien', either expand/shrink size and center within available space
//		if(vTargetSize[eInverseOrien] != 0)
//		{
//			int iAvailableInverseSpace = vTargetSize[eInverseOrien] - iInverseOrienMargin;
//
//			HySizePolicy eSizePolicy = pItem->GetSizePolicy(eInverseOrien);
//			if(vItemSize[eInverseOrien] <= iAvailableInverseSpace)
//			{
//				if((eSizePolicy & HY_SIZEFLAG_EXPAND) != 0)
//					vItemSize[eInverseOrien] += iAvailableInverseSpace - vItemSize[eInverseOrien];
//				
//				//vItemSize[eInverseOrien] = HyMath::Min(vItemSize[eInverseOrien], pItem->GetMaxSize()[eInverseOrien]);
//			}
//			else
//			{
//				if((eSizePolicy & HY_SIZEFLAG_SHRINK) != 0)
//					vItemSize[eInverseOrien] += iAvailableInverseSpace - vItemSize[eInverseOrien];
//
//				//vItemSize[eInverseOrien] = HyMath::Max(vItemSize[eInverseOrien], pItem->GetMinSize()[eInverseOrien]);
//			}
//		}
//
//}
