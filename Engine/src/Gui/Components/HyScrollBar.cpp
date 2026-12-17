/**************************************************************************
*	HyScrollBar.cpp
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#include "Afx/HyStdAfx.h"
#include "Gui/Components/HyScrollBar.h"
#include "HyEngine.h"

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//// PageControl class
//HyScrollBar::PageControl::PageControl(HyOrientation eOrientation, uint32 uiLength, uint32 uiDiameter, HyEntity2d *pParent) :
//	HyPrimitive2d(pParent),
//	m_uiDiameter(uiDiameter),
//	m_bIsDragging(false)
//{
//	SetMetrics(eOrientation, uiLength, uiDiameter, 1.0f);
//}
//
///*virtual*/ HyScrollBar::PageControl::~PageControl()
//{
//
//}
//
//uint32 HyScrollBar::PageControl::GetDiameter() const
//{
//	return m_uiDiameter;
//}
//
//void HyScrollBar::PageControl::SetDiameter(uint32 uiDiameter)
//{
//	m_uiDiameter = uiDiameter;
//}
//
//void HyScrollBar::PageControl::SetMetrics(HyOrientation eOrientation, uint32 uiLength, uint32 uiDiameter, float fSliderPercent)
//{
//
//}
//
//void HyScrollBar::PageControl::SetSliderPos(HyOrientation eOrientation, float fAnimScrollPos, float fClientTotalSize, float fClientShownSize)
//{
//
//}
//
//void HyScrollBar::PageControl::SetColor(HyColor color)
//{
//	
//}
//
///*virtual*/ void HyScrollBar::PageControl::OnUpdate() /*override*/
//{
//	if(m_bIsDragging)
//	{
//		if(HyEngine::Input().IsMouseBtnDown(HYMOUSE_BtnLeft) == false)
//		{
//			m_bIsDragging = false;
//			return;
//		}
//
//		glm::vec2 ptMousePos;
//		if(GetCoordinateSystem() >= 0)
//		{
//			if(HyEngine::Input().GetMouseWindowIndex() == GetCoordinateSystem())
//				ptMousePos = HyEngine::Input().GetMousePos();
//			else
//				return;
//		}
//		else
//			HyEngine::Input().GetWorldMousePos(ptMousePos);
//
//		glm::vec2 vDist = ptMousePos - m_ptDragPos;
//
//		HyScrollBar *pScrollBar = static_cast<HyScrollBar *>(m_pParent);
//		if(pScrollBar->GetOrientation() == HYORIENT_Vertical)
//			pScrollBar->OffsetSlider(vDist.y, false);
//		else
//			pScrollBar->OffsetSlider(vDist.x, false);
//
//		m_ptDragPos = ptMousePos;
//	}
//}
//
///*virtual*/ void HyScrollBar::PageControl::OnMouseDown() /*override*/
//{

//}
//
///*virtual*/ void HyScrollBar::PageControl::OnMouseClicked() /*override*/
//{
//	
//}
//
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//// Button class
//HyScrollBar::Button::Button(HyOrientation eOrientation, bool bPositive, uint32 uiDiameter, HyEntity2d *pParent) :
//	HyButton(pParent),
//	m_Panel(this),
//	m_Decal(this)
//{
//	EnableMouseInput();
//	SetMetrics(eOrientation, bPositive, uiDiameter);
//}
//
///*virtual*/ HyScrollBar::Button::~Button()
//{
//
//}
//
//void HyScrollBar::Button::SetColor(HyColor color)
//{
//	m_Panel.SetTint(color);
//	if(color.IsLight())
//		m_Decal.SetTint(color.Darken());
//	else
//		m_Decal.SetTint(color.Lighten());
//}
//
//void HyScrollBar::Button::SetMetrics(HyOrientation eOrientation, bool bPositive, uint32 uiDiameter)
//{

//}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// HyScrollBar class
HyScrollBar::HyScrollBar(HyOrientation eOrientation, float fDiameter, HyEntity2d *pParent) :
	IHyGuiBase(pParent),
	m_eOrientation(eOrientation),
	m_fDiameter(0.0f),
	m_bIsDragging(false),
	m_BarPanel(this),
	m_HandlePanel(this),
	m_PosBtn(this),
	m_NegBtn(this),
	m_fLineScrollAmt(20.0f),
	m_bIsValidMetrics(false),
	m_AnimScrollPos(*this, 0),
	m_fpCallback(nullptr),
	m_pCallbackData(nullptr)
{
	Setup(eOrientation, fDiameter);
}

HyScrollBar::HyScrollBar(HyOrientation eOrientation, const HyPanelInit &posBtnInit, const HyPanelInit &negBtnInit, const HyPanelInit &barInit, const HyPanelInit &handleInit, HyEntity2d *pParent) :
	IHyGuiBase(pParent),
	m_eOrientation(eOrientation),
	m_fDiameter(0.0f),
	m_bIsDragging(false),
	m_BarPanel(this),
	m_HandlePanel(this),
	m_PosBtn(this),
	m_NegBtn(this),
	m_fLineScrollAmt(20.0f),
	m_bIsValidMetrics(false),
	m_AnimScrollPos(*this, 0),
	m_fpCallback(nullptr),
	m_pCallbackData(nullptr)
{
	Setup(eOrientation, posBtnInit, negBtnInit, barInit, handleInit);
}

/*virtual*/ HyScrollBar::~HyScrollBar()
{
}

void HyScrollBar::Setup(HyOrientation eOrientation, float fDiameter)
{
	if(eOrientation == HYORIENT_Horizontal)
		Setup(eOrientation, HyPanelInit(fDiameter, fDiameter, 0.0f), HyPanelInit(fDiameter, fDiameter, 0.0f), HyPanelInit(fDiameter * 2, fDiameter, 0.0f), HyPanelInit(fDiameter * 0.9f, fDiameter, 0.0f));
	else
		Setup(eOrientation, HyPanelInit(fDiameter, fDiameter, 0.0f), HyPanelInit(fDiameter, fDiameter, 0.0f), HyPanelInit(fDiameter, fDiameter * 2, 0.0f), HyPanelInit(fDiameter, fDiameter * 0.9f, 0.0f));
}

void HyScrollBar::Setup(HyOrientation eOrientation, const HyPanelInit &posBtnInit, const HyPanelInit &negBtnInit, const HyPanelInit &barInit, const HyPanelInit &handleInit)
{
	m_eOrientation = eOrientation;
	if(m_eOrientation == HYORIENT_Vertical)
	{
		m_fDiameter = posBtnInit.m_fWidth;
	}
	else
	{
		m_fDiameter = posBtnInit.m_fHeight;
	}
	m_bIsDragging = false;
	HySetVec(m_ptDragPos, 0.0f, 0.0f);

	m_BarPanel.Setup(barInit);
	m_HandlePanel.Setup(handleInit);

	m_PosBtn.Setup(posBtnInit);
	m_PosBtn.SetButtonClickedCallback([this](HyButton *pPosBtn)
		{
			m_AnimScrollPos.Offset(m_fLineScrollAmt);
			InvokeOnScrollCallback();
		});
	m_PosBtn.SetEnabled(true);

	m_NegBtn.Setup(negBtnInit);
	m_NegBtn.SetButtonClickedCallback([this](HyButton *pPosBtn)
		{
			m_AnimScrollPos.Offset(-m_fLineScrollAmt);
			InvokeOnScrollCallback();
		});
	m_NegBtn.SetEnabled(true);

	SetAssembleNeeded();
}

HyOrientation HyScrollBar::GetOrientation() const
{
	return m_eOrientation;
}

float HyScrollBar::GetDiameter() const
{
	return m_fDiameter;
}

float HyScrollBar::GetLineScrollAmt() const
{
	return m_fLineScrollAmt;
}

void HyScrollBar::SetLineScrollAmt(float fLineScrollAmt)
{
	m_fLineScrollAmt = fLineScrollAmt;
}

//void HyScrollBar::SetColor(HyColor color)
//{
//	if(m_BarPanel.IsPrimForPanel())
//		m_BarPanel.GetPanelNode()->SetLayerColor(0, color);
//
//	if(color.IsLight())
//		m_Slider.SetTint(color.Darken());
//	else
//		m_Slider.SetTint(color.Lighten());
//
//	m_PageControl.SetColor(color);
//	m_PosBtn.SetColor(color);
//	m_NegBtn.SetColor(color);
//}

void HyScrollBar::SetMetrics(uint32 uiLength, uint32 uiClientTotalSize, uint32 uiClientShownSize)
{
	uint32 uiDiameter = GetDiameter();

	if(uiClientTotalSize <= 0 || uiClientTotalSize < uiClientShownSize)
	{
		m_bIsValidMetrics = false;
		return;
	}
	m_bIsValidMetrics = true;

	m_fClientTotalSize = static_cast<float>(uiClientTotalSize);
	m_fClientShownSize = static_cast<float>(uiClientShownSize);
	float fPercent = m_fClientShownSize / m_fClientTotalSize;

	if(m_eOrientation == HYORIENT_Horizontal)
	{
		m_BarPanel.SetPosition(static_cast<float>(uiDiameter), 0.0f);
		m_PosBtn.pos.Set(uiLength - uiDiameter, 0);
		m_NegBtn.pos.Set(0, 0);
	}
	else // HYORIENT_Vertical
	{
		m_BarPanel.SetPosition(0.0f, static_cast<float>(uiDiameter));
		m_PosBtn.pos.Set(0, 0);
		m_NegBtn.pos.Set(0, uiLength - uiDiameter);
	}

	InvokeOnScrollCallback();
}

bool HyScrollBar::IsValidMetrics() const
{
	return m_bIsValidMetrics;
}

void HyScrollBar::SetOnScrollCallback(HyScrollBarCallback fpCallback, void *pData)
{
	m_fpCallback = fpCallback;
	m_pCallbackData = pData;
}

void HyScrollBar::DoLineScroll(int32 iLinesOffset)
{
	if(iLinesOffset == 0)
		return;

	m_AnimScrollPos.Tween(m_AnimScrollPos.GetAnimDestination() + (iLinesOffset * m_fLineScrollAmt), 0.15f);
}

void HyScrollBar::DoPageScroll(int32 iPagesOffset)
{
	if(iPagesOffset == 0)
		return;

	m_AnimScrollPos.Tween(m_AnimScrollPos.GetAnimDestination() + (iPagesOffset * m_fClientShownSize), 0.15f);
}

void HyScrollBar::OffsetSlider(float fPixels, bool bOffsetClientContentPixels)
{
	if(m_eOrientation == HYORIENT_Vertical)
		fPixels *= -1.0f;

	if(bOffsetClientContentPixels == false)
	{
		// Convert fPixels to scroll bar size
		float fScrollBarLength = 0.0f;
		if(m_eOrientation == HYORIENT_Vertical)
			fScrollBarLength = m_BarPanel.GetHeight();
		else
			fScrollBarLength = m_BarPanel.GetWidth();

		fPixels = (fPixels * m_fClientTotalSize) / fScrollBarLength;
	}

	m_AnimScrollPos.Offset(fPixels);
	InvokeOnScrollCallback();
}

void HyScrollBar::ScrollTo(float fPos)
{
	m_AnimScrollPos.Set(fPos);
}

/*virtual*/ void HyScrollBar::OnUpdate() /*override*/
{
	if(m_AnimScrollPos.IsAnimating())
		InvokeOnScrollCallback();
}

/*virtual*/ void HyScrollBar::OnAssemble() /*override*/
{
	if(GetOrientation() == HYORIENT_Vertical)
	{
		if(m_PosBtn.panel.IsPrimForPanel() && m_PosBtn.panel.GetPanelNode())
		{
			glm::vec2 ptDownArrow[3];
			HySetVec(ptDownArrow[0], m_fDiameter * 0.2f, m_fDiameter * 0.8f);
			HySetVec(ptDownArrow[1], m_fDiameter * 0.5f, m_fDiameter * 0.2f);
			HySetVec(ptDownArrow[2], m_fDiameter * 0.8f, m_fDiameter * 0.8f);
			static_cast<HyPrimitive2d *>(m_PosBtn.panel.GetPanelNode())->SetAsPolygon(HyPanel::PRIMLAYER_EXTRA_START, ptDownArrow, 3, 0.0f);
		}
		
		if(m_NegBtn.panel.IsPrimForPanel() && m_NegBtn.panel.GetPanelNode())
		{
			glm::vec2 ptUpArrow[3];
			HySetVec(ptUpArrow[0], m_fDiameter * 0.2f, m_fDiameter * 0.2f);
			HySetVec(ptUpArrow[1], m_fDiameter * 0.5f, m_fDiameter * 0.8f);
			HySetVec(ptUpArrow[2], m_fDiameter * 0.8f, m_fDiameter * 0.2f);
			static_cast<HyPrimitive2d *>(m_NegBtn.panel.GetPanelNode())->SetAsPolygon(HyPanel::PRIMLAYER_EXTRA_START, ptUpArrow, 3, 0.0f);
		}
	}
	else // HYORIENT_Horizontal
	{
		if(m_PosBtn.panel.IsPrimForPanel() && m_PosBtn.panel.GetPanelNode())
		{
			glm::vec2 ptRightArrow[3];
			HySetVec(ptRightArrow[0], m_fDiameter * 0.2f, m_fDiameter * 0.8f);
			HySetVec(ptRightArrow[1], m_fDiameter * 0.8f, m_fDiameter * 0.5f);
			HySetVec(ptRightArrow[2], m_fDiameter * 0.2f, m_fDiameter * 0.2f);
			static_cast<HyPrimitive2d *>(m_PosBtn.panel.GetPanelNode())->SetAsPolygon(HyPanel::PRIMLAYER_EXTRA_START, ptRightArrow, 3, 0.0f);
		}
		
		if(m_NegBtn.panel.IsPrimForPanel() && m_NegBtn.panel.GetPanelNode())
		{
			glm::vec2 ptLeftArrow[3];
			HySetVec(ptLeftArrow[0], m_fDiameter * 0.2f, m_fDiameter * 0.5f);
			HySetVec(ptLeftArrow[1], m_fDiameter * 0.8f, m_fDiameter * 0.8f);
			HySetVec(ptLeftArrow[2], m_fDiameter * 0.8f, m_fDiameter * 0.2f);
			static_cast<HyPrimitive2d *>(m_NegBtn.panel.GetPanelNode())->SetAsPolygon(HyPanel::PRIMLAYER_EXTRA_START, ptLeftArrow, 3, 0.0f);
		}
	}
}

/*virtual*/ void HyScrollBar::OnMouseDown() /*override*/
{
	HyScrollBar *pScrollBar = static_cast<HyScrollBar *>(m_pParent);

	glm::vec2 ptMousePos;
	if(GetWindowIndex() >= 0)
		ptMousePos = HyEngine::Input().GetMousePos();
	else
		HyEngine::Input().GetWorldMousePos(ptMousePos);

	glm::vec2 vSliderSize = m_HandlePanel.GetSize();
	glm::vec2 ptSliderPos = m_HandlePanel.GetPosition();
	b2AABB sliderAABB = { { ptSliderPos.x, ptSliderPos.y }, { ptSliderPos.x + vSliderSize.x, ptSliderPos.y + vSliderSize.y } };
	if(pScrollBar->GetOrientation() == HYORIENT_Vertical)
	{
		sliderAABB.lowerBound.x -= m_fDiameter * 0.5f;
		sliderAABB.upperBound.x += m_fDiameter * 0.5f;
	}
	else
	{
		sliderAABB.lowerBound.y -= m_fDiameter * 0.5f;
		sliderAABB.upperBound.y += m_fDiameter * 0.5f;
	}
	
	if(HyMath::TestPointAABB(sliderAABB, ptMousePos))
	{
		m_bIsDragging = true;
		m_ptDragPos = ptMousePos;
	}
	else
	{
		
		if(pScrollBar->GetOrientation() == HYORIENT_Vertical)
		{
			if(ptMousePos.y >= b2AABB_Center(sliderAABB).y)
				pScrollBar->DoPageScroll(-1);
			else
				pScrollBar->DoPageScroll(1);
		}
		else // HYORIENT_Horizontal
		{
			if(ptMousePos.x >= b2AABB_Center(sliderAABB).x)
				pScrollBar->DoPageScroll(1);
			else
				pScrollBar->DoPageScroll(-1);
		}
	}
}

/*virtual*/ glm::ivec2 HyScrollBar::OnCalcPreferredSize() /*override*/ // Returns the preferred size (may also set Min/Max sizes). Returned result is set to 'm_vSizeHint'.
{
	// TODO: Properly calculate the size
	if(m_eOrientation == HYORIENT_Horizontal)
		return glm::ivec2(static_cast<int32>(m_fDiameter * 2), static_cast<int32>(m_fDiameter));
	else
		return glm::ivec2(static_cast<int32>(m_fDiameter), static_cast<int32>(m_fDiameter * 2));
}

/*virtual*/ glm::ivec2 HyScrollBar::OnResize(uint32 uiNewWidth, uint32 uiNewHeight) /*override*/ // Returns the size *this was actually set to (which may be different than what's passed in due to constraints)
{
	// TODO: Properly set the size
	return glm::ivec2();
}

void HyScrollBar::InvokeOnScrollCallback()
{
	// Clamp scroll - Will stop any anim/tween if .Set() is called
	if(m_AnimScrollPos.Get() < 0.0f)
		m_AnimScrollPos.Set(0.0f);
	else if(m_AnimScrollPos.Get() > static_cast<float>(m_fClientTotalSize - m_fClientShownSize))
		m_AnimScrollPos.Set(static_cast<float>(m_fClientTotalSize - m_fClientShownSize));

	//m_PageControl.SetSliderPos(m_eORIENTATION, , m_fClientTotalSize, m_fClientShownSize);
	
	if(GetOrientation() == HYORIENT_Vertical)
		m_HandlePanel.SetPosition(m_fDiameter * 0.25f, (((m_fClientTotalSize - m_fClientShownSize) - m_AnimScrollPos.Get()) * (m_BarPanel.GetHeight() - m_HandlePanel.GetHeight())) / (m_fClientTotalSize - m_fClientShownSize));
	else
		m_HandlePanel.SetPosition((m_AnimScrollPos.Get() * (m_BarPanel.GetWidth() - m_HandlePanel.GetWidth())) / (m_fClientTotalSize - m_fClientShownSize), m_fDiameter * 0.25f);

	if(m_fpCallback)
		m_fpCallback(this, m_AnimScrollPos.Get(), m_fClientTotalSize - m_fClientShownSize, m_pCallbackData);
}
