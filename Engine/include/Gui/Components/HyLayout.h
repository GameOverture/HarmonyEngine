/**************************************************************************
*	HyLayout.h
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#ifndef HyLayout_h__
#define HyLayout_h__

#include "Afx/HyStdAfx.h"
#include "Gui/IHyGuiBase.h"
#include "Scene/Nodes/Loadables/Bodies/Drawables/Objects/HyPrimitive2d.h"

class IHyWidget;
class HyCamera2d;

class HyLayout : public IHyGuiBase
{
	enum Layer
	{
		LAYER_Border = 0,
		LAYER_Margin
	};

	bool								m_bIsRootLayout;
	bool								m_bReverse;
	HyOrientation						m_eLayoutType;

	struct SizePolicyManifest
	{
		uint16							m_uiNumExpand;
		uint16							m_uiNumShrink;
		uint16							m_uiNumPriorityExpand;
		uint16							m_uiNumPriorityShrink;
	};
	SizePolicyManifest					m_SizePolicyManifest[HYNUM_ORIENTATIONS];
	std::vector<glm::ivec2>				m_DistributedSizeList;	// Size == NumChildren; Contains "valid" sizes for each child to help utilize available space - "valid" considers size policies, min/max constraints, and locked proportions

	int32								m_iWidgetSpacing;		// Spacing between widgets inside the layout
	HyMargins<int16>					m_Margins;				// Pixel margins

public:
	HyLayout(HyOrientation eLayoutType, int32 iWidgetSpacing, HyEntity2d *pParent = nullptr);
	virtual ~HyLayout();

	bool IsRootLayout() const;
	void SetAsRootLayout(bool bIsRootLayout);

	HyOrientation GetLayoutType() const;
	void SetLayoutType(HyOrientation eLayoutType);

	//virtual HySizePolicy GetSizePolicy(HyOrientation eOrien) const override;

	void AppendItem(IHyGuiBase &itemRef);
	bool RemoveItem(IHyGuiBase &itemRef);
	void DetachAllItems();

	bool IsReverseOrder() const;
	void SetReverseOrder(bool bReverse);

	const HyMargins<int16> &GetMargins() const;
	void SetMargins(int16 iLeft, int16 iBottom, int16 iRight, int16 iTop);
	void SetMargins(const HyMargins<int16> &newMargins);
	int32 GetWidgetSpacing() const;
	void SetWidgetSpacing(int32 iWidgetSpacing);

	int32 GetNumSpacers() const;

	bool RequestWidgetFocus(IHyWidget *pWidget);
	bool IsWidgetInputAllowed();

	void SetDebugBox(HyPrimitive2d &debugBox, HyCamera2d *pCamera);

protected:
	virtual glm::ivec2 OnCalcPreferredSize() override;
	virtual glm::ivec2 OnResize(uint32 uiNewWidth, uint32 uiNewHeight) override;

	void DistributeSizeOffsetsAlongOrien(HyOrientation eOrientation, HyOrientation eInverseOrien, int iOrienDifference, bool bPriorityItemsOnly);
	//inline void GetDistributedSizeOffsets(std::vector<glm::ivec2> &distributedSizeOffsetListRef, glm::ivec2 vTargetSize, glm::ivec2 vSizeHint, HyOrientation eOrientation, HyOrientation eInverseOrien);

private:
	using HyEntity2d::ChildAppend;
	using HyEntity2d::ChildInsert;
	using IHyGuiBase::SetMinSize;			// Min Size is dictated by the margins and items within the layout
};

#endif /* HyLayout_h__ */
