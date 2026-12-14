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
	int32 iOrienOpeningMargin, iOrienClosingMargin, iInverseOrienMargins;
	if(m_eLayoutType == HYORIENT_Horizontal)
	{
		eOrientation = HYORIENT_Horizontal;
		eInverseOrien = HYORIENT_Vertical;
		iOrienOpeningMargin = m_Margins.left;
		iOrienClosingMargin = m_Margins.right;
		iInverseOrienMargins = m_Margins.top + m_Margins.bottom;
	}
	else
	{
		eOrientation = HYORIENT_Vertical;
		eInverseOrien = HYORIENT_Horizontal;
		iOrienOpeningMargin = m_Margins.bottom;
		iOrienClosingMargin = m_Margins.top;
		iInverseOrienMargins = m_Margins.left + m_Margins.right;
	}

	// Calculate what `m_DistributedSizeList` will ultimately be
	glm::ivec2 vCurSize = GetPreferredSize(); // NOTE: GetPreferredSize() sets/updates `m_SizePolicyManifest` and `m_DistributedSizeList` to each items' preferred size
	glm::ivec2 vAvailableSize = vTargetSize;
	if(m_bIsRootLayout)
		vAvailableSize -= glm::ivec2(iOrienOpeningMargin + iOrienClosingMargin, iInverseOrienMargins);
	vCurSize = DistributeSizeOffsets(eOrientation, eInverseOrien, vCurSize, vAvailableSize, true);
	if(vCurSize != vAvailableSize)
		vCurSize = DistributeSizeOffsets(eOrientation, eInverseOrien, vCurSize, vAvailableSize, false);

	// Go through each child item and set its position and Resize()
	glm::vec2 ptCurPos(m_Margins.left, m_Margins.bottom);
	int32 iMaxInverse = 0; // Used to determine the m_vActualSize when the inverse dimension was specified as '0'
	bool bReverseList = (m_eLayoutType == HYORIENT_Horizontal && m_bReverse) || (m_eLayoutType == HYORIENT_Vertical && !m_bReverse);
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
		glm::ivec2 vActualItemSize = pItem->Resize(m_DistributedSizeList[iChildIndex]);
		iMaxInverse = HyMath::Max(iMaxInverse, vActualItemSize[eInverseOrien] + iInverseOrienMargins);

		if(0 == (pItem->GetInternalFlags() & NODETYPE_IsGuiLayout)) // Position non-layout items to their bottom-lefts
			pItem->pos.Offset(pItem->GetWidth(0.5f), pItem->GetHeight(0.5f));

		ptCurPos[eOrientation] += vActualItemSize[eOrientation];
		pPrevItem = pItem;

		iChildIndex += 1 - (2 * static_cast<int>(bReverseList)); // Increment or decrement 'iChildIndex' without using conditional branching
	};
	if(bReverseList) // Vertical is Top -> Down (so it's easier to just reverse the child list order)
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
			if(vActualItemSize[eInverseOrien] < (vTargetSize[eInverseOrien] - iInverseOrienMargins))
				vOffset[eInverseOrien] += 0.5f * ((vTargetSize[eInverseOrien] - iInverseOrienMargins) - vActualItemSize[eInverseOrien]);

			pNode->pos.Offset(vOffset);
		});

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
			// TODO: TOP TO BOTTOM OFFSETTING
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

glm::ivec2 HyLayout::DistributeSizeOffsets(HyOrientation eOrientation, HyOrientation eInverseOrien, glm::ivec2 vCurSize, glm::ivec2 vTargetSize, bool bPriorityItemsOnly)
{
	int32 iPriorityModifierFlag = bPriorityItemsOnly ? HY_SIZEFLAG_PRIORITY : 0;

	if(vTargetSize[eOrientation] != 0)
	{
		uint32 uiNumExpandItems = 0;
		uint32 uiNumShrinkItems = 0;
		for(int i = 0; i < static_cast<int>(m_ChildList.size()); ++i)
		{
			HyAssert(m_ChildList[i]->GetInternalFlags() & NODETYPE_IsGui, "HyLayout::GetDistributedSizeOffsets() - m_ChildList contains a non-Gui item");
			IHyGuiBase *pItem = static_cast<IHyGuiBase *>(m_ChildList[i]);
			
			pItem->m_bExpandableFlag = (pItem->GetSizePolicy(eOrientation) & (HY_SIZEFLAG_EXPAND | iPriorityModifierFlag)) == (HY_SIZEFLAG_EXPAND | iPriorityModifierFlag);
			uiNumExpandItems += 1 * static_cast<int>(pItem->m_bExpandableFlag);
			pItem->m_bShrinkableFlag = (pItem->GetSizePolicy(eOrientation) & (HY_SIZEFLAG_SHRINK | iPriorityModifierFlag)) == (HY_SIZEFLAG_SHRINK | iPriorityModifierFlag);
			uiNumShrinkItems += 1 * static_cast<int>(pItem->m_bShrinkableFlag);
		}

		int iOrienDifference = vTargetSize[eOrientation] - vCurSize[eOrientation];
		while((iOrienDifference > 0 && uiNumExpandItems > 0) ||
			  (iOrienDifference < 0 && uiNumShrinkItems > 0))
		{
			int32 iSizeOffset;
			if(iOrienDifference > 0)
			{
				iSizeOffset = iOrienDifference / uiNumExpandItems;
				if(iSizeOffset == 0)
					iSizeOffset = 1;
			}
			else
			{
				iSizeOffset = iOrienDifference / uiNumShrinkItems;
				if(iSizeOffset == 0)
					iSizeOffset = -1;
			}

			// Distribute `iSizeOffset` to all children with an appropriate size policy (`iSizePolicyFlag`)
			for(int i = 0; i < static_cast<int>(m_ChildList.size()) && iOrienDifference != 0; ++i)
			{
				HyAssert(m_ChildList[i]->GetInternalFlags() & NODETYPE_IsGui, "HyLayout::GetDistributedSizeOffsets() - m_ChildList contains a non-Gui item");
				IHyGuiBase *pItem = static_cast<IHyGuiBase *>(m_ChildList[i]);
				glm::ivec2 vOldSize = m_DistributedSizeList[i];
				glm::ivec2 vMin = pItem->GetMinSize();
				glm::ivec2 vMax = pItem->GetMaxSize();
				HyAssert(m_DistributedSizeList[i][eOrientation] >= vMin[eOrientation] && m_DistributedSizeList[i][eOrientation] <= vMax[eOrientation], "HyLayout::GetDistributedSizeOffsets() - Item's eOrientation min/max size is invalid");
				HyAssert(m_DistributedSizeList[i][eInverseOrien] >= vMin[eInverseOrien] && m_DistributedSizeList[i][eInverseOrien] <= vMax[eInverseOrien], "HyLayout::GetDistributedSizeOffsets() - Item's eInverseOrien min/max size is invalid");

				if(pItem->IsLockedProportions()) // NOTE: When IsLockedProportions is true, both size policies in each dimension are the same
				{
					if((iSizeOffset > 0 && pItem->m_bExpandableFlag) || (iSizeOffset < 0 && pItem->m_bShrinkableFlag))
						m_DistributedSizeList[i][eOrientation] += iSizeOffset;

					glm::ivec2 vAspectRatioSpace;
					vAspectRatioSpace[eOrientation] = HyMath::Clamp(m_DistributedSizeList[i][eOrientation], vMin[eOrientation], vMax[eOrientation]);
					if(vTargetSize[eInverseOrien] > 0)
					{
						// Inverse has size contraint
						if(iSizeOffset > 0)
						{
							// Trying to grow
							if(vTargetSize[eInverseOrien] < vOldSize[eInverseOrien])
							{
								// But we actually are shrinking (because of inverse constraints)
								if(pItem->m_bShrinkableFlag) // Allowed to shrink
									vAspectRatioSpace[eInverseOrien] = HyMath::Clamp(vTargetSize[eInverseOrien], vMin[eInverseOrien], vMax[eInverseOrien]);
								else
									vAspectRatioSpace[eInverseOrien] = vOldSize[eInverseOrien];

								// Apply + check if min'ed out
								m_DistributedSizeList[i] = HyMath::LockAspectRatio(vOldSize.x, vOldSize.y, vAspectRatioSpace.x, vAspectRatioSpace.y);
								if(m_DistributedSizeList[i][eOrientation] == vMin[eOrientation] || m_DistributedSizeList[i][eInverseOrien] == vMin[eInverseOrien])
									pItem->m_bShrinkableFlag = false;
							}
							else
							{
								vAspectRatioSpace[eInverseOrien] = HyMath::Min(vTargetSize[eInverseOrien], vMax[eInverseOrien]);

								// Apply + check if maxed out
								m_DistributedSizeList[i] = HyMath::LockAspectRatio(vOldSize.x, vOldSize.y, vAspectRatioSpace.x, vAspectRatioSpace.y);
								if(m_DistributedSizeList[i][eOrientation] == vMax[eOrientation] || m_DistributedSizeList[i][eInverseOrien] == vMax[eInverseOrien])
									pItem->m_bExpandableFlag = false;
							}
						}
						else
						{
							// Trying to shrink - Only constraint would be to shrink even more
							vAspectRatioSpace[eInverseOrien] = HyMath::Max(vTargetSize[eInverseOrien], vMin[eInverseOrien]);

							// Apply + check if min'ed out
							m_DistributedSizeList[i] = HyMath::LockAspectRatio(vOldSize.x, vOldSize.y, vAspectRatioSpace.x, vAspectRatioSpace.y);
							if(m_DistributedSizeList[i][eOrientation] == vMin[eOrientation] || m_DistributedSizeList[i][eInverseOrien] == vMin[eInverseOrien])
								pItem->m_bShrinkableFlag = false;
						}
					}
					else
					{
						// Inverse is auto-sized - Use corresponding Max/Min respective to whether growing/shrinking
						if(iSizeOffset > 0)
						{
							vAspectRatioSpace[eInverseOrien] = vMax[eInverseOrien];

							// Apply + check if maxed out
							m_DistributedSizeList[i] = HyMath::LockAspectRatio(vOldSize.x, vOldSize.y, vAspectRatioSpace.x, vAspectRatioSpace.y);
							if(m_DistributedSizeList[i][eOrientation] == vMax[eOrientation] || m_DistributedSizeList[i][eInverseOrien] == vMax[eInverseOrien])
								pItem->m_bExpandableFlag = false;
						}
						else
						{
							vAspectRatioSpace[eInverseOrien] = vMin[eInverseOrien];

							// Apply + check if min'ed out
							m_DistributedSizeList[i] = HyMath::LockAspectRatio(vOldSize.x, vOldSize.y, vAspectRatioSpace.x, vAspectRatioSpace.y);
							if(m_DistributedSizeList[i][eOrientation] == vMin[eOrientation] || m_DistributedSizeList[i][eInverseOrien] == vMin[eInverseOrien])
								pItem->m_bShrinkableFlag = false;
						}
					}
				}
				else if((iSizeOffset > 0 && pItem->m_bExpandableFlag) || (iSizeOffset < 0 && pItem->m_bShrinkableFlag))
				{
					// NOT locked proportions
					m_DistributedSizeList[i][eOrientation] += iSizeOffset;

					if(m_DistributedSizeList[i][eOrientation] > vMax[eOrientation])
					{
						m_DistributedSizeList[i][eOrientation] = vMax[eOrientation];
						pItem->m_bExpandableFlag = false;
					}
					else if(m_DistributedSizeList[i][eOrientation] < vMin[eOrientation])
					{
						m_DistributedSizeList[i][eOrientation] = vMin[eOrientation];
						pItem->m_bShrinkableFlag = false;
					}
				}
		
				vCurSize += (m_DistributedSizeList[i] - vOldSize);
				iOrienDifference = vTargetSize[eOrientation] - vCurSize[eOrientation];
			}
		}
	}

	if(vTargetSize[eInverseOrien] != 0)
	{
		for(int i = 0; i < static_cast<int>(m_ChildList.size()); ++i)
		{
			IHyGuiBase *pItem = static_cast<IHyGuiBase *>(m_ChildList[i]);
			if(pItem->IsLockedProportions())
				continue; // Skip locked proportions items since they were already handled in the previous loop

			glm::ivec2 vOldSize = m_DistributedSizeList[i];
			if(m_DistributedSizeList[i][eInverseOrien] > vTargetSize[eInverseOrien] && (pItem->GetSizePolicy(eInverseOrien) & HY_SIZEFLAG_SHRINK) != 0)
			{
				m_DistributedSizeList[i][eInverseOrien] = HyMath::Max(vTargetSize[eInverseOrien], pItem->GetMinSize()[eInverseOrien]);
				vCurSize += (m_DistributedSizeList[i] - vOldSize);
			}
			else if(m_DistributedSizeList[i][eInverseOrien] < vTargetSize[eInverseOrien] && (pItem->GetSizePolicy(eInverseOrien) & HY_SIZEFLAG_EXPAND) != 0)
			{
				m_DistributedSizeList[i][eInverseOrien] = HyMath::Min(vTargetSize[eInverseOrien], pItem->GetMaxSize()[eInverseOrien]);
				vCurSize += (m_DistributedSizeList[i] - vOldSize);
			}
		}
	}

	return vCurSize;
}
