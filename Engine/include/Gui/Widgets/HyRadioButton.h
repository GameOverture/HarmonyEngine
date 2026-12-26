/**************************************************************************
*	HyRadioButton.h
*
*	Harmony Engine
*	Copyright (c) 2024 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#ifndef HyRadioButton_h__
#define HyRadioButton_h__

#include "Afx/HyStdAfx.h"
#include "Gui/Widgets/HyButton.h"

class HyRadioButton : public HyButton
{
protected:
	HyPrimitive2d									m_CheckCircle; // To be drawn on panel when IsChecked

	std::function<void(HyRadioButton *)>			m_fpOnCheckedChanged;

public:
	HyRadioButton(HyEntity2d *pParent = nullptr);
	HyRadioButton(const HyPanelInit &panelInit, HyEntity2d *pParent = nullptr);
	HyRadioButton(const HyPanelInit &panelInit, const HyTextInit &textInit, HyEntity2d *pParent = nullptr);
	HyRadioButton(const HyRadioButton &copyRef);
	HyRadioButton(HyRadioButton &&donor) noexcept = delete;
	virtual ~HyRadioButton();

	HyRadioButton &operator=(const HyRadioButton &rhs);
	HyRadioButton &operator=(HyRadioButton &&donor) noexcept = delete;

	void SetCheckedChangedCallback(std::function<void(HyRadioButton *)> fpCallback);

protected:
	virtual IHyNode2d *OnClone(uint32 uiCloneFlags) override;

	virtual void OnSetup() override;
	virtual void OnAssemble() override;

	virtual void OnUiMouseClicked() override;

	virtual void OnSetChecked(bool bChecked) override;
};

#endif /* HyRadioButton_h__ */
