/**************************************************************************
*	HyPanel.h
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#ifndef HyPanel_h__
#define HyPanel_h__

#include "Afx/HyStdAfx.h"
#include "Gui/IHyGuiBase.h"
#include "Assets/Nodes/HyNodePath.h"
#include "Scene/Nodes/Loadables/Bodies/Objects/HyEntity2d.h"
#include "Scene/Nodes/Loadables/Bodies/IHyBody2d.h"
#include "Scene/Nodes/Loadables/Bodies/Drawables/Objects/HyPrimitive2d.h"
#include "Utilities/HyJson.h"

struct HyTextInit
{
	HyNodePath					m_NodePath;
	HyMargins<float>			m_Margins;

	HyTextInit() : m_NodePath(HyNodePath()), m_Margins(0.0f, 0.0f, 0.0f, 0.0f)
	{ }
	HyTextInit(const HyNodePath &textNodePath) : m_NodePath(textNodePath), m_Margins(0.0f, 0.0f, 0.0f, 0.0f)
	{ }
	HyTextInit(const HyNodePath &textNodePath, const HyMargins<float> &textMargins) : m_NodePath(textNodePath), m_Margins(textMargins)
	{ }
};

struct HyPanelInit
{
	HyType						m_eNodeType;

	float						m_fWidth;
	float						m_fHeight;

	HyNodePath					m_NodePath;

	float						m_fStrokeSize;
	HyColor						m_PanelColor;
	HyColor						m_StrokeColor;
	HyColor						m_TertiaryColor;

	// Constructs a 'Bounding Volume' panel. A bounding volume is not visible, but the widget will use it to size itself or it's ignored if either width/height is 0
	HyPanelInit(float fWidth, float fHeight);
	HyPanelInit(); // Constructs a 'BoundingVolume' panel with 0 width/height (autosize)

	// Constructs a 'Prefab' panel
	HyPanelInit(HyType eNodeType, const HyNodePath &nodePath);
	HyPanelInit(HyType eNodeType, const HyNodePath &nodePath, float fWidth, float fHeight); // Constructs a 'Prefab' panel and override its size

	// Constructs a 'Primitive' panel. Not specifying color will be set it to a default color determined by the widget
	// Passing '0' for width/height will try to auto-size those dimensions if applicable
	HyPanelInit(float fWidth, float fHeight, float fStrokeSize);
	HyPanelInit(float fWidth, float fHeight, float fStrokeSize, HyColor panelColor, HyColor strokeColor, HyColor tertiaryColor);
	HyPanelInit(HyWidgetType eWidgetDefaults);
	HyPanelInit(HyWidgetType eWidgetDefaults, HyColor panelColor, HyColor strokeColor, HyColor tertiaryColor);

	void SetWidgetDefaultSizes(HyWidgetType eWidgetDefaults);
	bool IsDefaultColors() const;
};

// A flexible visual representation of single panel that can be composed with node items or programmatically
class HyPanel
{
	IHyGuiBase *				m_pParent;
	HyType						m_eNodeType;

	glm::vec2					m_Size;

	class PrimMade : public HyPrimitive2d
	{
	public:
		float					m_fStrokeSize;
		
		HyColor					m_PanelColor;
		HyColor					m_StrokeColor;
		HyColor					m_TertiaryColor;

		PrimMade(const HyPanelInit &initRef, HyEntity2d *pParent) :
			HyPrimitive2d(pParent),
			m_fStrokeSize(initRef.m_fStrokeSize),
			m_PanelColor(initRef.m_PanelColor),
			m_StrokeColor(initRef.m_StrokeColor),
			m_TertiaryColor(initRef.m_TertiaryColor)
		{ }
	};
	IHyBody2d *					m_pNode;
	glm::vec2					m_ptPosition;

public:
	HyPanel(IHyGuiBase *pParent);
	HyPanel(const HyPanelInit &initRef, IHyGuiBase *pParent);
	HyPanel(const HyPanel &copyRef, IHyGuiBase *pParent);
	HyPanel(HyPanel &&donor) noexcept = delete;
	~HyPanel();

	HyPanel &operator=(const HyPanel &rhs);
	HyPanel &operator=(HyPanel &&donor) noexcept = delete;

	bool IsNull() const;
	bool IsBvForPanel() const;
	bool IsPrefabForPanel() const;
	bool IsPrimForPanel() const;

	void Setup(const HyPanelInit &initRef);

	float GetWidth(float fPercent = 1.0f) const;
	float GetHeight(float fPercent = 1.0f) const;
	glm::vec2 GetSize() const;
	void SetSize(float fWidth, float fHeight);

	bool SetState(uint32 uiWidgetState);
	uint32 GetNumStates();

	glm::vec2 GetPosition() const;
	void SetPosition(float fX, float fY);
	bool IsVisible() const;
	void SetVisible(bool bVisible);
	HyAnimVec1 *Alpha();
	
	uint32 GetFrameStrokeSize() const;
	HyColor GetPanelColor() const;
	HyColor GetStrokeColor() const;
	HyColor GetTertiaryColor() const;
	bool SetPrimColors(HyColor panelColor, HyColor strokeColor, HyColor tertiaryColor);

	IHyBody2d *GetPanelNode() const;
	HyPanelInit ClonePanelInit() const; // Uses currently set properties of this panel to create an equivalent HyPanelInit struct

#ifdef HY_PLATFORM_GUI
	void GuiOverridePanelNodeData(HyType eNodeType, HyJsonObj itemDataObj, bool bUseGuiOverrideName, HyEntity2d *pParent);
#endif

	enum PrimLayer
	{
		PRIMLAYER_Frame = 0,
		PRIMLAYER_Body,
		PRIMLAYER_Highlight,

		PRIMLAYER_EXTRA_START,
	};

private:
	void InitalizeSprite();
	void ConstructPrimitives();
	void DeleteData();
};

#endif /* HyPanel_h__ */
