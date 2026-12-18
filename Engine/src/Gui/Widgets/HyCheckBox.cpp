/**************************************************************************
*	HyCheckBox.h
*
*	Harmony Engine
*	Copyright (c) 2022 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#include "Afx/HyStdAfx.h"
#include "Gui/Widgets/HyCheckBox.h"
#include "Diagnostics/Console/IHyConsole.h"

HyCheckBox::HyCheckBox(HyEntity2d *pParent /*= nullptr*/) :
	HyButton(pParent),
	m_CheckMark(this)
{
	SetAsSideBySide();
}

HyCheckBox::HyCheckBox(const HyPanelInit &panelInit, HyEntity2d *pParent /*= nullptr*/) :
	HyButton(panelInit, pParent),
	m_CheckMark(this)
{
	SetAsSideBySide();
}

HyCheckBox::HyCheckBox(const HyPanelInit &panelInit, const HyTextInit &textInit, HyEntity2d *pParent /*= nullptr*/) :
	HyButton(panelInit, textInit, pParent),
	m_CheckMark(this)
{
	SetAsSideBySide();
}

HyCheckBox::HyCheckBox(const HyCheckBox &copyRef) :
	HyButton(copyRef),
	m_CheckMark(copyRef.m_CheckMark),
	m_fpOnCheckedChanged(copyRef.m_fpOnCheckedChanged)
{
	ChildAppend(m_CheckMark);
	SetAsSideBySide();
}

/*virtual*/ HyCheckBox::~HyCheckBox()
{
}

HyCheckBox &HyCheckBox::operator=(const HyCheckBox &rhs)
{
	if(this != &rhs)
	{
		HyButton::operator=(rhs);
		m_CheckMark = rhs.m_CheckMark;
		m_fpOnCheckedChanged = rhs.m_fpOnCheckedChanged;
	}
	return *this;
}

void HyCheckBox::SetCheckedChangedCallback(std::function<void(HyCheckBox *)> fpCallback)
{
	m_fpOnCheckedChanged = fpCallback;
}

/*virtual*/ void HyCheckBox::OnSetup() /*override*/
{
	SetAsSideBySide();
}

/*virtual*/ void HyCheckBox::OnAssemble() /*override*/
{
	HyButton::OnAssemble();

	std::vector<glm::vec2> checkMarkVerts;
	checkMarkVerts.push_back(glm::vec2(panel.GetWidth(-0.4f), 0.0f));
	checkMarkVerts.push_back(glm::vec2(0.0f, panel.GetHeight(-0.4f)));
	checkMarkVerts.push_back(glm::vec2(panel.GetWidth(0.4f), panel.GetHeight(0.4f)));
	m_CheckMark.SetAsLineChain(0, checkMarkVerts, false, 4.0f);
	
	m_CheckMark.SetLayerColor(0, panel.GetTertiaryColor());
	if(panel.GetPanelNode())
		m_CheckMark.pos.Set(panel.GetPanelNode()->pos);
	else
		m_CheckMark.pos.Set(0.0f, 0.0f);
	m_CheckMark.alpha.Set(IsChecked() ? 1.0f : 0.0f);
}

/*virtual*/ void HyCheckBox::OnUiMouseClicked() /*override*/
{
	HyButton::OnUiMouseClicked();
	SetChecked(!IsChecked());
}

/*virtual*/ void HyCheckBox::OnSetChecked(bool bChecked) /*override*/
{
	if(m_fpOnCheckedChanged)
		m_fpOnCheckedChanged(this);

	m_CheckMark.alpha.Set(bChecked ? 1.0f : 0.0f);
}
