/**************************************************************************
*	HyButton.h
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#ifndef HyButton_h__
#define HyButton_h__

#include "Afx/HyStdAfx.h"
#include "Gui/Widgets/HyLabel.h"
#include "Scene/Nodes/Loadables/Objects/HyAudio2d.h"

class HyButton;
class HyButtonGroup;

class HyButton : public HyLabel
{
	friend class HyButtonGroup;

protected:
	enum ButtonAttributes
	{
		BTNATTRIB_IsKbDownState		= 1 << 22,		// Indicates this button is currently receiving keyboard input that is pressing (BTNATTRIB_IsDownState) the button
		BTNATTRIB_IsAutoExclusive	= 1 << 23,		// When ON, and this button is apart of an 'auto' HyButtonGroup, it will exclusively be checked with other 'BNTATTRIB_IsAutoExclusive' buttons
		BTNATTRIB_IsChecked			= 1 << 24,

		BTNATTRIB_NEXTFLAG			= 1 << 25
	};
	static_assert((int)BTNATTRIB_IsKbDownState == (int)LABELATTRIB_NEXTFLAG, "HyButton is not matching with base classes attrib flags");

	HyButtonGroup *						m_pButtonGroup;
	std::function<void(HyButton *)>		m_fpBtnClickedCallback;
	HyAudio2d							m_ClickedSound;

public:
	HyButton(HyEntity2d *pParent = nullptr);
	HyButton(const HyPanelInit &panelInit, HyEntity2d *pParent = nullptr);
	HyButton(const HyPanelInit &panelInit, const HyTextInit &textInit, HyEntity2d *pParent = nullptr);
	HyButton(const HyButton &copyRef);
	HyButton(HyButton &&donor) noexcept = delete;
	virtual ~HyButton();

	HyButton &operator=(const HyButton &rhs);
	HyButton &operator=(HyButton &&donor) noexcept = delete;

	virtual bool IsDepressed() const override;
	
	HyButtonGroup *GetButtonGroup() const;
	bool IsAutoExclusive() const;
	bool IsChecked() const;
	void SetChecked(bool bChecked);

	std::function<void(HyButton *)> GetButtonClickedCallback() const;
	HyNodePath GetAudioNodePath() const;
	void SetButtonClickedCallback(std::function<void(HyButton *)> fpCallBack, const HyNodePath &audioNodePath = HyNodePath());
	void InvokeButtonClicked();

protected:
	virtual void OnUiMouseClicked() override;
	virtual void OnRelinquishKeyboardFocus() override;
	virtual void OnUiKeyboardInput(HyKeyboardBtn eBtn, HyBtnPressState eBtnState, HyKeyboardModifer iMods) override;

	virtual void OnSetChecked(bool bChecked) { }
};

#endif /* HyButton_h__ */
