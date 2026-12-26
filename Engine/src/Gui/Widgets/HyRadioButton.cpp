/**************************************************************************
*	HyRadioButton.h
*
*	Harmony Engine
*	Copyright (c) 2024 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#include "Afx/HyStdAfx.h"
#include "Gui/Widgets/HyRadioButton.h"
#include "Diagnostics/Console/IHyConsole.h"

HyRadioButton::HyRadioButton(HyEntity2d *pParent /*= nullptr*/) :
	HyButton(pParent),
	m_CheckCircle(this),
	m_fpOnCheckedChanged(nullptr)
{
	m_uiEntityAttribs |= BTNATTRIB_IsAutoExclusive;
	SetAsSideBySide();
}

HyRadioButton::HyRadioButton(const HyPanelInit &panelInit, HyEntity2d *pParent /*= nullptr*/) :
	HyButton(panelInit, pParent),
	m_CheckCircle(this),
	m_fpOnCheckedChanged(nullptr)
{
	m_uiEntityAttribs |= BTNATTRIB_IsAutoExclusive;
	SetAsSideBySide();
}

HyRadioButton::HyRadioButton(const HyPanelInit &panelInit, const HyTextInit &textInit, HyEntity2d *pParent /*= nullptr*/) :
	HyButton(panelInit, textInit, pParent),
	m_CheckCircle(this),
	m_fpOnCheckedChanged(nullptr)
{
	m_uiEntityAttribs |= BTNATTRIB_IsAutoExclusive;
	SetAsSideBySide();
}

HyRadioButton::HyRadioButton(const HyRadioButton &copyRef) :
	HyButton(copyRef),
	m_CheckCircle(copyRef.m_CheckCircle),
	m_fpOnCheckedChanged(copyRef.m_fpOnCheckedChanged)
{
	ChildAppend(m_CheckCircle);
	SetAsSideBySide();
}

/*virtual*/ HyRadioButton::~HyRadioButton()
{
}

HyRadioButton &HyRadioButton::operator=(const HyRadioButton &rhs)
{
	if(this != &rhs)
	{
		HyButton::operator=(rhs);
		m_CheckCircle = rhs.m_CheckCircle;
		m_fpOnCheckedChanged = rhs.m_fpOnCheckedChanged;
		SetAssembleNeeded();
	}
	return *this;
}

void HyRadioButton::SetCheckedChangedCallback(std::function<void(HyRadioButton *)> fpCallback)
{
	m_fpOnCheckedChanged = fpCallback;
}

/*virtual*/ IHyNode2d *HyRadioButton::OnClone(uint32 uiCloneFlags) /*override*/
{
	HyRadioButton *pClonedRadioButton = HY_NEW HyRadioButton(*this);
	if((uiCloneFlags & HYCLONE_PreventLoading) == 0 && IsLoaded())
		pClonedRadioButton->Load();

	return pClonedRadioButton;
}

/*virtual*/ void HyRadioButton::OnSetup() /*override*/
{
	SetAsSideBySide();
}

/*virtual*/ void HyRadioButton::OnAssemble() /*override*/
{
	HyButton::OnAssemble();

	float fRadius = (HyMath::Min(panel.GetWidth(), panel.GetHeight()) - (panel.GetFrameStrokeSize() * 4)) * 0.5f;
	m_CheckCircle.SetAsCircle(0, fRadius, 0.0f);
	m_CheckCircle.SetAsCircle(1, fRadius - panel.GetFrameStrokeSize(), 0.0f);
	if(panel.GetPanelNode())
		m_CheckCircle.pos.Set(panel.GetPanelNode()->pos);
	else
		m_CheckCircle.pos.Set(0.0f, 0.0f);

	m_CheckCircle.SetLayerColor(0, panel.GetTertiaryColor().Lighten());
	m_CheckCircle.SetLayerColor(1, panel.GetTertiaryColor());

	m_CheckCircle.alpha.Set(IsChecked() ? 1.0f : 0.0f);
}

/*virtual*/ void HyRadioButton::OnUiMouseClicked() /*override*/
{
	HyButton::OnUiMouseClicked();
	SetChecked(!IsChecked());
}

/*virtual*/ void HyRadioButton::OnSetChecked(bool bChecked) /*override*/
{
	if(m_fpOnCheckedChanged)
		m_fpOnCheckedChanged(this);

	m_CheckCircle.alpha.Set(bChecked ? 1.0f : 0.0f);
}
