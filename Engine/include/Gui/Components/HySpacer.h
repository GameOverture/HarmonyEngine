/**************************************************************************
*	HySpacer.h
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#ifndef HySpacer_h__
#define HySpacer_h__

#include "Afx/HyStdAfx.h"
#include "Gui/Widgets/IHyWidget.h"
#include "Scene/Nodes/Loadables/Bodies/Drawables/Objects/HyPrimitive2d.h"

// This class is used internally in HyGui (via ::InsertSpacer()) and are managed indirectly with HySpacerHandle's (via ::SetSpacer())
class HyGui;
class HyCamera2d;

class HySpacer : public IHyWidget
{
	friend class HyGui;

	const HyOrientation		m_eORIEN_TYPE;
	uint32					m_uiSizeHint;

	HySpacer(HyOrientation eOrienType);
	HySpacer(const HySpacer &copyRef) = delete;
	HySpacer(HySpacer &&donor) noexcept = delete;
public:
	virtual ~HySpacer();

	HySpacer &operator=(const HySpacer &rhs) = delete;
	HySpacer &operator=(HySpacer &&donor) noexcept = delete;

	HyOrientation GetOrientation() const;
	int32 GetActualSize();
	void Setup(HySizePolicy eSizePolicy, uint32 uiSizeHint);
	void SetSize(uint32 uiSizeHint);

	void SetDebugPrim(HyPrimitive2d &debugPrim, HyCamera2d *pCamera);

protected:
	virtual IHyNode2d *OnClone(uint32 uiCloneFlags) override { return nullptr; }
	virtual glm::ivec2 OnCalcPreferredSize() override;
	virtual glm::ivec2 OnResize(uint32 uiNewWidth, uint32 uiNewHeight) override;

private:
	using IHyNode2d::Clone;
};

#endif /* HySpacer_h__ */
