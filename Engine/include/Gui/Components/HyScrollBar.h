/**************************************************************************
*	HyScrollBar.h
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#ifndef HyScrollBar_h__
#define HyScrollBar_h__

#include "Afx/HyStdAfx.h"
#include "Gui/Widgets/HyButton.h"

class HyScrollBar;
typedef std::function<void(HyScrollBar *pSelf, float fNewPosition, float fTotalRange, void *pData)> HyScrollBarCallback;

class HyScrollBar : public IHyGuiBase
{
	HyOrientation				m_eOrientation;

	float						m_fDiameter;
	bool						m_bIsDragging;
	glm::vec2					m_ptDragPos;

	HyPanel						m_BarPanel;
	HyPanel						m_HandlePanel;
	HyButton					m_PosBtn;
	HyButton					m_NegBtn;
	float						m_fLineScrollAmt;

	bool						m_bIsValidMetrics;

	HyAnimVec1					m_AnimScrollPos;

	float						m_fClientTotalSize;
	float						m_fClientShownSize;

	HyScrollBarCallback			m_fpCallback;
	void *						m_pCallbackData;

public:
	HyScrollBar(HyOrientation eOrientation, float fDiameter, HyEntity2d *pParent);
	HyScrollBar(HyOrientation eOrientation, const HyPanelInit &posBtnInit, const HyPanelInit &negBtnInit, const HyPanelInit &barInit, const HyPanelInit &handleInit, HyEntity2d *pParent);
	HyScrollBar(const HyScrollBar &copyRef);
	HyScrollBar(HyScrollBar &&donor) noexcept = delete;
	virtual ~HyScrollBar();

	HyScrollBar &operator=(const HyScrollBar &rhs) = delete;
	HyScrollBar &operator=(HyScrollBar &&donor) noexcept = delete;

	void Setup(HyOrientation eOrientation, float fDiameter);
	void Setup(HyOrientation eOrientation, const HyPanelInit &posBtnInit, const HyPanelInit &negBtnInit, const HyPanelInit &barInit, const HyPanelInit &handleInit);

	HyOrientation GetOrientation() const;

	float GetDiameter() const;

	float GetLineScrollAmt() const;
	void SetLineScrollAmt(float fLineScrollAmt);

	//void SetColor(HyColor color);
	//void SetDiameter(uint32 uiDiameter);
	void SetMetrics(uint32 uiLength, uint32 uiClientTotalSize, uint32 uiClientShownSize);
	bool IsValidMetrics() const;

	void SetOnScrollCallback(HyScrollBarCallback fpCallback, void *pData);

	void DoLineScroll(int32 iLinesOffset);
	void DoPageScroll(int32 iPagesOffset);

	void OffsetSlider(float fPixels, bool bOffsetClientContentPixels);
	void ScrollTo(float fPos);

protected:
	virtual IHyNode2d *OnClone(uint32 uiCloneFlags) override;

	virtual void OnUpdate() override;
	virtual void OnAssemble() override;

	virtual void OnMouseDown() override;

	virtual glm::ivec2 OnCalcPreferredSize() override; // Returns the preferred size (may also set Min/Max sizes). Returned result is set to 'm_vSizeHint'.
	virtual glm::ivec2 OnResize(uint32 uiNewWidth, uint32 uiNewHeight) override;	// Returns the size *this was actually set to (which may be different than what's passed in due to constraints)

private:
	void InvokeOnScrollCallback();
};

#endif /* HyScrollBar_h__ */
