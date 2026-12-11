/**************************************************************************
*	HySpacer.cpp
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#include "Afx/HyStdAfx.h"
#include "Gui/Components/HySpacer.h"
#include "Window/HyWindow.h"
#include "Scene/Nodes/Objects/HyCamera.h"

HySpacer::HySpacer(HyOrientation eOrienType) :
	IHyWidget(nullptr),
	m_eORIEN_TYPE(eOrienType),
	m_uiSizeHint(0)
{
	m_uiFlags |= NODETYPE_IsGuiSpacer;
	m_eLoadState = HYLOADSTATE_Loaded;
}

/*virtual*/ HySpacer::~HySpacer()
{
}

HyOrientation HySpacer::GetOrientation() const
{
	return m_eORIEN_TYPE;
}

int32 HySpacer::GetActualSize()
{
	return static_cast<int32>((m_eORIEN_TYPE == HYORIENT_Horizontal) ? GetWidth() : GetHeight());
}

void HySpacer::Setup(HySizePolicy eSizePolicy, uint32 uiSizeHint)
{
	HyAssert(m_pParent && (m_pParent->GetInternalFlags() & NODETYPE_IsGuiLayout) != 0, "HySpacer::Setup() invoked and not attached to a layout");

	m_uiSizeHint = uiSizeHint;
	if(m_eORIEN_TYPE == HYORIENT_Horizontal)
		SetSizePolicy(eSizePolicy, HYSIZEPOLICY_Fixed, false);
	else
		SetSizePolicy(HYSIZEPOLICY_Fixed, eSizePolicy, false);
}

void HySpacer::SetSize(uint32 uiSizeHint)
{
	m_uiSizeHint = uiSizeHint;
	if(m_eORIEN_TYPE == HYORIENT_Horizontal)
		Resize(m_uiSizeHint, 0);
	else
		Resize(0, m_uiSizeHint);
}

void HySpacer::SetDebugPrim(HyPrimitive2d &debugPrim, HyCamera2d *pCamera)
{
	if(GetWindowIndex() >= 0 && GetWindowIndex() != pCamera->GetWindow().GetIndex())
	{
		HyLogWarning("HySpacer::SetDebugPrim was passed a camera that is incompatible with this spacer");
		return;
	}

	const glm::mat4 &mtxSceneRef = GetSceneTransform(0.0f);
	glm::vec3 ptTranslation = mtxSceneRef[3];
	glm::vec3 vScale = glm::vec3(glm::length(mtxSceneRef[0]), glm::length(mtxSceneRef[1]), glm::length(mtxSceneRef[2]));

	glm::vec2 pt1 = ptTranslation;
	glm::vec2 pt2 = ptTranslation;
	float fSize = 0.0f;
	if(GetOrientation() == HYORIENT_Horizontal)
	{
		pt1.x -= GetWidth(vScale.x) * 0.5f;
		pt2.x += GetWidth(vScale.x) * 0.5f;
	}
	else
	{
		pt1.y -= GetHeight(vScale.y) * 0.5f;
		pt2.y += GetHeight(vScale.y) * 0.5f;
	}

	if(GetWindowIndex() < 0) // Worldspace
	{
		pCamera->ProjectToCamera(pt1, pt1);
		pCamera->ProjectToCamera(pt2, pt2);
	}

	debugPrim.UseWindowCoordinates(pCamera->GetWindow().GetIndex());
	debugPrim.SetDisplayOrder(GetDisplayOrder() + 1);
	debugPrim.SetVisible(IsVisible() && (GetInternalFlags() & EXPLICIT_ParentsVisible));

	debugPrim.SetAsLineSegment(0, pt1, pt2, 2.0f);
	debugPrim.SetLayerColor(0, HyColor::Pink);
}

/*virtual*/ glm::ivec2 HySpacer::OnCalcPreferredSize() /*override*/
{
	if(m_eORIEN_TYPE == HYORIENT_Horizontal)
		return glm::ivec2(m_uiSizeHint, 0);
	else
		return glm::ivec2(0, m_uiSizeHint);
}

/*virtual*/ glm::ivec2 HySpacer::OnResize(uint32 uiNewWidth, uint32 uiNewHeight) /*override*/
{
	return glm::ivec2(uiNewWidth, uiNewHeight);
}
