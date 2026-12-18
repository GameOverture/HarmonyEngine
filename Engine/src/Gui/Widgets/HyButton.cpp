/**************************************************************************
*	HyButton.h
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#include "Afx/HyStdAfx.h"
#include "Gui/Widgets/HyButton.h"
#include "Gui/Components/HyButtonGroup.h"
#include "HyEngine.h"

HyButton::HyButton(HyEntity2d *pParent /*= nullptr*/) :
	HyLabel(pParent),
	m_pButtonGroup(nullptr),
	m_fpBtnClickedCallback(nullptr)
{
	m_uiEntityAttribs |= WIDGETATTRIB_IsTypeButton;
	m_bUseWidgetStates = true;
	SetKeyboardFocusAllowed(true);
	SetHoverCursor(HYMOUSECURSOR_Hand);
}

HyButton::HyButton(const HyPanelInit &panelInit, HyEntity2d *pParent /*= nullptr*/) :
	HyLabel(panelInit, pParent),
	m_pButtonGroup(nullptr),
	m_fpBtnClickedCallback(nullptr)
{
	m_uiEntityAttribs |= WIDGETATTRIB_IsTypeButton;
	m_bUseWidgetStates = true;
	SetKeyboardFocusAllowed(true);
	SetHoverCursor(HYMOUSECURSOR_Hand);
}

HyButton::HyButton(const HyPanelInit &panelInit, const HyTextInit &textInit, HyEntity2d *pParent /*= nullptr*/) :
	HyLabel(panelInit, textInit, pParent),
	m_pButtonGroup(nullptr),
	m_fpBtnClickedCallback(nullptr)
{
	m_uiEntityAttribs |= WIDGETATTRIB_IsTypeButton;
	m_bUseWidgetStates = true;
	SetKeyboardFocusAllowed(true);
	SetHoverCursor(HYMOUSECURSOR_Hand);
}

HyButton::HyButton(const HyButton &copyRef) :
	HyLabel(copyRef),
	m_pButtonGroup(nullptr),
	m_fpBtnClickedCallback(copyRef.m_fpBtnClickedCallback),
	m_ClickedSound(copyRef.m_ClickedSound)
{
	m_uiEntityAttribs |= WIDGETATTRIB_IsTypeButton;
	m_bUseWidgetStates = true;
	SetKeyboardFocusAllowed(true);
	SetHoverCursor(HYMOUSECURSOR_Hand);

	if(copyRef.m_pButtonGroup)
	{
		m_pButtonGroup = copyRef.m_pButtonGroup;
		copyRef.m_pButtonGroup->AddButton(*this, copyRef.m_pButtonGroup->GetId(const_cast<HyButton *>(&copyRef)));
	}
}

/*virtual*/ HyButton::~HyButton()
{
	if(m_pButtonGroup)
		m_pButtonGroup->RemoveButton(*this);
}

HyButton &HyButton::operator=(const HyButton &rhs)
{
	if(this != &rhs)
	{
		HyLabel::operator=(rhs);
		m_fpBtnClickedCallback = rhs.m_fpBtnClickedCallback;
		m_pButtonGroup = rhs.m_pButtonGroup;
		if(m_pButtonGroup)
			m_pButtonGroup->AddButton(*this, rhs.m_pButtonGroup->GetId(const_cast<HyButton *>(&rhs)));
		m_ClickedSound = rhs.m_ClickedSound;
	}
	return *this;
}

/*virtual*/ bool HyButton::IsDepressed() const /*override*/
{
	return IHyWidget::IsDepressed() || (m_uiEntityAttribs & BTNATTRIB_IsKbDownState) != 0;
}

HyButtonGroup *HyButton::GetButtonGroup() const
{
	return m_pButtonGroup;
}

bool HyButton::IsAutoExclusive() const
{
	return (m_uiEntityAttribs & BTNATTRIB_IsAutoExclusive) != 0;
}

bool HyButton::IsChecked() const
{
	return m_uiEntityAttribs & BTNATTRIB_IsChecked;
}

void HyButton::SetChecked(bool bChecked)
{
	if(bChecked == IsChecked())
		return;

	if(bChecked)
		m_uiEntityAttribs |= BTNATTRIB_IsChecked;
	else
		m_uiEntityAttribs &= ~BTNATTRIB_IsChecked;

	if(m_pButtonGroup && m_pButtonGroup->ProcessButtonChecked(*this, bChecked) == false)
	{
		// Undo the change
		if(!bChecked)
			m_uiEntityAttribs |= BTNATTRIB_IsChecked;
		else
			m_uiEntityAttribs &= ~BTNATTRIB_IsChecked;

		return;
	}
	
	SetAssembleNeeded();
	OnSetChecked(bChecked);
}

std::function<void(HyButton *)> HyButton::GetButtonClickedCallback() const
{
	return m_fpBtnClickedCallback;
}

HyNodePath HyButton::GetAudioNodePath() const
{
	return m_ClickedSound.GetPath();
}

void HyButton::SetButtonClickedCallback(std::function<void(HyButton *)> fpCallBack, const HyNodePath &audioNodePath /*= HyNodePath()*/)
{
	m_fpBtnClickedCallback = fpCallBack;
	m_ClickedSound.Init(audioNodePath, this);
}

void HyButton::InvokeButtonClicked()
{
	OnMouseClicked();
}

/*virtual*/ void HyButton::OnUiMouseClicked() /*override*/
{
	if(m_fpBtnClickedCallback)
		m_fpBtnClickedCallback(this);

	if(m_ClickedSound.IsLoadDataValid() && m_ClickedSound.IsLoaded())
		m_ClickedSound.PlayOneShot(true);
}

/*virtual*/ void HyButton::OnRelinquishKeyboardFocus() /*override*/
{
	if((m_uiEntityAttribs & BTNATTRIB_IsKbDownState) != 0)
	{
		m_uiEntityAttribs &= ~BTNATTRIB_IsKbDownState;
		ApplyPanelState();
	}
}

/*virtual*/ void HyButton::OnUiKeyboardInput(HyKeyboardBtn eBtn, HyBtnPressState eBtnState, HyKeyboardModifer iMods) /*override*/
{
	if(eBtn == HYKEY_Space || eBtn == HYKEY_Enter)
	{
		if(eBtnState == HYBTN_Press && (m_uiEntityAttribs & BTNATTRIB_IsKbDownState) == 0)
		{
			m_uiEntityAttribs |= BTNATTRIB_IsKbDownState;
			ApplyPanelState();
		}
		else if(eBtnState == HYBTN_Release && (m_uiEntityAttribs & BTNATTRIB_IsKbDownState) != 0)
		{
			m_uiEntityAttribs &= ~BTNATTRIB_IsKbDownState;
			ApplyPanelState();

			if(IsDepressed() == false)
				InvokeButtonClicked();
		}
	}
}
