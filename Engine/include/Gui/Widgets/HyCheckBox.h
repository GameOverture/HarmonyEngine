/**************************************************************************
*	HyCheckBox.h
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#ifndef HyCheckBox_h__
#define HyCheckBox_h__

#include "Afx/HyStdAfx.h"
#include "Gui/Widgets/HyButton.h"

class HyCheckBox : public HyButton
{
protected:
	HyPrimitive2d								m_CheckMark; // To be drawn on panel when IsChecked
	std::function<void(HyCheckBox *)>			m_fpOnCheckedChanged;

public:
	HyCheckBox(HyEntity2d *pParent = nullptr);
	HyCheckBox(const HyPanelInit &panelInit, HyEntity2d *pParent = nullptr);
	HyCheckBox(const HyPanelInit &panelInit, const HyTextInit &textInit, HyEntity2d *pParent = nullptr);
	HyCheckBox(const HyCheckBox &copyRef);
	HyCheckBox(HyCheckBox &&donor) noexcept = delete;
	virtual ~HyCheckBox();

	HyCheckBox &operator=(const HyCheckBox &rhs);
	HyCheckBox &operator=(HyCheckBox &&donor) noexcept = delete;

	void SetCheckedChangedCallback(std::function<void(HyCheckBox *)> fpCallback);

protected:
	virtual void OnSetup() override;
	virtual void OnAssemble() override;

	virtual void OnUiMouseClicked() override;

	virtual void OnSetChecked(bool bChecked) override;
};

#endif /* HyCheckBox_h__ */
