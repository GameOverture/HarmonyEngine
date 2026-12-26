/**************************************************************************
*	HyGui.cpp
*
*	Harmony Engine
*	Copyright (c) 2021 Jason Knobler
*
*	MIT License:
*	https://github.com/OvertureGames/HarmonyEngine/blob/main/Engine/LICENSE
*************************************************************************/
#include "Afx/HyStdAfx.h"
#include "Gui/HyGui.h"
#include "HyEngine.h"

HyGui *HyGui::sm_pCurModalGui = nullptr;
std::vector<HyGui *> HyGui::sm_pGuiList;
HySpacerHandle HyGui::sm_hSpacerHandleCounter = 1;
HyLayoutHandle HyGui::sm_hLayoutHandleCounter = 1;

HyGui::HyGui(HyOrientation eRootLayoutDirection, const HyPanelInit &initRef, HyEntity2d *pParent /*= nullptr*/) :
	IHyGuiBase(pParent),
	m_bInputAllowed(true),
	m_iDefaultWidgetSpacing(HY_GUI_DEFAULT_WIDGET_SPACING),
	panel(initRef, this),
	m_RootLayout(eRootLayoutDirection, HY_GUI_DEFAULT_WIDGET_SPACING, this),
	m_eContainerState(CONTAINERSTATE_Shown),
	m_fElapsedTime(0.0f),
	m_bUseVertBar(false),
	m_bUseHorzBar(false),
	m_VertBar(HYORIENT_Vertical, 20, this),
	m_HorzBar(HYORIENT_Horizontal, 20, this)
{
	sm_pGuiList.push_back(this);

	SetSizePolicy(HYSIZEPOLICY_Flexible, HYSIZEPOLICY_Flexible, false);
	m_RootLayout.SetAsRootLayout(true);

	m_RootBtnGrp.SetAsAutoExclusive();

	// Scroll bars
	//SetScrollBarColor(initRef.m_PanelColor);
	EnableScrollBars(m_bUseVertBar, m_bUseHorzBar);
}

HyGui::HyGui(const HyGui &copyRef) :
	IHyGuiBase(copyRef),
	m_bInputAllowed(copyRef.m_bInputAllowed),
	m_iDefaultWidgetSpacing(copyRef.m_iDefaultWidgetSpacing),
	panel(copyRef.panel, this),
	m_RootLayout(copyRef.GetLayoutOrientation(), copyRef.GetLayoutWidgetSpacing(), this),
	m_eContainerState(copyRef.m_eContainerState),
	m_fElapsedTime(copyRef.m_fElapsedTime),
	m_bUseVertBar(copyRef.m_bUseVertBar),
	m_bUseHorzBar(copyRef.m_bUseHorzBar),
	m_VertBar(copyRef.m_VertBar),
	m_HorzBar(copyRef.m_HorzBar)
{
	ChildAppend(m_VertBar);
	ChildAppend(m_HorzBar);

	// TODO:
	// 
	// Mimic copyRef's layout and spacer hierarchy by using class API: InsertLayout() and InsertSpacer()
	// First look through copyRef.m_RootLayout and count how many
	//for(auto iter : copyRef.m_SubLayoutMap)
	//{
	//	
	//}
}

/*virtual*/ HyGui::~HyGui()
{
	ClearItems();

	for(auto it = sm_pGuiList.begin(); it != sm_pGuiList.end(); ++it)
	{
		if((*it) == this)
		{
			sm_pGuiList.erase(it);
			break;
		}
	}
}

/*static*/ bool HyGui::IsModalActive()
{
	return sm_pCurModalGui != nullptr;
}

bool HyGui::Show(bool bInstant /*= false*/)
{
	if(IsShown() || IsTransition())
		return false;

	if(bInstant)
	{
		m_eContainerState = CONTAINERSTATE_Shown;
		m_fElapsedTime = 0.0f;

		OnShown();
	}
	else
	{
		m_eContainerState = CONTAINERSTATE_Showing;
		m_fElapsedTime = OnBeginShow();
	}

	return true;
}

bool HyGui::Hide(bool bInstant /*= false*/)
{
	if(IsShown() == false || IsTransition())
		return false;

	if(bInstant)
	{
		m_eContainerState = CONTAINERSTATE_Hidden;
		m_fElapsedTime = 0.0f;

		OnHidden();
	}
	else
	{
		m_eContainerState = CONTAINERSTATE_Hiding;
		m_fElapsedTime = OnBeginHide();
	}

	return true;
}

bool HyGui::IsTransition()
{
	return m_eContainerState == CONTAINERSTATE_Showing || m_eContainerState == CONTAINERSTATE_Hiding;
}

bool HyGui::IsShown()
{
	return m_eContainerState == CONTAINERSTATE_Shown || m_eContainerState == CONTAINERSTATE_Showing;
}

void HyGui::SetAsModal()
{
	if(sm_pCurModalGui == this)
		return;

	for(uint32 i = 0; i < static_cast<uint32>(sm_pGuiList.size()); ++i)
	{
		IHyWidget *pFocusedWidget = sm_pGuiList[i]->GetFocusedWidget();
		if(sm_pGuiList[i] == this || sm_pGuiList[i]->m_bInputAllowed == false || pFocusedWidget == nullptr)
			continue;
		else
			pFocusedWidget->RelinquishKeyboardFocus();
	}

	sm_pCurModalGui = this;
}

/*static*/ void HyGui::RelinquishModal()
{
	for(uint32 i = 0; i < static_cast<uint32>(sm_pGuiList.size()); ++i)
	{
		IHyWidget *pFocusedWidget = sm_pGuiList[i]->GetFocusedWidget();
		if(sm_pGuiList[i] == sm_pCurModalGui || sm_pGuiList[i]->m_bInputAllowed == false || pFocusedWidget == nullptr)
			continue;
		else
			pFocusedWidget->TakeKeyboardFocus();
	}

	sm_pCurModalGui = nullptr;
}

bool HyGui::IsInputAllowed() const
{
	return m_bInputAllowed && (sm_pCurModalGui == nullptr || sm_pCurModalGui == this);
}

void HyGui::SetInputAllowed(bool bEnable)
{
	if(m_bInputAllowed == bEnable)
		return;

	m_bInputAllowed = bEnable;
	IHyWidget *pFocusedWidget = GetFocusedWidget();
	if(pFocusedWidget && (sm_pCurModalGui == nullptr || sm_pCurModalGui == this))
	{
		if(m_bInputAllowed)
			pFocusedWidget->TakeKeyboardFocus();
		else
			pFocusedWidget->RelinquishKeyboardFocus();
	}
}

IHyWidget *HyGui::GetFocusedWidget()
{
	auto widgetList = AssembleWidgetList();
	for(uint32 i = 0; i < static_cast<uint32>(widgetList.size()); ++i)
	{
		if(widgetList[i]->IsKeyboardFocus())
			return widgetList[i];
	}

	return nullptr;
}

IHyWidget *HyGui::FocusNextWidget(bool bForwardDirection)
{
	auto widgetList = AssembleWidgetList();
	IHyWidget *pOldFocusedWidget = nullptr;
	IHyWidget *pNewFocusedWidget = nullptr;

	std::function<void(IHyWidget *)> fpSortedFind = [&](IHyWidget *pWidget) -> void
	{
		if(pWidget == nullptr || (pOldFocusedWidget && pNewFocusedWidget))
			return;
		if(pOldFocusedWidget == nullptr)
		{
			if(pWidget->IsKeyboardFocus())
				pOldFocusedWidget = pWidget;
		}
		else
		{
			if(pWidget->IsKeyboardFocusAllowed())
			{
				pNewFocusedWidget = pWidget;
				return;
			}
		}
	};
	if(bForwardDirection)
		std::for_each(widgetList.begin(), widgetList.end(), fpSortedFind);
	else
		std::for_each(widgetList.rbegin(), widgetList.rend(), fpSortedFind);

	std::function<void(IHyWidget *)> fpSecondPass = [&](IHyWidget *pWidget) -> void
	{
		if(pWidget == nullptr || pNewFocusedWidget)
			return;
		if(pNewFocusedWidget == nullptr)
		{
			for(uint32 i = 0; i < static_cast<uint32>(widgetList.size()); ++i)
			{
				if(widgetList[i]->IsKeyboardFocusAllowed())
				{
					pNewFocusedWidget = widgetList[i];
					break;
				}
			}
		}
	};
	if(bForwardDirection)
		std::for_each(widgetList.begin(), widgetList.end(), fpSecondPass);
	else
		std::for_each(widgetList.rbegin(), widgetList.rend(), fpSecondPass);

	if(pOldFocusedWidget && pNewFocusedWidget)
	{
		pOldFocusedWidget->RelinquishKeyboardFocus();
		pNewFocusedWidget->TakeKeyboardFocus();
	}

	return pNewFocusedWidget;
}

glm::vec2 HyGui::GetWidgetPos(IHyWidget &widgetRef)
{
	glm::vec2 vPos = widgetRef.pos.Get();

	for(auto iter = m_SubLayoutMap.begin(); iter != m_SubLayoutMap.end(); ++iter)
	{
		if(iter->second->ChildExists(widgetRef))
		{
			HyEntity2d *pCurLayout = iter->second;
			
			// Add together each "parent" layout
			// Propagate upward if this is nested in another layout
			while(pCurLayout && (pCurLayout->GetInternalFlags() & NODETYPE_IsGuiLayout) != 0)
			{
				vPos += pCurLayout->pos.Get();
				pCurLayout = pCurLayout->ParentGet();
			}
			break;
		}
	}
	
	return vPos;
}

bool HyGui::InsertWidget(IHyWidget &widgetRef, HyLayoutHandle hInsertInto /*= HY_UNUSED_HANDLE*/)
{
	bool bSuccess = false;
	if(hInsertInto == HY_UNUSED_HANDLE)
	{
		m_RootLayout.AppendItem(widgetRef);
		bSuccess = true;
	}
	else if(m_SubLayoutMap.find(hInsertInto) != m_SubLayoutMap.end())
	{
		m_SubLayoutMap[hInsertInto]->AppendItem(widgetRef);
		bSuccess = true;
	}

	if(bSuccess && widgetRef.IsButton() && static_cast<HyButton &>(widgetRef).GetButtonGroup() == nullptr)
		m_RootBtnGrp.AddButton(static_cast<HyButton &>(widgetRef));
	
	return bSuccess;
}

bool HyGui::RemoveWidget(IHyWidget &widgetRef)
{
	for(uint32 i = 0; i < m_RootLayout.ChildCount(); ++i)
	{
		if(m_RootLayout.ChildGet(i) == &widgetRef)
		{
			m_RootLayout.RemoveItem(widgetRef);
			return true;
		}
	}
	
	for(auto iter = m_SubLayoutMap.begin(); iter != m_SubLayoutMap.end(); ++iter)
	{
		for(uint32 i = 0; i < iter->second->ChildCount(); ++i)
		{
			if(iter->second->ChildGet(i) == &widgetRef)
			{
				m_RootLayout.RemoveItem(widgetRef);
				return true;
			}
		}
	}

	return false;
}

HySpacerHandle HyGui::InsertSpacer(HySizePolicy eSizePolicy /*= HYSIZEPOLICY_PriorityExpand*/, uint32 uiSizeHint /*= 0*/, HyLayoutHandle hInsertInto /*= HY_UNUSED_HANDLE*/)
{
	HySpacerHandle hNewSpacerHandle = HY_UNUSED_HANDLE;

	if(hInsertInto == HY_UNUSED_HANDLE)
	{
		hNewSpacerHandle = sm_hSpacerHandleCounter++;
		m_SubSpacerMap.insert(std::pair<HySpacerHandle, HySpacer *>(hNewSpacerHandle, HY_NEW HySpacer(m_RootLayout.GetLayoutType())));

		m_RootLayout.AppendItem(*m_SubSpacerMap[hNewSpacerHandle]);
		m_SubSpacerMap[hNewSpacerHandle]->Setup(eSizePolicy, uiSizeHint);
	}
	else if(m_SubLayoutMap.find(hInsertInto) != m_SubLayoutMap.end())
	{
		hNewSpacerHandle = sm_hSpacerHandleCounter++;
		m_SubSpacerMap.insert(std::pair<HySpacerHandle, HySpacer *>(hNewSpacerHandle, HY_NEW HySpacer(m_SubLayoutMap[hInsertInto]->GetLayoutType())));

		m_SubLayoutMap[hInsertInto]->AppendItem(*m_SubSpacerMap[hNewSpacerHandle]);
		m_SubSpacerMap[hNewSpacerHandle]->Setup(eSizePolicy, uiSizeHint);
	}

	SetSizeDirty();
	return hNewSpacerHandle;
}

HySpacerHandle HyGui::InsertSpacer(HyLayoutHandle hInsertInto)
{
	return InsertSpacer(HYSIZEPOLICY_PriorityExpand, 0, hInsertInto);
}

uint32 HyGui::GetSpacerSize(HySpacerHandle hSpacer)
{
	if(m_SubSpacerMap.find(hSpacer) != m_SubSpacerMap.end())
		return static_cast<uint32>(m_SubSpacerMap.at(hSpacer)->GetActualSize());

	return 0;
}

bool HyGui::SetSpacerSize(HySpacerHandle hSpacer, uint32 uiSizeHint)
{
	if(m_SubSpacerMap.find(hSpacer) != m_SubSpacerMap.end())
	{
		m_SubSpacerMap[hSpacer]->SetSize(uiSizeHint);
		SetSizeDirty();
		return true;
	}
	return false;
}

HySizePolicy HyGui::GetSpacerSizePolicy(HySpacerHandle hSpacer)
{
	if(m_SubSpacerMap.find(hSpacer) != m_SubSpacerMap.end())
	{
		HyOrientation eOrien = m_SubSpacerMap[hSpacer]->GetOrientation();
		return m_SubSpacerMap[hSpacer]->GetSizePolicy(eOrien);
	}

	return HYSIZEPOLICY_Unknown;
}

bool HyGui::SetSpacerSizePolicy(HySpacerHandle hSpacer, HySizePolicy eSizePolicy)
{
	if(m_SubSpacerMap.find(hSpacer) != m_SubSpacerMap.end())
	{
		if(m_SubSpacerMap[hSpacer]->GetOrientation() == HYORIENT_Horizontal)
			m_SubSpacerMap[hSpacer]->SetSizePolicy(eSizePolicy, HYSIZEPOLICY_Fixed, false);
		else
			m_SubSpacerMap[hSpacer]->SetSizePolicy(HYSIZEPOLICY_Fixed, eSizePolicy, false);

		SetSizeDirty();
		return true;
	}
	return false;
}

bool HyGui::RemoveSpacer(HySpacerHandle hSpacer)
{
	if(m_SubSpacerMap.find(hSpacer) != m_SubSpacerMap.end())
	{
		if(RemoveWidget(*m_SubSpacerMap[hSpacer]))
		{
			delete m_SubSpacerMap[hSpacer];
			m_SubSpacerMap.erase(hSpacer);
			SetSizeDirty();
			return true;
		}
	}
	return false;
}

HyLayoutHandle HyGui::InsertLayout(HyOrientation eNewLayoutType, HyLayoutHandle hInsertInto /*= HY_UNUSED_HANDLE*/)
{
	HyLayoutHandle hNewLayoutHandle = HY_UNUSED_HANDLE;

	if(hInsertInto == HY_UNUSED_HANDLE)
	{
		hNewLayoutHandle = sm_hLayoutHandleCounter++;
		m_SubLayoutMap.insert(std::pair<HyLayoutHandle, HyLayout *>(hNewLayoutHandle, HY_NEW HyLayout(eNewLayoutType, m_iDefaultWidgetSpacing)));

		m_RootLayout.AppendItem(*m_SubLayoutMap[hNewLayoutHandle]);
	}
	else if(m_SubLayoutMap.find(hInsertInto) != m_SubLayoutMap.end())
	{
		hNewLayoutHandle = sm_hLayoutHandleCounter++;
		m_SubLayoutMap.insert(std::pair<HyLayoutHandle, HyLayout *>(hNewLayoutHandle, HY_NEW HyLayout(eNewLayoutType, m_iDefaultWidgetSpacing)));

		m_SubLayoutMap[hInsertInto]->AppendItem(*m_SubLayoutMap[hNewLayoutHandle]);
	}

	SetSizeDirty();
	return hNewLayoutHandle;
}

glm::ivec2 HyGui::GetLayoutSize(HyLayoutHandle hLayout /*= HY_UNUSED_HANDLE*/)
{
	if(hLayout == HY_UNUSED_HANDLE)
		return glm::ivec2(m_RootLayout.GetWidth(), m_RootLayout.GetHeight());

	if(m_SubLayoutMap.find(hLayout) != m_SubLayoutMap.end())
		return glm::ivec2(m_SubLayoutMap.at(hLayout)->GetWidth(), m_SubLayoutMap.at(hLayout)->GetHeight());

	return glm::ivec2(0, 0);
}

HyOrientation HyGui::GetLayoutOrientation(HyLayoutHandle hLayout /*= HY_UNUSED_HANDLE*/) const
{
	if(hLayout == HY_UNUSED_HANDLE)
		return m_RootLayout.GetLayoutType();

	if(m_SubLayoutMap.find(hLayout) != m_SubLayoutMap.end())
		return m_SubLayoutMap.at(hLayout)->GetLayoutType();

	return HYORIENT_Null;
}

int32 HyGui::GetLayoutWidgetSpacing(HyLayoutHandle hLayout /*= HY_UNUSED_HANDLE*/) const
{
	if(hLayout == HY_UNUSED_HANDLE)
		return m_RootLayout.GetWidgetSpacing();

	if(m_SubLayoutMap.find(hLayout) != m_SubLayoutMap.end())
		return m_SubLayoutMap.at(hLayout)->GetWidgetSpacing();
	
	return -1;
}

bool HyGui::SetLayoutOrientation(HyOrientation eNewLayoutType, HyLayoutHandle hAffectedLayout /*= HY_UNUSED_HANDLE*/)
{
	if(hAffectedLayout == HY_UNUSED_HANDLE)
	{
		m_RootLayout.SetLayoutType(eNewLayoutType);
		SetSizeDirty();
		return true;
	}
	else if(m_SubLayoutMap.find(hAffectedLayout) != m_SubLayoutMap.end())
	{
		m_SubLayoutMap[hAffectedLayout]->SetLayoutType(eNewLayoutType);
		SetSizeDirty();
		return true;
	}

	HyLogWarning("HyGui::SetLayoutOrientation could not find specified layout: " << hAffectedLayout);
	return false;
}

bool HyGui::IsLayoutReverseOrder(HyLayoutHandle hLayout /*= HY_UNUSED_HANDLE*/) const
{
	if(hLayout == HY_UNUSED_HANDLE)
		return m_RootLayout.IsReverseOrder();

	if(m_SubLayoutMap.find(hLayout) != m_SubLayoutMap.end())
		return m_SubLayoutMap.at(hLayout)->IsReverseOrder();

	HyLogWarning("HyGui::IsLayoutReverseOrder could not find specified layout: " << hLayout);
	return false;
}

bool HyGui::SetLayoutReverseOrder(bool bReverse, HyLayoutHandle hAffectedLayout /*= HY_UNUSED_HANDLE*/)
{
	if(hAffectedLayout == HY_UNUSED_HANDLE)
	{
		m_RootLayout.SetReverseOrder(bReverse);
		SetSizeDirty();
		return true;
	}
	
	if(m_SubLayoutMap.find(hAffectedLayout) != m_SubLayoutMap.end())
	{
		m_SubLayoutMap.at(hAffectedLayout)->SetReverseOrder(bReverse);
		SetSizeDirty();
		return true;
	}

	return false;
}

bool HyGui::SetLayoutMargins(HyMargins<uint16> margins, HyLayoutHandle hAffectedLayout /*= HY_UNUSED_HANDLE*/)
{
	return SetLayoutMargins(margins.left, margins.bottom, margins.right, margins.top, hAffectedLayout);
}

bool HyGui::SetLayoutMargins(int16 iLeft, int16 iBottom, int16 iRight, int16 iTop, HyLayoutHandle hAffectedLayout /*= HY_UNUSED_HANDLE*/)
{
	if(hAffectedLayout == HY_UNUSED_HANDLE)
	{
		m_RootLayout.SetMargins(iLeft, iBottom, iRight, iTop);
		SetSizeDirty();
		return true;
	}
	else if(m_SubLayoutMap.find(hAffectedLayout) != m_SubLayoutMap.end())
	{
		m_SubLayoutMap[hAffectedLayout]->SetMargins(iLeft, iBottom, iRight, iTop);
		SetSizeDirty();
		return true;
	}

	HyLogWarning("HyGui::SetLayoutMargins could not find specified layout: " << hAffectedLayout);
	return false;
}

bool HyGui::SetLayoutWidgetSpacing(int32 iWidgetSpacing, HyLayoutHandle hAffectedLayout /*= HY_UNUSED_HANDLE*/)
{
	if(hAffectedLayout == HY_UNUSED_HANDLE)
	{
		m_RootLayout.SetWidgetSpacing(iWidgetSpacing);
		SetSizeDirty();
		return true;
	}
	else if(m_SubLayoutMap.find(hAffectedLayout) != m_SubLayoutMap.end())
	{
		m_SubLayoutMap[hAffectedLayout]->SetWidgetSpacing(iWidgetSpacing);
		SetSizeDirty();
		return true;
	}

	HyLogWarning("HyGui::SetLayoutWidgetSpacing could not find specified layout: " << hAffectedLayout);
	return false;
}

bool HyGui::RemoveLayout(HyLayoutHandle hLayout)
{
	if(m_SubLayoutMap.find(hLayout) == m_SubLayoutMap.end())
		return false;

	HyLayout *pLayoutToRemove = m_SubLayoutMap[hLayout];

	if(m_RootLayout.RemoveItem(*pLayoutToRemove))
	{
		m_SubLayoutMap.erase(hLayout);
		delete pLayoutToRemove;
		SetSizeDirty();
		return true;
	}

	for(auto iter = m_SubLayoutMap.begin(); iter != m_SubLayoutMap.end(); ++iter)
	{
		if(iter->second->RemoveItem(*pLayoutToRemove))
		{
			m_SubLayoutMap.erase(hLayout);
			delete pLayoutToRemove;
			SetSizeDirty();
			return true;
		}
	}

	return false;
}

int32 HyGui::GetDefaultWidgetSpacing() const
{
	return m_iDefaultWidgetSpacing;
}

void HyGui::SetDefaultWidgetSpacing(int32 iSpacing, bool bSetRootLayout)
{
	m_iDefaultWidgetSpacing = iSpacing;
	if(bSetRootLayout)
	{
		m_RootLayout.SetWidgetSpacing(m_iDefaultWidgetSpacing);
	}

	SetSizeDirty();
}

void HyGui::ClearItems()
{
	IHyWidget *pFocusedWidget = GetFocusedWidget();
	if(pFocusedWidget)
		pFocusedWidget->RelinquishKeyboardFocus();

	m_RootLayout.DetachAllItems();

	for(auto pSubSpacer : m_SubSpacerMap)
		delete pSubSpacer.second;
	m_SubSpacerMap.clear();

	for(auto pSubLayout : m_SubLayoutMap)
		delete pSubLayout.second;
	m_SubLayoutMap.clear();

	SetSizeDirty();
}

void HyGui::EnableScrollBars(bool bUseVert, bool bUseHorz)
{
	m_bUseVertBar = bUseVert;
	m_bUseHorzBar = bUseHorz;

	m_VertBar.SetOnScrollCallback(m_bUseVertBar ? OnScroll : nullptr, this);
	m_HorzBar.SetOnScrollCallback(m_bUseHorzBar ? OnScroll : nullptr, this);

	// TODO: Check if this is still true
	// Use alpha because *this container may want to SetVisible() and it should then propagate to the scroll bars
	m_VertBar.alpha.Set(static_cast<int32>(m_bUseVertBar) * 1.0f);
	m_HorzBar.alpha.Set(static_cast<int32>(m_bUseHorzBar) * 1.0f);

	SetSizeDirty();
}

//void HyGui::SetScrollBarColor(HyColor color)
//{
//	m_VertBar.SetColor(color);
//	m_HorzBar.SetColor(color);
//}
//
//void HyGui::SetScrollBarSize(uint32 uiDiameter)
//{
//	m_VertBar.SetDiameter(uiDiameter);
//	m_HorzBar.SetDiameter(uiDiameter);
//	
//	SetSizeDirty();
//}

void HyGui::SetLineScrollAmt(float fLineScrollAmt)
{
	m_VertBar.SetLineScrollAmt(fLineScrollAmt);
	m_HorzBar.SetLineScrollAmt(fLineScrollAmt);
}

void HyGui::ScrollTo(float fVertScrollPos, float fHorzScrollPos)
{
	m_VertBar.ScrollTo(fVertScrollPos);
	m_HorzBar.ScrollTo(fHorzScrollPos);
}

void HyGui::CalculateLayoutDebugBox(HyPrimitive2d &debugBox, HyCamera2d *pCamera, HyLayoutHandle hLayout /*= HY_UNUSED_HANDLE*/)
{
	if(hLayout == HY_UNUSED_HANDLE)
	{
		m_RootLayout.SetDebugBox(debugBox, pCamera);
		return;
	}
	else if(m_SubLayoutMap.find(hLayout) == m_SubLayoutMap.end())
		return;

	m_SubLayoutMap[hLayout]->SetDebugBox(debugBox, pCamera);
}

void HyGui::CalculateSpacerDebugPrim(HyPrimitive2d &debugPrim, HyCamera2d *pCamera, HySpacerHandle hSpacer)
{
	if(m_SubSpacerMap.find(hSpacer) == m_SubSpacerMap.end())
		return;

	m_SubSpacerMap[hSpacer]->SetDebugPrim(debugPrim, pCamera);
}

/*virtual*/ IHyNode2d *HyGui::OnClone(uint32 uiCloneFlags) /*override*/
{
	return HY_NEW HyGui(*this);
}

/*virtual*/ void HyGui::OnUpdate() /*override final*/
{
	if(IsSizeDirty())
		Resize(static_cast<uint32_t>(panel.GetWidth()), static_cast<uint32_t>(panel.GetHeight()));

	if(m_fElapsedTime > 0.0f)
	{
		m_fElapsedTime -= HyEngine::DeltaTime();
		OnGuiUpdate();
		return;
	}

	switch(m_eContainerState)
	{
	case CONTAINERSTATE_Showing:
		m_eContainerState = CONTAINERSTATE_Shown;
		OnShown();
		break;

	case CONTAINERSTATE_Hiding:
		m_eContainerState = CONTAINERSTATE_Hidden;
		OnHidden();
		break;

	default:
		break;
	}

	m_fElapsedTime = 0.0f;

	// Scroll bars
	if(IsShown())
	{
		glm::ivec2 vScroll = HyEngine::Input().GetMouseScroll();
		if(m_bUseVertBar)
			m_VertBar.DoLineScroll(-vScroll.y);
		if(m_bUseHorzBar && !m_bUseVertBar)
			m_HorzBar.DoLineScroll(vScroll.x);
	}

	// Derived classes
	OnGuiUpdate();
}

/*virtual*/ glm::ivec2 HyGui::OnCalcPreferredSize() /*override*/
{
	return m_RootLayout.GetPreferredSize();
}

/*virtual*/ glm::ivec2 HyGui::OnResize(uint32 uiNewWidth, uint32 uiNewHeight) /*override*/
{
	panel.SetSize(static_cast<float>(uiNewWidth), static_cast<float>(uiNewHeight));

	int32 iNewWidth = static_cast<int32>(panel.GetWidth());
	int32 iNewHeight = static_cast<int32>(panel.GetHeight());

	if(iNewWidth == 0 || iNewHeight == 0)
		return glm::ivec2(0, 0);

	if(m_bUseVertBar || m_bUseHorzBar)
	{
		// If scrolling, then use '0' for that dimension, to indicate to the layout use the exact amount it needs.
		// NOTE: Using the layout's size hint (instead of '0') may be inaccurate if other dimension is being resized
		if(m_bUseHorzBar && m_RootLayout.GetPreferredSize().x > iNewWidth)
		{
			//iNewHeight -= (m_RootLayout.GetMargins().top + m_RootLayout.GetMargins().bottom);
			iNewHeight -= m_HorzBar.GetDiameter();
			iNewWidth = 0;
		}

		if(m_bUseVertBar && m_RootLayout.GetPreferredSize().y > iNewHeight)
		{
			if(iNewWidth != 0)
			{
				//iNewWidth -= (m_RootLayout.GetMargins().left + m_RootLayout.GetMargins().right);
				iNewWidth -= m_VertBar.GetDiameter();
			}
			iNewHeight = 0;
		}
	}

	bool bVertBarShown = iNewHeight == 0;
	bool bHorzBarShown = iNewWidth == 0;

	int32 iScissorMargin = 0;
	if(bVertBarShown || bHorzBarShown)
	{
		if(panel.IsPrimForPanel())
			iScissorMargin = panel.GetFrameStrokeSize();

		int32 iScissorWidth = static_cast<int32>(panel.GetWidth()) - (iScissorMargin * 2) - (static_cast<int32>(bVertBarShown) * m_VertBar.GetDiameter());
		int32 iScissorHeight = static_cast<int32>(panel.GetHeight()) - (iScissorMargin * 2) - (static_cast<int32>(bHorzBarShown) * m_HorzBar.GetDiameter());
		if(iScissorWidth > 0 && iScissorHeight > 0)
			SetScissor(HyRect(static_cast<float>(iScissorMargin), static_cast<float>(iScissorMargin), static_cast<float>(iScissorWidth), static_cast<float>(iScissorHeight)));
		else
			ClearScissor(true);
	}
	else
		ClearScissor(true);

	m_VertBar.ClearScissor(false);
	m_HorzBar.ClearScissor(false);

	glm::ivec2 vActualSize = m_RootLayout.Resize(iNewWidth, iNewHeight);

	glm::vec2 vPanelSize = panel.GetSize();
	if(bVertBarShown && bHorzBarShown == false)
	{
		m_VertBar.SetMetrics(vPanelSize.y - (iScissorMargin * 2), vActualSize.y, vPanelSize.y);
		m_VertBar.pos.Set(vPanelSize.x - m_VertBar.GetDiameter() - iScissorMargin, static_cast<float>(iScissorMargin));
		m_VertBar.alpha.Set(1.0f);
		
		m_HorzBar.alpha.Set(0.0f);
		m_HorzBar.SetMetrics(vPanelSize.y - (iScissorMargin * 2), iNewWidth, iNewWidth);
	}
	else if(bVertBarShown == false && bHorzBarShown)
	{
		m_HorzBar.SetMetrics(vPanelSize.x - (iScissorMargin * 2), vActualSize.x, vPanelSize.x);
		m_HorzBar.pos.Set(iScissorMargin, iScissorMargin);
		m_HorzBar.alpha.Set(1.0f);
		
		m_VertBar.alpha.Set(0.0f);
		m_VertBar.SetMetrics(vPanelSize.y - (iScissorMargin * 2), iNewHeight, iNewHeight);
	}
	else if(bVertBarShown && bHorzBarShown)
	{
		m_VertBar.SetMetrics(vPanelSize.y - (iScissorMargin * 2) - m_HorzBar.GetDiameter(), vActualSize.y, vPanelSize.y);
		m_VertBar.pos.Set(vPanelSize.x - m_VertBar.GetDiameter() - static_cast<float>(iScissorMargin), iScissorMargin + m_HorzBar.GetDiameter());
		m_VertBar.alpha.Set(1.0f);

		m_HorzBar.SetMetrics(vPanelSize.x - (iScissorMargin * 2) - m_VertBar.GetDiameter(), vActualSize.x, vPanelSize.x);
		m_HorzBar.pos.Set(iScissorMargin, iScissorMargin);
		m_HorzBar.alpha.Set(1.0f);
	}
	else if(bVertBarShown == false && bHorzBarShown == false)
	{
		m_HorzBar.alpha.Set(0.0f);
		m_HorzBar.SetMetrics(vPanelSize.x - (iScissorMargin * 2), iNewWidth, iNewWidth);

		m_VertBar.alpha.Set(0.0f);
		m_VertBar.SetMetrics(vPanelSize.y - (iScissorMargin * 2), iNewHeight, iNewHeight);
	}

	return vPanelSize;
}

std::vector<IHyWidget *> HyGui::AssembleWidgetList()
{
	std::vector<IHyWidget *> widgetList;

	std::function<void(HyLayout *)> fpRecursive = [&](HyLayout *pLayout) {
		for(uint32 i = 0; i < pLayout->ChildCount(); ++i)
		{
			IHyGuiBase *pItem = static_cast<IHyGuiBase *>(pLayout->ChildGet(i));
			if((pItem->GetInternalFlags() & NODETYPE_IsGuiLayout) == 0)
				widgetList.push_back(static_cast<IHyWidget *>(pItem));
			else
				fpRecursive(static_cast<HyLayout *>(pItem));
		}
	};
	fpRecursive(&m_RootLayout);

	return widgetList;
}

bool HyGui::RequestWidgetFocus(IHyWidget *pWidget)
{
	IHyWidget *pFocusedWidget = GetFocusedWidget();
	if(pWidget == nullptr || IsInputAllowed() == false || pFocusedWidget == pWidget)
		return false;

	if(pFocusedWidget)
		pFocusedWidget->RelinquishKeyboardFocus();

	pWidget->TakeKeyboardFocus();
	return true;
}

/*static*/ void HyGui::DistrubuteTextInput(std::string sText)
{
	for(uint32 i = 0; i < static_cast<uint32>(sm_pGuiList.size()); ++i)
	{
		IHyWidget *pFocusedWidget = sm_pGuiList[i]->GetFocusedWidget();
		if(pFocusedWidget && sm_pGuiList[i]->IsInputAllowed())
			pFocusedWidget->OnUiTextInput(sText);
	}
}

/*static*/ void HyGui::DistrubuteKeyboardInput(HyKeyboardBtn eBtn, HyBtnPressState eBtnState, HyKeyboardModifer iMods)
{
	// Check for 'TAB' and 'SHIFT+TAB' to cycle keyboard focus to valid widgets
	switch(eBtn)
	{
	case HYKEY_Tab:
		if(eBtnState != HYBTN_Release)
		{
			for(uint32 i = 0; i < static_cast<uint32>(sm_pGuiList.size()); ++i)
			{
				if(sm_pGuiList[i]->IsInputAllowed())
					sm_pGuiList[i]->FocusNextWidget((iMods & HYKBMOD_Shift) == 0);
			}
		}
		break;

	default:
		break;
	}

	for(uint32 i = 0; i < static_cast<uint32>(sm_pGuiList.size()); ++i)
	{
		IHyWidget *pFocusedWidget = sm_pGuiList[i]->GetFocusedWidget();
		if(pFocusedWidget && sm_pGuiList[i]->IsInputAllowed())
			pFocusedWidget->OnUiKeyboardInput(eBtn, eBtnState, iMods);
	}
}

/*static*/ void HyGui::OnScroll(HyScrollBar *pSelf, float fNewPosition, float fTotalRange, void *pData)
{
	HyGui *pThis = static_cast<HyGui *>(pData);

	if(pSelf->GetOrientation() == HYORIENT_Vertical)
		pThis->m_RootLayout.pos.SetY(fNewPosition - fTotalRange);
	else
		pThis->m_RootLayout.pos.SetX(fNewPosition);
}
