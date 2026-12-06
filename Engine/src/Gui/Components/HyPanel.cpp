/**************************************************************************
*	HyPanel.cpp
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#include "Afx/HyStdAfx.h"
#include "Gui/Components/HyPanel.h"
#include "Diagnostics/Console/IHyConsole.h"
#include "Scene/Nodes/Loadables/Bodies/Drawables/Objects/HySprite2d.h"
#include "Assets/Nodes/Objects/HySpriteData.h"
#include "Scene/Nodes/Loadables/Bodies/Drawables/Objects/HySpine2d.h"
#include "Scene/Nodes/Loadables/Bodies/Drawables/Objects/HyTexturedQuad2d.h"

// Constructs a 'BoundingVolume' panel
HyPanelInit::HyPanelInit(float fWidth, float fHeight) :
	m_eNodeType(HYTYPE_Entity),
	m_fWidth(fWidth),
	m_fHeight(fHeight),
	m_NodePath(),
	m_fStrokeSize(0.0f),
	m_PanelColor(HyColor::WidgetPanel),
	m_StrokeColor(HyColor::WidgetStroke),
	m_TertiaryColor(HyColor::WidgetTertiary)
{
}

// Constructs a 'BoundingVolume' panel with 0 width/height
HyPanelInit::HyPanelInit() :
	m_eNodeType(HYTYPE_Entity),
	m_fWidth(0.0f),
	m_fHeight(0.0f),
	m_NodePath(),
	m_fStrokeSize(0.0f),
	m_PanelColor(HyColor::WidgetPanel),
	m_StrokeColor(HyColor::WidgetStroke),
	m_TertiaryColor(HyColor::WidgetTertiary)
{
}

// Constructs a 'NodeItem' panel
HyPanelInit::HyPanelInit(HyType eNodeType, const HyNodePath &nodePath) :
	m_eNodeType(eNodeType),
	m_fWidth(0.0f),
	m_fHeight(0.0f),
	m_NodePath(nodePath),
	m_fStrokeSize(0.0f),
	m_PanelColor(HyColor::WidgetPanel),
	m_StrokeColor(HyColor::WidgetStroke),
	m_TertiaryColor(HyColor::WidgetTertiary)
{
	HyAssert(m_eNodeType != HYTYPE_Entity && m_eNodeType != HYTYPE_Primitive, "HyPanelInit::HyPanelInit(eNodeType, nodePath) 'NodeItem' panels cannot be of type 'Entity'");
}

// Constructs a 'NodeItem' panel with specified size
HyPanelInit::HyPanelInit(HyType eNodeType, const HyNodePath &nodePath, float fWidth, float fHeight) :
	m_eNodeType(eNodeType),
	m_fWidth(fWidth),
	m_fHeight(fHeight),
	m_NodePath(nodePath),
	m_fStrokeSize(0.0f),
	m_PanelColor(HyColor::WidgetPanel),
	m_StrokeColor(HyColor::WidgetStroke),
	m_TertiaryColor(HyColor::WidgetTertiary)
{
	HyAssert(m_eNodeType != HYTYPE_Entity && m_eNodeType != HYTYPE_Primitive, "HyPanelInit::HyPanelInit(eNodeType, nodePath, uint32 uiWidth, uint32 uiHeight) 'NodeItem' panels cannot be of type 'Entity'");
}

// Constructs an 'Primitive' panel.
HyPanelInit::HyPanelInit(float fWidth, float fHeight, float fStrokeSize) :
	m_eNodeType(HYTYPE_Primitive),
	m_fWidth(fWidth),
	m_fHeight(fHeight),
	m_NodePath(),
	m_fStrokeSize(fStrokeSize),
	m_PanelColor(HyColor::WidgetPanel),
	m_StrokeColor(HyColor::WidgetStroke),
	m_TertiaryColor(HyColor::WidgetTertiary)
{
}

// Constructs an 'Primitive' panel.
HyPanelInit::HyPanelInit(float fWidth, float fHeight, float fStrokeSize, HyColor panelColor, HyColor strokeColor, HyColor tertiaryColor) :
	m_eNodeType(HYTYPE_Primitive),
	m_fWidth(fWidth),
	m_fHeight(fHeight),
	m_NodePath(),
	m_fStrokeSize(fStrokeSize),
	m_PanelColor(panelColor),
	m_StrokeColor(strokeColor),
	m_TertiaryColor(tertiaryColor)
{ }

// Constructs an 'Primitive' panel using default widget sizing and colors.
HyPanelInit::HyPanelInit(HyWidgetType eWidgetDefaults) : 
	m_eNodeType(HYTYPE_Primitive),
	m_fWidth(0.0f),
	m_fHeight(0.0f),
	m_NodePath(),
	m_fStrokeSize(0.0f),
	m_PanelColor(HyColor::WidgetPanel),
	m_StrokeColor(HyColor::WidgetStroke),
	m_TertiaryColor(HyColor::WidgetTertiary)
{
	SetWidgetDefaultSizes(eWidgetDefaults);
}

// Constructs an 'Primitive' panel using default widget sizing.
HyPanelInit::HyPanelInit(HyWidgetType eWidgetDefaults, HyColor panelColor, HyColor strokeColor, HyColor tertiaryColor) :
	m_eNodeType(HYTYPE_Primitive),
	m_fWidth(0.0f),
	m_fHeight(0.0f),
	m_NodePath(),
	m_fStrokeSize(0.0f),
	m_PanelColor(panelColor),
	m_StrokeColor(strokeColor),
	m_TertiaryColor(tertiaryColor)
{
	SetWidgetDefaultSizes(eWidgetDefaults);
}

void HyPanelInit::SetWidgetDefaultSizes(HyWidgetType eWidgetDefaults)
{
	switch(eWidgetDefaults)
	{
	case HYWIDGET_Label:
	case HYWIDGET_RackMeter:
	case HYWIDGET_BarMeter:
		m_fWidth = 150.0f;
		m_fHeight = 25.0f;
		m_fStrokeSize = 1.0f;
		break;
	case HYWIDGET_Button:
		m_fWidth = 100.0f;
		m_fHeight = 25.0f;
		m_fStrokeSize = 1.0f;
		break;
	case HYWIDGET_CheckBox:
	case HYWIDGET_RadioButton:
		m_fWidth = 15.0f;
		m_fHeight = 15.0f;
		m_fStrokeSize = 1.0f;
		break;
	case HYWIDGET_Slider:
	case HYWIDGET_ComboBox:
		m_fWidth = 100.0f;
		m_fHeight = 25.0f;
		m_fStrokeSize = 1.0f;
		break;
	case HYWIDGET_TextField:
		m_fWidth = 150.0f;
		m_fHeight = 25.0f;
		m_fStrokeSize = 1.0f;
		break;
	case HYWIDGET_RichText:
		m_fWidth = 300.0f;
		m_fHeight = 200.0f;
		m_fStrokeSize = 1.0f;
		break;
	default:
		HyError("HyPanelInit::SetWidgetDefaultSizes() - Unhandled eWidgetDefaults: " << eWidgetDefaults);
		break;
	}
}

bool HyPanelInit::IsDefaultColors() const
{
	return (m_PanelColor == HyColor::WidgetPanel && m_StrokeColor == HyColor::WidgetStroke && m_TertiaryColor == HyColor::WidgetTertiary);
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
HyPanel::HyPanel(HyEntity2d *pParent) :
	m_pParent(pParent),
	m_eNodeType(HYTYPE_Unknown),
	m_Size(0.0f, 0.0f),
	m_pNode(nullptr),
	m_ptPosition(0.0f, 0.0f)
{
	HyAssert(m_pParent != nullptr, "HyPanel::HyPanel 'm_pParent' cannot be null");
}

HyPanel::HyPanel(const HyPanelInit &initRef, HyEntity2d *pParent) :
	m_pParent(pParent),
	m_eNodeType(HYTYPE_Unknown),
	m_Size(0.0f, 0.0f),
	m_pNode(nullptr),
	m_ptPosition(0.0f, 0.0f)
{
	HyAssert(m_pParent != nullptr, "HyPanel::HyPanel 'm_pParent' cannot be null");
	Setup(initRef);
}

HyPanel::~HyPanel()
{
	DeleteData();
}

void HyPanel::Setup(const HyPanelInit &initRef)
{
	DeleteData(); // Delete any previous data

	m_eNodeType = initRef.m_eNodeType;
	switch(m_eNodeType)
	{
	case HYTYPE_Entity: // 'BoundingVolume' panel (aka no visual panel)
		break;

	case HYTYPE_Sprite: // 'NodeItem' panel
		m_pNode = HY_NEW HySprite2d(initRef.m_NodePath, nullptr);
		m_pParent->ChildPrepend(*m_pNode);
		InitalizeSprite();
		m_pNode->pos.Set(m_ptPosition);
		break;
	case HYTYPE_Spine: // 'NodeItem' panel
		m_pNode = HY_NEW HySpine2d(initRef.m_NodePath, nullptr);
		m_pParent->ChildPrepend(*m_pNode);
		m_pNode->pos.Set(m_ptPosition);
		break;
	case HYTYPE_TexturedQuad: // 'NodeItem' panel
		m_pNode = HY_NEW HyTexturedQuad2d(initRef.m_NodePath, nullptr);
		m_pParent->ChildPrepend(*m_pNode);
		m_pNode->pos.Set(m_ptPosition);
		break;

	case HYTYPE_Primitive: { // 'Primitive' panel
		m_pNode = HY_NEW PrimMade(initRef, nullptr);
		m_pParent->ChildPrepend(*m_pNode);

		PrimMade *pPrimMade = static_cast<PrimMade *>(m_pNode);
		//// If a PrimPart's color's RGBA is _InternalUse, then reassign it to a default color
		//if(pPrimMade->m_PanelColor == HyColor::_InternalUse)
		//	pPrimMade->m_PanelColor = HyColor::WidgetPanel;
		//if(pPrimMade->m_StrokeColor == HyColor::_InternalUse)
		//	pPrimMade->m_StrokeColor = HyColor::WidgetStroke;
		//if(pPrimMade->m_TertiaryColor == HyColor::_InternalUse)
		//	pPrimMade->m_TertiaryColor = HyColor::WidgetTertiary;

		pPrimMade->SetLayerColor(PRIMLAYER_Body, pPrimMade->m_PanelColor);
		pPrimMade->SetLayerColor(PRIMLAYER_Frame, pPrimMade->m_StrokeColor);
		pPrimMade->SetLayerColor(PRIMLAYER_Highlight, pPrimMade->m_TertiaryColor);
		pPrimMade->pos.Set(m_ptPosition);
		SetState(HYPANELSTATE_Idle);
		break; }

	default:
		HyLogError("HyPanel::Setup() - Unhandled m_eNodeType: " << m_eNodeType);
		break;
	}

	SetSize(initRef.m_fWidth, initRef.m_fHeight);
}

float HyPanel::GetWidth(float fPercent /*= 1.0f*/) const
{
	return m_Size.x * fPercent;
	//switch(m_eNodeType)
	//{
	//case HYTYPE_Entity: // 'BoundingVolume' panel (aka no visual panel)
	//	return m_Size.x * fPercent;

	//case HYTYPE_Sprite: // 'NodeItem' panel
	//case HYTYPE_Spine: // 'NodeItem' panel
	//case HYTYPE_TexturedQuad: // 'NodeItem' panel
	//	if(m_pNode->GetType() == HYTYPE_Sprite)
	//		return static_cast<HySprite2d *>(m_pNode)->GetStateWidth(m_pNode->GetState(), fPercent);
	//	else
	//		return m_pNode->GetWidth(fPercent);

	//case HYTYPE_Primitive: // 'Primitive' panel
	//	if(m_PanelData.m_pPrimMade == nullptr || m_PanelData.m_pPrimMade->GetLayerType(PRIMLAYER_Body) == HYFIXTURE_Nothing)
	//		return 0.0f;
	//	return m_PanelData.m_pPrimMade->GetWidth(fPercent);

	//default:
	//	HyLogError("HyPanel::GetWidth() - Unhandled m_eNodeType: " << m_eNodeType);
	//	break;
	//}

	//return 0.0f;
}

float HyPanel::GetHeight(float fPercent /*= 1.0f*/) const
{
	return m_Size.y * fPercent;
	//switch(m_eNodeType)
	//{
	//case HYTYPE_Entity: // 'BoundingVolume' panel (aka no visual panel)
	//	return m_Size.y * fPercent;

	//case HYTYPE_Sprite: // 'NodeItem' panel
	//case HYTYPE_Spine: // 'NodeItem' panel
	//case HYTYPE_TexturedQuad: // 'NodeItem' panel
	//	if(m_pNode->GetType() == HYTYPE_Sprite)
	//		return static_cast<HySprite2d *>(m_pNode)->GetStateHeight(m_pNode->GetState(), fPercent);
	//	else
	//		return m_pNode->GetHeight(fPercent);

	//case HYTYPE_Primitive: // 'Primitive' panel
	//	if(m_PanelData.m_pPrimMade == nullptr || m_PanelData.m_pPrimMade->GetLayerType(PRIMLAYER_Body) == HYFIXTURE_Nothing)
	//		return 0.0f;
	//	return m_PanelData.m_pPrimMade->GetHeight(fPercent);

	//default:
	//	HyLogError("HyPanel::GetHeight() - Unhandled m_eNodeType: " << m_eNodeType);
	//	break;
	//}
	//
	//return 0.0f;
}

glm::vec2 HyPanel::GetSize() const
{
	return glm::vec2(GetWidth(), GetHeight());
}

void HyPanel::SetSize(float fWidth, float fHeight)
{
	switch(m_eNodeType)
	{
	case HYTYPE_Entity: // 'BoundingVolume' panel (aka no visual panel)
		HySetVec(m_Size, fWidth, fHeight);
		break;

	case HYTYPE_Sprite: // 'NodeItem' panel
	case HYTYPE_Spine: // 'NodeItem' panel
	case HYTYPE_TexturedQuad: { // 'NodeItem' panel
		m_pNode->scale.SetAll(1.0f);


		glm::vec2 vDefaultSize(0.0f, 0.0f);
		if(m_pNode->GetType() == HYTYPE_Sprite)
		{
			vDefaultSize.x = static_cast<HySprite2d *>(m_pNode)->GetStateWidth(m_pNode->GetState(), 1.0f);
			vDefaultSize.y = static_cast<HySprite2d *>(m_pNode)->GetStateHeight(m_pNode->GetState(), 1.0f);
		}
		else
		{
			vDefaultSize.x = m_pNode->GetWidth(1.0f);
			vDefaultSize.y = m_pNode->GetHeight(1.0f);
		}
	
		if(fWidth == 0.0f)
			fWidth = vDefaultSize.x;
		if(fHeight == 0.0f)
			fHeight = vDefaultSize.y;
		HySetVec(m_Size, fWidth, fHeight);

		if(vDefaultSize.x != 0.0f && vDefaultSize.y != 0.0f)
		{
			if(true)//bKeepProportions)
			{
				float fScale = std::min(fWidth / vDefaultSize.x, fHeight / vDefaultSize.y);
				m_pNode->scale.SetAll(fScale);
			}
			else
				m_pNode->scale.Set(fWidth / vDefaultSize.x, fHeight / vDefaultSize.y);
		}

		if(m_eNodeType == HYTYPE_Sprite)
			InitalizeSprite();
		break; }

	case HYTYPE_Primitive: // 'Primitive' panel
		HySetVec(m_Size, fWidth, fHeight);
		ConstructPrimitives();
		break;

	default:
		HyLogError("HyPanel::SetSize() - Unhandled m_eNodeType: " << m_eNodeType);
		break;
	}
}

bool HyPanel::SetState(uint32 uiWidgetState)
{
	if(IsItemForPanel())
		return m_pNode->SetState(uiWidgetState);
	else if(IsPrimForPanel())
	{
		PrimMade *pPrimMade = static_cast<PrimMade *>(m_pNode);
		switch(static_cast<HyPanelState>(uiWidgetState))
		{
		case HYPANELSTATE_Idle:
			pPrimMade->SetLayerColor(PRIMLAYER_Body, pPrimMade->m_PanelColor);
			pPrimMade->SetLayerColor(PRIMLAYER_Frame, pPrimMade->m_StrokeColor);
			pPrimMade->SetLayerVisible(PRIMLAYER_Highlight, false);
			break;
		case HYPANELSTATE_Down:
			pPrimMade->SetLayerColor(PRIMLAYER_Body, pPrimMade->m_PanelColor.Darken());
			pPrimMade->SetLayerColor(PRIMLAYER_Frame, pPrimMade->m_StrokeColor);
			pPrimMade->SetLayerVisible(PRIMLAYER_Highlight, false);
			break;
		case HYPANELSTATE_Hover:
			pPrimMade->SetLayerColor(PRIMLAYER_Body, pPrimMade->m_PanelColor.Lighten());
			pPrimMade->SetLayerColor(PRIMLAYER_Frame, pPrimMade->m_StrokeColor);
			pPrimMade->SetLayerVisible(PRIMLAYER_Highlight, false);
			break;
		case HYPANELSTATE_Highlighted:
			pPrimMade->SetLayerColor(PRIMLAYER_Body, pPrimMade->m_PanelColor);
			pPrimMade->SetLayerColor(PRIMLAYER_Frame, pPrimMade->m_StrokeColor.Lighten());
			pPrimMade->SetLayerVisible(PRIMLAYER_Highlight, true);
			break;
		case HYPANELSTATE_HighlightedDown:
			pPrimMade->SetLayerColor(PRIMLAYER_Body, pPrimMade->m_PanelColor.Darken());
			pPrimMade->SetLayerColor(PRIMLAYER_Frame, pPrimMade->m_StrokeColor.Lighten());
			pPrimMade->SetLayerVisible(PRIMLAYER_Highlight, true);
			break;
		case HYPANELSTATE_HighlightedHover:
			pPrimMade->SetLayerColor(PRIMLAYER_Body, pPrimMade->m_PanelColor.Lighten());
			pPrimMade->SetLayerColor(PRIMLAYER_Frame, pPrimMade->m_StrokeColor.Lighten());
			pPrimMade->SetLayerVisible(PRIMLAYER_Highlight, true);
			break;

		default:
			HyError("HyPanel::SetState() - Unknown widget state enum: " << uiWidgetState);
			return false;
		}

		return true;
	}

	return false;
}

uint32 HyPanel::GetNumStates()
{
	if(IsItemForPanel())
		return m_pNode->GetNumStates();
	else if(IsPrimForPanel())
		return HYNUM_PANELSTATES;

	return 0;
}

glm::vec2 HyPanel::GetPosition() const
{
	IHyBody2d *pPanelNode = GetPanelNode();
	if(pPanelNode)
		return pPanelNode->pos.Get();

	return m_ptPosition;
}

void HyPanel::SetPosition(float fX, float fY)
{
	IHyBody2d *pPanelNode = GetPanelNode();
	if(pPanelNode)
		pPanelNode->pos.Set(fX, fY);
	
	HySetVec(m_ptPosition, fX, fY);
}

bool HyPanel::IsVisible() const
{
	IHyBody2d *pPanelNode = GetPanelNode();
	if(pPanelNode)
		return pPanelNode->IsVisible();

	return false;
}

void HyPanel::SetVisible(bool bVisible)
{
	IHyBody2d *pPanelNode = GetPanelNode();
	if(pPanelNode)
		return pPanelNode->SetVisible(bVisible);
}

HyAnimVec1 *HyPanel::Alpha()
{
	IHyBody2d *pPanelNode = GetPanelNode();
	if(pPanelNode)
		return &pPanelNode->alpha;

	return nullptr;
}

bool HyPanel::IsNull() const
{
	return m_eNodeType == HYTYPE_Unknown;
}

bool HyPanel::IsBvForPanel() const
{
	return m_eNodeType == HYTYPE_Entity;
}

bool HyPanel::IsItemForPanel() const
{
	return m_eNodeType != HYTYPE_Entity && m_eNodeType != HYTYPE_Primitive && m_eNodeType != HYTYPE_Unknown;
}

bool HyPanel::IsPrimForPanel() const
{
	return m_eNodeType == HYTYPE_Primitive;
}

uint32 HyPanel::GetFrameStrokeSize() const
{
	if(IsPrimForPanel())
		return static_cast<PrimMade *>(m_pNode)->m_fStrokeSize;
	else
		return 0;
}

HyColor HyPanel::GetPanelColor() const
{
	if(IsPrimForPanel())
		return static_cast<PrimMade *>(m_pNode)->m_PanelColor;
	else
		return HyColor::WidgetPanel;
}

HyColor HyPanel::GetStrokeColor() const
{
	if(IsPrimForPanel())
		return static_cast<PrimMade *>(m_pNode)->m_StrokeColor;
	else
		return HyColor::WidgetStroke;
}

HyColor HyPanel::GetTertiaryColor() const
{
	if(IsPrimForPanel())
		return static_cast<PrimMade *>(m_pNode)->m_TertiaryColor;
	else
		return HyColor::WidgetTertiary;
}

bool HyPanel::SetPrimColors(HyColor panelColor, HyColor strokeColor, HyColor tertiaryColor)
{
	if(IsPrimForPanel())
	{
		PrimMade *pPrimMade = static_cast<PrimMade *>(m_pNode);
		pPrimMade->m_PanelColor = panelColor;
		pPrimMade->m_StrokeColor = strokeColor;
		pPrimMade->m_TertiaryColor = tertiaryColor;
		pPrimMade->SetLayerColor(PRIMLAYER_Body, pPrimMade->m_PanelColor);
		pPrimMade->SetLayerColor(PRIMLAYER_Frame, pPrimMade->m_StrokeColor);
		pPrimMade->SetLayerColor(PRIMLAYER_Highlight, pPrimMade->m_TertiaryColor);

		return true;
	}

	return false;
}

IHyBody2d *HyPanel::GetPanelNode() const
{
	switch(m_eNodeType)
	{
	case HYTYPE_Entity:			// 'BoundingVolume' panel (aka no visual panel)
		break;

	case HYTYPE_Sprite:			// 'NodeItem' panel
	case HYTYPE_Spine:			// 'NodeItem' panel
	case HYTYPE_TexturedQuad:	// 'NodeItem' panel
	case HYTYPE_Primitive:		// 'Primitive' panel
		return m_pNode;

	default:
		HyLogError("HyPanel::GetPanelNode() - Unhandled m_eNodeType: " << m_eNodeType);
		break;
	}

	return nullptr;
}

HyPanelInit HyPanel::ClonePanelInit() const
{
	HyPanelInit init = {};
	if(m_eNodeType == HYTYPE_Entity)
		init.m_eNodeType = HYTYPE_Entity;
	else if(IsItemForPanel())
	{
		init.m_eNodeType = m_pNode->GetType();
		init.m_NodePath = m_pNode->GetPath();
	}
	else if(IsPrimForPanel())
	{
		PrimMade *pPrimMade = static_cast<PrimMade *>(m_pNode);

		init.m_eNodeType = HYTYPE_Primitive;
		init.m_fStrokeSize = pPrimMade->m_fStrokeSize;
		init.m_PanelColor = pPrimMade->m_PanelColor;
		init.m_StrokeColor = pPrimMade->m_StrokeColor;
		init.m_TertiaryColor = pPrimMade->m_TertiaryColor;
	}

	glm::vec2 vSize = GetSize();
	init.m_fWidth = vSize.x;
	init.m_fHeight = vSize.y;

	return init;
}

#ifdef HY_PLATFORM_GUI
void HyPanel::GuiOverridePanelNodeData(HyType eNodeType, HyJsonObj itemDataObj, bool bUseGuiOverrideName, HyEntity2d *pParent)
{	
	if(eNodeType == HYTYPE_Sprite)
	{
		DeleteData();
		m_pNode = HY_NEW HySprite2d("", HY_GUI_DATAOVERRIDE, pParent);
		static_cast<HySprite2d *>(m_pNode)->GuiOverrideData<HySpriteData>(itemDataObj, bUseGuiOverrideName);
		m_pNode->Load();
		m_eNodeType = eNodeType;
		InitalizeSprite();
	}
	else if(eNodeType == HYTYPE_Spine)
	{
		DeleteData();
		m_pNode = HY_NEW HySpine2d("", HY_GUI_DATAOVERRIDE, pParent);
		static_cast<HySpine2d *>(m_pNode)->GuiOverrideData<HySpineData>(itemDataObj, bUseGuiOverrideName);
		m_pNode->Load();
		m_eNodeType = eNodeType;
	}
	else
		HyLogError("HyPanel::GuiOverrideNodeData() - unsupported type: " << eNodeType);
}
#endif

void HyPanel::InitalizeSprite()
{
	if(IsItemForPanel() == false || m_pNode == nullptr || m_pNode->GetType() != HYTYPE_Sprite)
	{
		HyLogError("HyPanel::InitalizeSprite() - Panel is not a 'NodeItem' panel with a Sprite node");
		return;
	}
	
	static_cast<HySprite2d *>(m_pNode)->SetAllBoundsIncludeAlphaCrop(true);

	if(m_pNode->IsLoadDataValid() == false)
		return;

	glm::ivec2 vStateOffset = static_cast<HySprite2d *>(m_pNode)->GetStateOffset(m_pNode->GetState());
	m_pNode->pos.Set((GetWidth(0.5f) + vStateOffset.x) * m_pNode->scale.X(), (GetHeight(0.5f) + vStateOffset.y) * m_pNode->scale.Y());
}

void HyPanel::ConstructPrimitives()
{
	PrimMade *pPrimMade = static_cast<PrimMade *>(m_pNode);
	float fWidth = m_Size.x;
	float fHeight = m_Size.y;

	if(fWidth <= 0.0f || fHeight <= 0.0f)
	{
		pPrimMade->SetAsNothing(PRIMLAYER_Frame);
		pPrimMade->SetAsNothing(PRIMLAYER_Body);
		pPrimMade->SetAsNothing(PRIMLAYER_Highlight);
		return;
	}

	if(pPrimMade->m_fStrokeSize > 0.0f)
		pPrimMade->SetAsBox(PRIMLAYER_Frame, fWidth, fHeight, 0.0f);
	else
		pPrimMade->SetAsNothing(PRIMLAYER_Frame);
	
	float fHighlightThickness = std::max(1.0f, pPrimMade->m_fStrokeSize * 0.25f);
	HyRect frameRect(fWidth - (pPrimMade->m_fStrokeSize * 2.0f),
					 fHeight - (pPrimMade->m_fStrokeSize * 2.0f));
	pPrimMade->SetAsBox(PRIMLAYER_Highlight, frameRect, fHighlightThickness);
		

	HyRect bodyRect(fWidth - (pPrimMade->m_fStrokeSize * 2.0f),
					fHeight - (pPrimMade->m_fStrokeSize * 2.0f));
	pPrimMade->SetAsBox(PRIMLAYER_Body, bodyRect, 0.0f);
}

void HyPanel::DeleteData()
{
	switch(m_eNodeType)
	{
	case HYTYPE_Unknown:
		break;

	case HYTYPE_Entity:
		break;

	case HYTYPE_Sprite: // 'NodeItem' panel
	case HYTYPE_Spine: // 'NodeItem' panel
	case HYTYPE_TexturedQuad: // 'NodeItem' panel
	case HYTYPE_Primitive: // 'Primitive' panel
		delete m_pNode;
		m_pNode = nullptr;
		break;

	default:
		HyLogError("HyPanel::Setup() - Invalid HyType for HyBody: " << m_eNodeType);
		break;
	}

	m_eNodeType = HYTYPE_Unknown;
	m_Size.x = m_Size.y = 0.0f;
}
