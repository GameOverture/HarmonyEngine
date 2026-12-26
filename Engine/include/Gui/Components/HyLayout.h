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

	std::vector<glm::ivec2>				m_DistributedSizeList;	// Size == NumChildren; Contains "valid" sizes for each child to help utilize available space - "valid" considers size policies, min/max constraints, and locked proportions

	int32								m_iWidgetSpacing;		// Spacing between widgets inside the layout
	HyMargins<int16>					m_Margins;				// Pixel margins

public:
	HyLayout(HyOrientation eLayoutType, int32 iWidgetSpacing, HyEntity2d *pParent = nullptr);
	HyLayout(const HyLayout &copyRef) = delete;
	HyLayout(HyLayout &&donor) noexcept = delete;
	virtual ~HyLayout();

	HyLayout &operator=(const HyLayout &rhs) = delete;
	HyLayout &operator=(HyLayout &&donor) noexcept = delete;

	bool IsRootLayout() const;
	void SetAsRootLayout(bool bIsRootLayout);

	HyOrientation GetLayoutType() const;
	void SetLayoutType(HyOrientation eLayoutType);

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
	virtual IHyNode2d *OnClone(uint32 uiCloneFlags) override { return nullptr; }
	virtual glm::ivec2 OnCalcPreferredSize() override;
	virtual glm::ivec2 OnResize(uint32 uiNewWidth, uint32 uiNewHeight) override;

	glm::ivec2 DistributeSizeOffsets(HyOrientation eOrientation, HyOrientation eInverseOrien, glm::ivec2 vCurSize, glm::ivec2 vTargetSize, bool bPriorityItemsOnly);

private:
	using IHyNode2d::Clone;
	using HyEntity2d::ChildAppend;
	using HyEntity2d::ChildInsert;
	using IHyGuiBase::SetMinSize;			// Min Size is dictated by the margins and items within the layout
};

#endif /* HyLayout_h__ */
