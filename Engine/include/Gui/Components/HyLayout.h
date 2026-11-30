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
	HyOrientation						m_eLayoutType;
	bool								m_bReverse;			// By default items are appended left->right, or top->bottom (NOTE: 'm_bReverse' is defaulted ON when 'm_eOrientation' is HYORIEN_Vertical to achieve top->bottom as default)

	uint32								m_uiNumExpandItems;	// How many child items have a size policy of EXPAND
	uint32								m_uiNumShrinkItems;	// How many child items have a size policy of SHRINK

	int32								m_iWidgetSpacing;	// Spacing between widgets inside the layout
	HyMargins<int16>					m_Margins;			// Pixel margins

public:
	HyLayout(HyOrientation eLayoutType, int32 iWidgetSpacing, HyEntity2d *pParent = nullptr);
	virtual ~HyLayout();

	bool IsRootLayout() const;
	void SetAsRootLayout(bool bIsRootLayout);

	HyOrientation GetLayoutType() const;
	void SetLayoutType(HyOrientation eLayoutType);

	virtual HySizePolicy GetSizePolicy(HyOrientation eOrien) const override;

	void AppendItem(IHyGuiBase &itemRef);
	bool RemoveItem(IHyGuiBase &itemRef);
	void DetachAllItems();

	bool IsReverseOrder() const;
	void ReverseOrder(bool bReverse);

	const HyMargins<int16> &GetMargins() const;
	void SetMargins(int16 iLeft, int16 iBottom, int16 iRight, int16 iTop);
	void SetMargins(const HyMargins<int16> &newMargins);
	int32 GetWidgetSpacing() const;
	void SetWidgetSpacing(int32 iWidgetSpacing);

	bool RequestWidgetFocus(IHyWidget *pWidget);
	bool IsWidgetInputAllowed();

	void SetDebugBox(HyPrimitive2d &debugBox, HyCamera2d *pCamera);

protected:
	virtual glm::ivec2 OnCalcPreferredSize() override;
	virtual glm::ivec2 OnResize(uint32 uiNewWidth, uint32 uiNewHeight) override;

	void GetDistributedScalingAmts(int32 iTargetLength, int32 iCurrLength, float &fExpandAmtOut, float &fShrinkAmtOut);

private:
	using HyEntity2d::ChildAppend;
	using HyEntity2d::ChildInsert;
	using IHyGuiBase::SetMinSize;			// Min Size is dictated by the margins and items within the layout
};

#endif /* HyLayout_h__ */
