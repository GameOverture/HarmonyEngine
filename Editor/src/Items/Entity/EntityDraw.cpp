/**************************************************************************
*	EntityDraw.cpp
*
*	Harmony Engine - HyEditor
*	Copyright (c) 2018 Jason Knobler
*
*	GPL/LGPL License:
*	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
*************************************************************************/
#include "Global.h"
#include "EntityDraw.h"
#include "EntityWidget.h"
#include "MainWindow.h"
#include "EntityUndoCmds.h"
#include "DlgSetUiPanel.h"

#include <QKeyEvent>
#include <QApplication>

EntityDraw::EntityDraw(ProjectItemData *pProjItem, const FileDataPair *pInitFileDataRef) :
	IDrawEx(pProjItem, pInitFileDataRef),
	m_pRootEntity(nullptr),
	m_bPlayingPreview(false),
	m_eEditModeState(EDITMODE_Off),
	m_EditModeWindowOutline(this),
	m_CursorFill(QPixmap(":/icons22x22/paint-bucket-fill.png"), 1, 20),
	m_CursorEyeDrop(QPixmap(":/icons22x22/color-picker.png"), 1, 21),
	m_CursorEraser(QPixmap(":/icons22x22/draw-eraser.png"), 1, 20)
{
	m_EditModeWindowOutline.UseWindowCoordinates();
	m_EditModeWindowOutline.SetTint(HyGlobal::GetEditorColor(EDITORCOLOR_EditMode));
	m_EditModeWindowOutline.SetVisible(false);
	
	FlushRootEntity(static_cast<EntityModel *>(m_pProjItem->GetModel())->GetTreeModel().GetRootTreeItemData()->GetPreviewComponent());
}

/*virtual*/ EntityDraw::~EntityDraw()
{
	DeleteClones();
	delete m_pRootEntity;
}

/*virtual*/ void EntityDraw::OnUndoStackIndexChanged(int iIndex) /*override*/
{
	IDrawEx::OnUndoStackIndexChanged(iIndex);

	EntityDopeSheetScene &dopeSheetSceneRef = static_cast<EntityStateData *>(m_pProjItem->GetWidget()->GetCurStateData())->GetDopeSheetScene();
	dopeSheetSceneRef.SetCurrentFrame(dopeSheetSceneRef.GetCurrentFrame()); // Forces the dope sheet to re-extrapolate
}

/*virtual*/ void EntityDraw::OnKeyPressEvent(QKeyEvent *pEvent) /*override*/
{
	IDrawEx::OnKeyPressEvent(pEvent);

	if(pEvent->key() == Qt::Key_Delete) // TODO: Qt::Key_Delete isn't being passed to this callback probably because something is intercepting it
	{
		int i = 0;
		i++;
	}

	if(GetCurAction() == HYACTION_EditMode && pEvent->key() == Qt::Key_Backspace)
	{
		EntityDrawItem *pCurEditItem = GetCurEditItem();
		if(pCurEditItem == nullptr)
		{
			HyGuiLog("EntityDraw::OnMouseMoveEvent - with null edit item", LOGTYPE_Error);
			return;
		}
		EntityTreeItemData *pTreeItemData = pCurEditItem->GetEntityTreeItemData();
		if(pTreeItemData->GetEditModel() == nullptr)
		{
			HyGuiLog("EntityDraw::OnMouseMoveEvent - with null edit model", LOGTYPE_Error);
			return;
		}

		QString sUndoText = pTreeItemData->GetEditModel()->OnDeleteKeyPressed();
		if(sUndoText.isEmpty() == false)
		{
			int iStateIndex = m_pProjItem->GetWidget()->GetCurStateIndex();
			int iFrameIndex = static_cast<EntityStateData *>(m_pProjItem->GetModel()->GetStateData(iStateIndex))->GetDopeSheetScene().GetCurrentFrame();
			QString sCategoryName = pTreeItemData->GetEditModel()->GetCategoryName();
			
			QUndoCommand *pCmd = new EntityUndoCmd_EditModelData(sUndoText, *m_pProjItem, iStateIndex, iFrameIndex, pTreeItemData, pTreeItemData->GetEditModel()->Serialize(), sCategoryName, "Data");
			m_pProjItem->GetUndoStack()->push(pCmd);
		}
	}
}

/*virtual*/ void EntityDraw::OnKeyReleaseEvent(QKeyEvent *pEvent) /*override*/
{
	IDrawEx::OnKeyReleaseEvent(pEvent);
}

/*virtual*/ void EntityDraw::OnMousePressEvent(QMouseEvent *pEvent) /*override*/
{
	IDrawEx::OnMousePressEvent(pEvent);

	if(GetCurAction() != HYACTION_EditMode)
		return;

	EntityDrawItem *pCurEditItem = GetCurEditItem();
	if(pCurEditItem == nullptr)
	{
		HyGuiLog("EntityDraw::OnMousePressEvent - with null edit item", LOGTYPE_Error);
		return;
	}
	EntityTreeItemData *pTreeItemData = pCurEditItem->GetEntityTreeItemData();
	if(pTreeItemData->GetEditModel() == nullptr)
	{
		HyGuiLog("EntityDraw::OnMousePressEvent - with null edit model", LOGTYPE_Error);
		return;
	}

	switch(m_eEditModeState)
	{
	case EDITMODE_Off:
		HyGuiLog("EntityDraw::OnMousePressEvent - EDITMODE_Off reached in Edit Mode!", LOGTYPE_Error);
		break;

	case EDITMODE_Idle: {
		if(pEvent->button() == Qt::RightButton)
		{
			pTreeItemData->GetEditModel()->MouseIdleRightClick();
			break;
		}

		m_pCamera->ProjectToWorld(HyEngine::Input().GetMousePos(), m_ptDragStart);
		
		bool bCtrlHeld = (QApplication::keyboardModifiers() & Qt::ControlModifier);
		bool bShiftHeld = (QApplication::keyboardModifiers() & Qt::ShiftModifier);
		bool bStartTransform = pTreeItemData->GetEditModel()->MousePressEvent(bCtrlHeld, bShiftHeld, m_eEditModeState, m_ptDragStart);
		if(bStartTransform)
		{
			Harmony::GetHarmonyWidget(&m_pProjItem->GetProject())->setCursor(Qt::BlankCursor);
			m_eEditModeState = EDITMODE_MouseClickTransform;
		}
		else
		{
			Harmony::GetHarmonyWidget(&m_pProjItem->GetProject())->setCursor(Qt::ArrowCursor);
			m_eEditModeState = EDITMODE_MouseDownOutside;
		}
		break; }

	default:
		// Cancel any in-progress marquee or transform on right-click
		if(pEvent->buttons() & Qt::RightButton)
		{
			// TODO: Need to undo whatever change to the model has occurred already

			pTreeItemData->GetEditModel()->ClearAction();
			m_eEditModeState = EDITMODE_Idle;
		}
		else
			HyGuiLog("EntityDraw::OnMousePressEvent - Unhandled EditModeState reached!", LOGTYPE_Error);
		break;
	}
}

/*virtual*/ void EntityDraw::OnMouseMoveEvent(QMouseEvent *pEvent) /*override*/
{
	IDrawEx::OnMouseMoveEvent(pEvent);

	if(GetCurAction() != HYACTION_EditMode)
		return;

	EntityDrawItem *pCurEditItem = GetCurEditItem();
	if(pCurEditItem == nullptr)
	{
		HyGuiLog("EntityDraw::OnMouseMoveEvent - with null edit item", LOGTYPE_Error);
		return;
	}
	EntityTreeItemData *pTreeItemData = pCurEditItem->GetEntityTreeItemData();
	if(pTreeItemData->GetEditModel() == nullptr)
	{
		HyGuiLog("EntityDraw::OnMouseMoveEvent - with null edit model", LOGTYPE_Error);
		return;
	}

	glm::vec2 ptWorldMousePos;
	m_pCamera->ProjectToWorld(HyEngine::Input().GetMousePos(), ptWorldMousePos);

	switch(m_eEditModeState)
	{
	case EDITMODE_Off:
		HyGuiLog("EntityDraw::OnMouseMoveEvent - EDITMODE_Off reached in Edit Mode!", LOGTYPE_Error);
		break;

	case EDITMODE_Idle: {
		Qt::CursorShape eCursorShape = pTreeItemData->GetEditModel()->MouseMoveIdle();
		if(eCursorShape < Qt::CustomCursor)
			Harmony::GetHarmonyWidget(&m_pProjItem->GetProject())->setCursor(eCursorShape);
		else
		{
			switch(eCursorShape)
			{
			case (Qt::CustomCursor + TILEMAPTOOL_Fill):
				Harmony::GetHarmonyWidget(&m_pProjItem->GetProject())->setCursor(m_CursorFill);
				break;
			case (Qt::CustomCursor + TILEMAPTOOL_Picker):
				Harmony::GetHarmonyWidget(&m_pProjItem->GetProject())->setCursor(m_CursorEyeDrop);
				break;
			case (Qt::CustomCursor + TILEMAPTOOL_Eraser):
				Harmony::GetHarmonyWidget(&m_pProjItem->GetProject())->setCursor(m_CursorEraser);
				break;
			}
		}
		break; }

	case EDITMODE_MouseDownOutside:
	case EDITMODE_MouseClickTransform: {
		QPointF dragDelta = QPointF(ptWorldMousePos.x, ptWorldMousePos.y) - QPointF(m_ptDragStart.x, m_ptDragStart.y);
		if(dragDelta.manhattanLength() >= MANHATTAN_DRAG_THRESHOLD)
		{
			if(m_eEditModeState == EDITMODE_MouseDownOutside)
			{
				m_MarqueeCtrl.SetAsDrag(m_ptDragStart, ptWorldMousePos);
				m_eEditModeState = EDITMODE_MouseDragMarquee;
			}
			else // EDITMODE_MouseClickTransform
				m_eEditModeState = EDITMODE_MouseDragTransform;
		}
		break; }

	case EDITMODE_MouseDragMarquee:
		m_MarqueeCtrl.SetAsDrag(m_ptDragStart, ptWorldMousePos);
		break;

	case EDITMODE_MouseDragTransform: {
		bool bCtrlHeld = (QApplication::keyboardModifiers() & Qt::ControlModifier);
		bool bShiftHeld = (QApplication::keyboardModifiers() & Qt::ShiftModifier);
		pTreeItemData->GetEditModel()->MouseTransform(bCtrlHeld, bShiftHeld, m_ptDragStart, ptWorldMousePos);
		break; }

	default:
		HyGuiLog("EntityDraw::OnMouseMoveEvent - Unknown EditModeState reached!", LOGTYPE_Error);
		break;
	}
}

/*virtual*/ void EntityDraw::OnMouseReleaseEvent(QMouseEvent *pEvent) /*override*/
{
	IDrawEx::OnMouseReleaseEvent(pEvent);

	if(GetCurAction() != HYACTION_EditMode)
		return;

	EntityDrawItem *pCurEditItem = GetCurEditItem();
	if(pCurEditItem == nullptr)
	{
		HyGuiLog("EntityDraw::OnMousePressEvent - with null edit item", LOGTYPE_Error);
		return;
	}
	EntityTreeItemData *pTreeItemData = pCurEditItem->GetEntityTreeItemData();
	if(pTreeItemData->GetEditModel() == nullptr)
	{
		HyGuiLog("EntityDraw::OnMousePressEvent - with null edit model", LOGTYPE_Error);
		return;
	}

	switch(m_eEditModeState)
	{
	case EDITMODE_Off:
		HyGuiLog("EntityDraw::OnMouseReleaseEvent - EDITMODE_Off reached in Edit Mode!", LOGTYPE_Error);
		break;
	case EDITMODE_Idle:
		break;

	case EDITMODE_MouseDownOutside:
	case EDITMODE_MouseDragMarquee: {
		b2AABB marqueeAabb;
		if(m_eEditModeState == EDITMODE_MouseDownOutside)
		{
			marqueeAabb.lowerBound = { m_ptDragStart.x, m_ptDragStart.y };
			marqueeAabb.upperBound = { m_ptDragStart.x + 1, m_ptDragStart.y + 1 };
		}
		else
			marqueeAabb = m_MarqueeCtrl.GetSelection();

		bool bLeftClick = true; // TODO: Track which mouse button was released
		pTreeItemData->GetEditModel()->MouseMarqueeReleased(m_eEditModeState, bLeftClick,
															QPointF(marqueeAabb.lowerBound.x, marqueeAabb.lowerBound.y),
															QPointF(marqueeAabb.upperBound.x, marqueeAabb.upperBound.y));
		m_MarqueeCtrl.Hide();
		break; }

	case EDITMODE_MouseClickTransform:
		pTreeItemData->GetEditModel()->MouseClickTransformReleased((pEvent->modifiers() & Qt::ControlModifier), (pEvent->modifiers() & Qt::ShiftModifier), m_ptDragStart);
		[[fallthrough]];
	case EDITMODE_MouseDragTransform: {
		QString sUndoText = pTreeItemData->GetEditModel()->GetActionText(m_eEditModeState, pTreeItemData->GetCodeName());
		if(sUndoText.isEmpty() == false)
		{
			int iStateIndex = m_pProjItem->GetWidget()->GetCurStateIndex();
			int iFrameIndex = static_cast<EntityStateData *>(m_pProjItem->GetModel()->GetStateData(iStateIndex))->GetDopeSheetScene().GetCurrentFrame();
			QString sCategoryName = pTreeItemData->GetEditModel()->GetCategoryName();

			QUndoCommand *pCmd = new EntityUndoCmd_EditModelData(sUndoText, *m_pProjItem, iStateIndex, iFrameIndex, pTreeItemData, pTreeItemData->GetEditModel()->Serialize(), sCategoryName, "Data");
			m_pProjItem->GetUndoStack()->push(pCmd);
		}

		pTreeItemData->GetEditModel()->SyncViews(m_eEditModeState);

		break; }

	default:
		HyGuiLog("EntityDraw::OnMousePressEvent - Unhandled EditModeState reached!", LOGTYPE_Error);
		break;
	}

	pTreeItemData->GetEditModel()->ClearAction();

	// This is to reset the cursor and edit model based on where the mouse is now that the mouse button has been released
	Qt::CursorShape eCursorShape = pTreeItemData->GetEditModel()->MouseMoveIdle();
	Harmony::GetHarmonyWidget(&m_pProjItem->GetProject())->setCursor(eCursorShape);

	m_eEditModeState = EDITMODE_Idle;
}

/*virtual*/ void EntityDraw::RefreshTransforms() /*override*/
{
	if(m_pProjItem->GetWidget() == nullptr)
		return;
	IDrawEx::RefreshTransforms();

	ShowLayoutsSetting eShowLayoutsSetting = static_cast<EntityWidget *>(m_pProjItem->GetWidget())->GetShowLayoutsSetting();

	EntityModel *pEntityModel = static_cast<EntityModel *>(m_pProjItem->GetModel());
	if(pEntityModel->GetBaseClassType() == ENTBASECLASS_HyGui)
	{
		HyGui *pRootGui = static_cast<HyGui *>(m_pRootEntity);
		for(IDrawExItem *pDrawItem : m_ItemList)
		{
			EntityTreeItemData *pEntItemData = static_cast<EntityDrawItem *>(pDrawItem)->GetEntityTreeItemData();
			if(pEntItemData->GetType() == ITEM_UiLayout)
			{
				EntityTreeModel::GuiItem *pGuiItem = pEntityModel->GetTreeModel().FindGuiItem(pEntItemData);
				if(pGuiItem)
				{
					pRootGui->CalculateLayoutDebugBox(*static_cast<HyPrimitive2d *>(static_cast<EntityDrawItem *>(pDrawItem)->GetHyNode()), HyEngine::Window().GetCamera2d(0), pGuiItem->m_hHandle);

					bool bIsRoot = pGuiItem->m_Uuid == pEntityModel->GetFusedItem()->GetThisUuid();
					bool bVisible = false;
					switch(eShowLayoutsSetting)
					{
					case SHOWLAYOUTS_All:
						bVisible = true;
						break;
					case SHOWLAYOUTS_RootPlusSelected:
						bVisible = bIsRoot || static_cast<EntityDrawItem *>(pDrawItem)->IsSelected();
						break;
					case SHOWLAYOUTS_RootOnly:
						bVisible = bIsRoot;
						break;
					case SHOWLAYOUTS_SelectedOnly:
						bVisible = static_cast<EntityDrawItem *>(pDrawItem)->IsSelected();
					case SHOWLAYOUTS_None:
						break;
					default:
						HyGuiLog("EntityDraw::RefreshTransforms - Unhandled ShowLayoutsSetting", LOGTYPE_Error);
						break;
					}

					static_cast<EntityDrawItem *>(pDrawItem)->GetHyNode()->SetVisible(bVisible);
					static_cast<EntityDrawItem *>(pDrawItem)->GetHyNode()->SetDisplayOrder(DISPLAYORDER_FixtureSelected);
				}
			}
			else if(pEntItemData->GetType() == ITEM_UiSpacer)
			{
				EntityTreeModel::GuiItem *pGuiItem = pEntityModel->GetTreeModel().FindGuiItem(pEntItemData);
				if(pGuiItem)
				{
					pRootGui->CalculateSpacerDebugPrim(*static_cast<HyPrimitive2d *>(static_cast<EntityDrawItem *>(pDrawItem)->GetHyNode()), HyEngine::Window().GetCamera2d(0), pGuiItem->m_hHandle);
					static_cast<EntityDrawItem *>(pDrawItem)->GetHyNode()->SetDisplayOrder(DISPLAYORDER_FixtureSelected);
				}
			}
		}
	}
}

HyEntity2d *EntityDraw::GetRootEntity()
{
	return m_pRootEntity;
}

EditModeState EntityDraw::GetEditModeState() const
{
	return m_eEditModeState;
}

bool EntityDraw::OnSetEditMode(bool bEnable)
{
	if(bEnable == false)
	{
		m_eEditModeState = EDITMODE_Off;
		if(GetCurAction() == HYACTION_EditMode)
		{
			EntityDrawItem *pCurEditItem = GetCurEditItem();
			if(pCurEditItem && pCurEditItem->GetEntityTreeItemData()->IsFixtureItem() == false)
				pCurEditItem->ShowTransformCtrl(true);

			ClearBackgroundAction();
			MainWindow::ClearStatus();

			RefreshTransforms();
		}

		m_EditModeWindowOutline.SetVisible(false);
		return true;
	}

	if(SetBackgroundAction(HYACTION_EditMode) == false)
		return false;

	EntityDrawItem *pCurEditItem = GetCurEditItem();
	if(pCurEditItem == nullptr)
	{
		HyGuiLog("EntityDraw::OnSetEditMode - No item selected to enter Edit Mode!", LOGTYPE_Error);
		return false;
	}

	pCurEditItem = static_cast<EntityDrawItem *>(m_SelectedItemList[0]);
	pCurEditItem->HideTransformCtrl();
	
	EntityTreeItemData *pTreeItemData = pCurEditItem->GetEntityTreeItemData();

	// Determine which EditModeState to enter based on the shape type of the current shape
	if(pTreeItemData->GetEditModel())
		MainWindow::SetStatus("Edit Mode - " % pTreeItemData->GetCodeName(), 0);
	else
		HyGuiLog("EntityDraw::OnSetEditMode - Unsupported edit item type!", LOGTYPE_Error);

	m_eEditModeState = EDITMODE_Idle;
	m_EditModeWindowOutline.SetVisible(true);

	DoMouseMove(QApplication::keyboardModifiers().testFlag(Qt::KeyboardModifier::ControlModifier),
				QApplication::keyboardModifiers().testFlag(Qt::KeyboardModifier::ShiftModifier),
				QApplication::keyboardModifiers().testFlag(Qt::KeyboardModifier::AltModifier));

	return true;
}

EntityDrawItem *EntityDraw::GetCurEditItem() const
{
	if((GetCurAction() == HYACTION_EditMode || GetCurAction() == HYACTION_Pan) && m_SelectedItemList.size() == 1 && static_cast<EntityDrawItem *>(m_SelectedItemList[0])->GetEntityTreeItemData()->IsEditable())
		return static_cast<EntityDrawItem *>(m_SelectedItemList[0]);

	return nullptr;
}

void EntityDraw::ResetSubTimelines()
{
	for(IDrawExItem *pDrawItem : m_ItemList)
	{
		EntityDrawItem *pEntDrawItem = static_cast<EntityDrawItem *>(pDrawItem);
		EntityTreeItemData *pEntityTreeItemData = pEntDrawItem->GetEntityTreeItemData();	
		if(pEntityTreeItemData->GetType() == ITEM_SubEntity)
		{
			pEntityTreeItemData->GetPreviewComponent().ResetSubTimeline();
			pEntDrawItem->GetSubEntityDraw()->ResetSubTimelines();
		}
	}
}

void EntityDraw::SetExtrapolatedDrawProperties(const int iSTART_FRAME, const int iDESTINATION_FRAME, QMap<EntityTreeItemData *, QMap<int, QJsonObject>> &keyFramesMapRef, int32 iEntityState, EntityPreviewComponent &entPreviewCompRef)
{
	EntityModel *pEntityModel = static_cast<EntityModel *>(m_pProjItem->GetModel());
	EntityTreeItemData *pRootTreeItemData = pEntityModel->GetTreeModel().GetRootTreeItemData();
	MergeKeyFrames(keyFramesMapRef, pRootTreeItemData, pEntityModel, iEntityState);

	FlushRootEntity(entPreviewCompRef);
	ExtrapolateProperties(m_pProjItem->GetProject(),
						  m_pRootEntity,
						  pRootTreeItemData,
						  false,
						  ITEM_Entity, // 'ITEM_Entity' indicates this is the root
						  iSTART_FRAME,
						  iDESTINATION_FRAME,
						  keyFramesMapRef[pRootTreeItemData],
						  entPreviewCompRef);

	// Set the extrapolated properties for all the children items
	for(IDrawExItem *pDrawItem : m_ItemList)
	{
		EntityDrawItem *pEntDrawItem = static_cast<EntityDrawItem *>(pDrawItem);
		EntityTreeItemData *pEntityTreeItemData = pEntDrawItem->GetEntityTreeItemData();
		ItemType eItemType = pEntityTreeItemData->GetType();
		if(eItemType == ITEM_Prefix) // aka Fixture folder
			continue;

		if(eItemType == ITEM_SubEntity)
		{
			// NOTE: Must use the source EntityTreeItemData pointers as keys into `keyFramesMapRef`
			EntityModel *pSourceSubEntityModel = nullptr;
			QUuid sourceEntUuid = pEntityTreeItemData->GetReferencedItemUuid();
			TreeModelItemData *pFoundSourceEntity = pEntityTreeItemData->GetEntityModel().GetItem().GetProject().FindItemData(sourceEntUuid);
			if(pFoundSourceEntity && pFoundSourceEntity->IsProjectItemData())
				pSourceSubEntityModel = static_cast<EntityModel *>(static_cast<ProjectItemData *>(pFoundSourceEntity)->GetModel());

			if(pSourceSubEntityModel)
			{
				EntityTreeItemData *pSourceSubEntTreeItemData = pSourceSubEntityModel->GetTreeModel().GetRootTreeItemData();

				// NOTE: `subEntMapRef` uses the "fake" sub-entity EntityTreeItemData pointer as the key (which comes from the root, and takes precendence)
				const auto &subEntMapRef = static_cast<EntityStateData *>(pEntityModel->GetStateData(iEntityState))->GetDopeSheetScene().GetKeyFramesMap()[pEntityTreeItemData];
				keyFramesMapRef[pSourceSubEntTreeItemData] = subEntMapRef;
				keyFramesMapRef[pSourceSubEntTreeItemData][-1] = pEntityModel->GetCtorKeyFramesMap()[pEntityTreeItemData];

				// Also override child items of the sub-entity
				QJsonObject subEntDescObj;
				pEntityTreeItemData->InsertJsonInfo_Desc(subEntDescObj);
				if(subEntDescObj.contains("subEntChildUuidMap"))
				{
					QJsonObject subEntChildUuidMapObj = subEntDescObj["subEntChildUuidMap"].toObject();
					for(const QString &sChildUuid : subEntChildUuidMapObj.keys())
					{
						QUuid childUuid = QUuid(sChildUuid);
						EntityTreeItemData *pSubEntChildTreeItemData = pEntityModel->GetTreeModel().FindTreeItemData(childUuid);

						QJsonObject subEntChildDescObj = subEntChildUuidMapObj[sChildUuid].toObject();
						EntityTreeItemData *pSourceSubEntChildTreeItemData = pSourceSubEntityModel->GetTreeModel().FindTreeItemData(QUuid(subEntChildDescObj["itemUUID"].toString()));
						if(pSourceSubEntChildTreeItemData)
						{
							if(pSubEntChildTreeItemData)
							{
								const auto &subEntChildMapRef = static_cast<EntityStateData *>(pEntityModel->GetStateData(iEntityState))->GetDopeSheetScene().GetKeyFramesMap()[pSubEntChildTreeItemData];
								keyFramesMapRef[pSourceSubEntChildTreeItemData] = subEntChildMapRef;
								keyFramesMapRef[pSourceSubEntChildTreeItemData][-1] = pEntityModel->GetCtorKeyFramesMap()[pSubEntChildTreeItemData];
							}
						}
					}
				}

				pEntityTreeItemData->GetPreviewComponent().m_bIsSubTimeLine = true;

				int iStartFrame = iSTART_FRAME;
				int iDestFrame = iDESTINATION_FRAME;
				pEntDrawItem->GetSubEntityDraw()->SetExtrapolatedDrawProperties(iStartFrame,
																				iDestFrame,
																				keyFramesMapRef,
																				pEntityTreeItemData->GetPreviewComponent().m_iSubTimelineState,
																				pEntityTreeItemData->GetPreviewComponent());
			}
			else
				HyGuiLog("EntityDraw::SetExtrapolatedDrawProperties() - Sub-entity source not found", LOGTYPE_Error);
		}
		else
		{
			MergeKeyFrames(keyFramesMapRef, pEntityTreeItemData, pEntityModel, iEntityState);

			// FlushHyNode (and clearing edit model) makes properties that aren't keyed on the timeline until later show the proper default values
			pEntDrawItem->FlushHyNode(m_pRootEntity);

			if(static_cast<EntityModel *>(m_pProjItem->GetModel())->GetBaseClassType() == ENTBASECLASS_HyGui)
			{
				HyGui *pRootGui = static_cast<HyGui *>(m_pRootEntity);

				if(pEntityTreeItemData->GetType() == ITEM_UiLayout)
				{
					EntityTreeModel::GuiItem *pGuiItem = pEntityModel->GetTreeModel().FindGuiItem(pEntityTreeItemData);
					if(pGuiItem == nullptr)
						HyGuiLog("EntityDraw::SetExtrapolatedDrawProperties() - Layout item not found", LOGTYPE_Error);

					pGuiItem->m_hHandle = HY_UNUSED_HANDLE;
					if(pGuiItem->m_Uuid != pEntityModel->GetFusedItem()->GetThisUuid()) // The root layout is already "fused" in pRootGui
					{
						QJsonObject layoutCtorObj = keyFramesMapRef[pEntityTreeItemData][-1];
						HyOrientation eLayoutOrientation = HYORIENT_Horizontal;
						if(layoutCtorObj.contains("Layout"))
						{
							QJsonObject layoutObj = layoutCtorObj["Layout"].toObject();
							if(layoutObj.contains("Orientation"))
								eLayoutOrientation = HyGlobal::GetOrientationFromString(layoutObj["Orientation"].toString());
						}

						HyLayoutHandle hParentHandle = pEntityModel->GetTreeModel().GetGuiHandle(pEntityModel->GetTreeModel().FindGuiLayoutUuid(pEntityTreeItemData, false));
						pGuiItem->m_hHandle = pRootGui->InsertLayout(eLayoutOrientation, hParentHandle);
					}
				}
				else if(pEntityTreeItemData->IsWidgetItem())
				{
					HyLayoutHandle hLayoutHandle = pEntityModel->GetTreeModel().GetGuiHandle(pEntityModel->GetTreeModel().FindGuiLayoutUuid(pEntityTreeItemData, false));
					pRootGui->InsertWidget(*static_cast<IHyWidget *>(pDrawItem->GetHyNode()), hLayoutHandle);
				}
				else if(pEntityTreeItemData->GetType() == ITEM_UiSpacer)
				{
					EntityTreeModel::GuiItem *pGuiItem = pEntityModel->GetTreeModel().FindGuiItem(pEntityTreeItemData);
					if(pGuiItem == nullptr)
						HyGuiLog("EntityDraw::SetExtrapolatedDrawProperties() - Layout item not found", LOGTYPE_Error);

					pGuiItem->m_hHandle = HY_UNUSED_HANDLE;

					HyLayoutHandle hLayoutHandle = pEntityModel->GetTreeModel().GetGuiHandle(pEntityModel->GetTreeModel().FindGuiLayoutUuid(pEntityTreeItemData, false));
					pGuiItem->m_hHandle = pRootGui->InsertSpacer(HYSIZEPOLICY_PriorityExpand, 0, hLayoutHandle);
				}
			}

			bool bIsActiveEditModeItem = GetCurEditItem() == pEntDrawItem;
			if(pEntDrawItem->GetEntityTreeItemData()->GetEditModel())
				pEntDrawItem->GetEntityTreeItemData()->GetEditModel()->Deserialize(bIsActiveEditModeItem, QJsonObject());

			ExtrapolateProperties(m_pProjItem->GetProject(),
								  pEntDrawItem->GetHyNode(),
								  pEntDrawItem->GetEntityTreeItemData(),
								  bIsActiveEditModeItem,
								  eItemType,
								  iSTART_FRAME,
								  iDESTINATION_FRAME,
								  keyFramesMapRef[pEntityTreeItemData],
								  pEntityTreeItemData->GetPreviewComponent());
		}
	}

	// If entity is a HyGui, call Resize() in order to assemble the widgets in the layout.
	// This needs to be done before RefreshTransforms();
	if(static_cast<EntityModel *>(m_pProjItem->GetModel())->GetBaseClassType() == ENTBASECLASS_HyGui)
	{
		HyGui *pRootGui = static_cast<HyGui *>(m_pRootEntity);
		pRootGui->Resize(pRootGui->panel.GetWidth(), pRootGui->panel.GetHeight());
	}

	RefreshTransforms();
}

void EntityDraw::MergeKeyFrames(QMap<EntityTreeItemData *, QMap<int, QJsonObject>> &keyFramesMapRef, EntityTreeItemData *pEntTreeItemData, EntityModel *pEntityModel, int32 iEntityState)
{
	if(keyFramesMapRef.contains(pEntTreeItemData) == false)
		keyFramesMapRef[pEntTreeItemData] = QMap<int, QJsonObject>();
	EntityDopeSheetScene &entityDopeSheetSceneRef = static_cast<EntityStateData *>(pEntityModel->GetStateData(iEntityState))->GetDopeSheetScene();

	QMap<int, QJsonObject> &destFrameMapRef = keyFramesMapRef[pEntTreeItemData];
	const QMap<int, QJsonObject> &srcFrameMapRef = entityDopeSheetSceneRef.GetKeyFramesMap()[pEntTreeItemData];
	for(int iFrame : srcFrameMapRef.keys())
	{
		if(destFrameMapRef.contains(iFrame) == false)
			destFrameMapRef[iFrame] = srcFrameMapRef[iFrame];
		else
		{
			// Merge frame properties. Only copy unique properties into `keyFramesMapRef`
			for(QString sCategoryKey : srcFrameMapRef[iFrame].keys())
			{
				if(destFrameMapRef[iFrame].contains(sCategoryKey) == false)
					destFrameMapRef[iFrame].insert(sCategoryKey, srcFrameMapRef[iFrame][sCategoryKey]);
				else
				{
					QJsonObject mergeCategoryObj = destFrameMapRef[iFrame][sCategoryKey].toObject();

					QJsonObject srcCategoryObj = srcFrameMapRef[iFrame][sCategoryKey].toObject();
					for(QString sPropertyKey : srcCategoryObj.keys())
					{
						if(mergeCategoryObj.contains(sPropertyKey) == false)
							mergeCategoryObj.insert(sPropertyKey, srcCategoryObj[sPropertyKey]);
					}

					destFrameMapRef[iFrame].insert(sCategoryKey, mergeCategoryObj);
				}
			}
		}
	}

	QMap<EntityTreeItemData *, QJsonObject> &srcCtorKeyFrameMapRef = pEntityModel->GetCtorKeyFramesMap();
	QJsonObject srcCtorObj = srcCtorKeyFrameMapRef[pEntTreeItemData];

	if(destFrameMapRef.contains(-1) == false)
		destFrameMapRef.insert(-1, srcCtorObj);
	else
	{
		for(QString sCategoryKey : srcCtorObj.keys())
		{
			if(destFrameMapRef[-1].contains(sCategoryKey) == false)
				destFrameMapRef[-1].insert(sCategoryKey, srcCtorObj[sCategoryKey]);
			else
			{
				QJsonObject mergeCategoryObj = destFrameMapRef[-1][sCategoryKey].toObject();

				QJsonObject srcCategoryObj = srcCtorObj[sCategoryKey].toObject();
				for(QString sPropertyKey : srcCategoryObj.keys())
				{
					if(mergeCategoryObj.contains(sPropertyKey) == false)
						mergeCategoryObj.insert(sPropertyKey, srcCategoryObj[sPropertyKey]);
				}

				destFrameMapRef[-1].insert(sCategoryKey, mergeCategoryObj);
			}
		}
	}
}

EntityDrawItem *EntityDraw::FindDrawItem(EntityTreeItemData *pEntTreeItemData)
{
	for(IDrawExItem *pDrawItem : m_ItemList)
	{
		if(static_cast<EntityDrawItem *>(pDrawItem)->GetEntityTreeItemData() == pEntTreeItemData)
			return static_cast<EntityDrawItem *>(pDrawItem);
	}

	return nullptr;
}

void EntityDraw::DeleteClones()
{
	for(IHyNode2d *pClone : m_PreserveCloneList)
		delete pClone;
	m_PreserveCloneList.clear();
}

void EntityDraw::FlushRootEntity(EntityPreviewComponent &entPreviewCompRef)
{
	EntityModel *pEntModel = static_cast<EntityModel *>(m_pProjItem->GetModel());

	// NOTE: To account for SubEntity reusing EntityDraw for its rendering, `m_pRootEntity` may be detached and reparented from `this`
	//       Preserve whatever the current parent is and sibling order and re-attach the flushed root entity the same way
	HyEntity2d *pParent = this;
	IHyNode2d *pNextSibling = nullptr;
	std::vector<IHyNode2d *> childList;
	if(m_pRootEntity)
	{
		pParent = m_pRootEntity->ParentGet() == nullptr ? this : m_pRootEntity->ParentGet();
		pNextSibling = m_pRootEntity->FindNextSibling();

		for(int iChildIndex = 0; iChildIndex < m_pRootEntity->ChildCount(); ++iChildIndex)
			childList.push_back(m_pRootEntity->ChildGet(iChildIndex));
	}

	delete m_pRootEntity;
	m_pRootEntity = nullptr;

	switch(pEntModel->GetBaseClassType())
	{
	case ENTBASECLASS_HyEntity2d:
	case ENTBASECLASS_Custom:
		m_pRootEntity = new HyEntity2d();

		if(pNextSibling)
			pParent->ChildInsert(*pNextSibling, *m_pRootEntity);
		else
			pParent->ChildAppend(*m_pRootEntity);
		break;
	
	case ENTBASECLASS_HyActor2d:
		m_pRootEntity = new HyActor2d();
		static_cast<HyActor2d *>(m_pRootEntity)->DisableSimulation();

		if(pNextSibling)
			pParent->ChildInsert(*pNextSibling, *m_pRootEntity);
		else
			pParent->ChildAppend(*m_pRootEntity);
		break;
	
	case ENTBASECLASS_HyGui: {
		QMap<EntityTreeItemData *, QJsonObject> &ctorKeyFrameMap = pEntModel->GetCtorKeyFramesMap();

		// HyGui requires a HyOrientation and HyPanelInit to be instanciated (look in 'ctorKeyFrameMap' for initial values)
		HyOrientation eRootGuiOrientation = HYORIENT_Horizontal;
		HyPanelInit panelInit;

		// Initialize 'eRootGuiOrientation' using HyGui fused item (m_RootLayout)
		if(ctorKeyFrameMap.contains(pEntModel->GetFusedItem()))
		{
			QJsonObject rootLayoutObj = ctorKeyFrameMap[pEntModel->GetFusedItem()];
			if(rootLayoutObj.contains("Layout") && rootLayoutObj["Layout"].toObject().contains("Orientation"))
				eRootGuiOrientation = HyGlobal::GetOrientationFromString(rootLayoutObj["Layout"].toObject()["Orientation"].toString());
		}

		// Initialize 'panelInit' using HyGui base class specific properties
		if(ctorKeyFrameMap.contains(pEntModel->GetTreeModel().GetRootTreeItemData()))
		{
			QJsonObject rootEntityObj = ctorKeyFrameMap[pEntModel->GetTreeModel().GetRootTreeItemData()];
			if(rootEntityObj.contains("Panel"))
			{
				QJsonObject guiCategoryObj = rootEntityObj["Panel"].toObject();
				if(guiCategoryObj.contains("Setup"))
				{
					QJsonObject panelObj = guiCategoryObj["Setup"].toObject();
					QUuid nodeUuid;
					panelInit = DlgSetUiPanel::DeserializePanelInit(panelObj, nodeUuid);

					if(nodeUuid.isNull())
					{
						m_pRootEntity = new HyGui(eRootGuiOrientation, panelInit);
						if(pNextSibling)
							pParent->ChildInsert(*pNextSibling, *m_pRootEntity);
						else
							pParent->ChildAppend(*m_pRootEntity);	
					}
					else
					{
						TreeModelItemData *pNodeItemData = pEntModel->GetItem().GetProject().FindItemData(nodeUuid);
						if(pNodeItemData && pNodeItemData->IsProjectItemData())
						{
							ProjectItemData *pReferencedProjItemData = static_cast<ProjectItemData *>(pNodeItemData);
							FileDataPair fileDataPair;
							pReferencedProjItemData->GetSavedFileData(fileDataPair);
							QByteArray src = JsonValueToSrc(fileDataPair.m_Data);
							HyJsonDoc itemDataDoc;
							if(itemDataDoc.ParseInsitu(src.data()).HasParseError())
								HyGuiLog("ExtrapolateProperties() - failed to parse HyPanel node file data", LOGTYPE_Error);

							m_pRootEntity = new HyGui(eRootGuiOrientation, panelInit);
							HyType eNodeType = HyGlobal::ConvertItemType(pNodeItemData->GetType());
							static_cast<HyGui *>(m_pRootEntity)->panel.GuiOverridePanelNodeData(panelInit.m_eNodeType, itemDataDoc.GetObject(), true, m_pRootEntity);

							if(pNextSibling)
								pParent->ChildInsert(*pNextSibling, *m_pRootEntity);
							else
								pParent->ChildAppend(*m_pRootEntity);
						}
					}
				}
			}
		}
		
		if(m_pRootEntity == nullptr)
		{
			m_pRootEntity = new HyGui(eRootGuiOrientation, panelInit);
			if(pNextSibling)
				pParent->ChildInsert(*pNextSibling, *m_pRootEntity);
			else
				pParent->ChildAppend(*m_pRootEntity);
		}
		break; }

	default:
		HyGuiLog("EntityDraw::FlushRootEntity - Unsupported base class type!", LOGTYPE_Error);
		break;
	}

	for(IHyNode2d *pChild : childList)
		m_pRootEntity->ChildAppend(*pChild);
}

/*virtual*/ void EntityDraw::OnApplyJsonMeta(QJsonObject &itemMetaObj) /*override*/
{
	DeleteClones();
	for(IDrawExItem *pItem : m_ItemList)
	{
		IHyNode2d *pClonedItem = pItem->GetHyNode()->Clone(HYCLONE_Default);
		pClonedItem->SetVisible(false);
		m_PreserveCloneList.push_back(pClonedItem);
	}

	for(auto pItem : m_ItemList)
	{
		pItem->GetHyNode()->ParentDetach();
		if(pItem->GetHyNode()->GetInternalFlags() & NODETYPE_IsBody)
			static_cast<IHyBody2d *>(pItem->GetHyNode())->ResetDisplayOrder();
	}

	EntityPreviewComponent &entPreviewCompRef = static_cast<EntityModel *>(m_pProjItem->GetModel())->GetTreeModel().GetRootTreeItemData()->GetPreviewComponent();
	FlushRootEntity(entPreviewCompRef); // This is required here for when switching base classes, and m_pRootEntity is still pointing at the old entity

	QList<IDrawExItem *> staleItemList(m_ItemList);
	m_ItemList.clear();
	m_SelectedItemList.clear();

	QJsonArray descChildArray = itemMetaObj["descChildList"].toArray();
	QJsonArray descShapeArray = itemMetaObj["descShapeList"].toArray();

	// Pull out all the valid json objects that represent items in the entity
	QList<QJsonObject> descObjList;

	std::function<void(QJsonObject)> fpPushDescObj = 
		[&](QJsonObject descObj)
		{
			descObjList.push_back(descObj);
			if(HyGlobal::GetTypeFromString(descObj["itemType"].toString()) == ITEM_PrimNode && descObj.contains("primLayers"))
			{
				QJsonArray primLayersArray = descObj["primLayers"].toArray();
				for(int32 j = 0; j < primLayersArray.size(); ++j)
					descObjList.push_back(primLayersArray[j].toObject());
			}
		};

	// Add 'shape' items first because they usually encompass large portions of the entire entity, making child item selection more difficult
	for(int32 i = 0; i < descShapeArray.size(); ++i)
	{
		if(descShapeArray[i].isObject())
			fpPushDescObj(descShapeArray[i].toObject());
		else if(descShapeArray[i].isArray())
		{
			QJsonArray arrayFolder = descShapeArray[i].toArray();
			for(int32 j = 0; j < arrayFolder.size(); ++j)
				fpPushDescObj(arrayFolder[j].toObject());
		}
	}

	EntityModel *pEntModel = static_cast<EntityModel *>(m_pProjItem->GetModel());

	// Add the fused item next if it exists
	EntityBaseClassType eEntBaseClassType = pEntModel->GetBaseClassType();
	QJsonArray fusedItemArray = itemMetaObj["fusedItemList"].toArray();
	QJsonObject fusedItemObj = fusedItemArray.at(eEntBaseClassType).toObject();
	if(fusedItemObj.isEmpty() == false)
		fpPushDescObj(fusedItemObj);

	QList<QUuid> guiOrderList;

	// If this is a HyGui entity, insert the items in the order of the layout heirarchy
	if(eEntBaseClassType == ENTBASECLASS_HyGui)
	{
		std::function<void(EntityTreeModel::GuiItem &)> fpRecursivelySetLayoutOrder = 
			[&](EntityTreeModel::GuiItem &guiItemRef)
			{
				if(guiItemRef.m_Uuid != pEntModel->GetFusedItem()->GetThisUuid()) // Fused item is already added above
					guiOrderList.push_back(guiItemRef.m_Uuid);

				for(int iChildIndex = 0; iChildIndex < guiItemRef.m_ChildList.size(); ++iChildIndex)
					fpRecursivelySetLayoutOrder(guiItemRef.m_ChildList[iChildIndex]);
			};
		fpRecursivelySetLayoutOrder(pEntModel->GetTreeModel().GetGuiRootLayout());

		QJsonArray descLayoutArray = itemMetaObj["descLayoutList"].toArray(); // NOTE: Does not include root layout (fused item)
		for(QUuid itemUuid : guiOrderList)
		{
			bool bFound = false; // Try to find itemUuid in any of the declared JSON arrays
			for(int32 i = 0; i < descLayoutArray.size(); ++i)
			{
				QJsonObject layoutObj = descLayoutArray[i].toObject();
				if(layoutObj.contains("UUID") && QUuid(layoutObj["UUID"].toString()) == itemUuid)
				{
					fpPushDescObj(layoutObj);
					bFound = true;
					break;
				}
			}
			if(bFound == false)
			{
				for(int32 i = 0; i < descChildArray.size(); ++i)
				{
					if(descChildArray[i].isObject())
					{
						QJsonObject descObj = descChildArray[i].toObject();
						if(descObj.contains("UUID") && QUuid(descObj["UUID"].toString()) == itemUuid)
						{
							fpPushDescObj(descObj);
							bFound = true;
							break;
						}
					}
				}
			}
			if(bFound == false)
				HyGuiLog("EntityDraw::OnApplyJsonMeta() - could not find GUI item: " % itemUuid.toString(), LOGTYPE_Normal);
		}
	}

	// Add all children items that haven't been inserted into a GUI layout by checking guiOrderList
	for(int32 i = 0; i < descChildArray.size(); ++i)
	{
		if(descChildArray[i].isObject())
		{
			QJsonObject descObj = descChildArray[i].toObject();

			bool bAlreadyAdded = false;
			for(QUuid guiUuid : guiOrderList)
			{
				if(QUuid(descObj["UUID"].toString()) == guiUuid)
				{
					bAlreadyAdded = true;
					break;
				}
			}
			if(bAlreadyAdded == false)
				fpPushDescObj(descObj);
		}
		else if(descChildArray[i].isArray())
		{
			QJsonArray arrayFolder = descChildArray[i].toArray();
			for(int32 j = 0; j < arrayFolder.size(); ++j)
			{
				QJsonObject descObj = arrayFolder[j].toObject();
				fpPushDescObj(descObj);
			}
		}
	}

	////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Process all the items in 'descObjList'
	for(int32 i = 0; i < descObjList.size(); ++i)
	{
		QJsonObject descObj = descObjList[i];
		ItemType eType = HyGlobal::GetTypeFromString(descObj["itemType"].toString());

		QUuid uuid(descObj["UUID"].toString());

		// Try to find the draw item within 'staleItemList'
		EntityDrawItem *pDrawItem = nullptr;
		for(IDrawExItem *pStaleItem : staleItemList)
		{
			EntityTreeItemData *pEntTreeItemData = static_cast<EntityDrawItem *>(pStaleItem)->GetEntityTreeItemData();
			if(pEntTreeItemData->GetType() == eType && pEntTreeItemData->GetThisUuid() == uuid)
			{
				pDrawItem = static_cast<EntityDrawItem *>(pStaleItem);
				break;
			}
		}
		
		if(pDrawItem == nullptr) // Not found within 'staleItemList', allocate new
		{
			EntityTreeItemData *pEntityTreeItemData = static_cast<EntityModel *>(m_pProjItem->GetModel())->GetTreeModel().FindTreeItemData(uuid);
			if(pEntityTreeItemData == nullptr)
				HyGuiLog("EntityDraw::OnApplyJsonMeta() - FindTreeItemData returned nullptr on: " % uuid.toString(), LOGTYPE_Error);

			pDrawItem = new EntityDrawItem(pEntityTreeItemData, this, m_pRootEntity);
		}
		else // Found within 'staleItemList'
		{
			staleItemList.removeOne(pDrawItem);

			if(pDrawItem->GetEntityTreeItemData()->IsReallocateDrawItem())
			{
				EntityTreeItemData *pEntityTreeItemData = pDrawItem->GetEntityTreeItemData();
				
				// Allocate first, then delete so Harmony doesn't unload the item data
				EntityDrawItem *pOldDrawItem = pDrawItem;
				pDrawItem = new EntityDrawItem(pEntityTreeItemData, this, m_pRootEntity);

				if(pOldDrawItem == m_pCurHoverItem)
					ClearHover();

				delete pOldDrawItem;
				pEntityTreeItemData->SetReallocateDrawItem(false);
			}
		}

		m_ItemList.push_back(pDrawItem);						// Repopulate 'm_ItemList' with the valid existing or new draw items
		m_pRootEntity->ChildAppend(*pDrawItem->GetHyNode());	// Reinsert each valid draw item into the m_pRootEntity, to establish the correct `descObjList` display order

		// Repopulate `m_SelectedItemList` if draw item is valid to select
		if(pDrawItem->GetEntityTreeItemData()->IsSelected() && pDrawItem->GetEntityTreeItemData()->IsSelectable())
			m_SelectedItemList.push_back(pDrawItem);
	}

	// Delete all the remaining stale items (no longer used draw items)
	for(auto pStaleItem : staleItemList)
	{
		if(pStaleItem == m_pCurHoverItem)
			ClearHover();

		delete pStaleItem;
	}
	staleItemList.clear();

	// Recalculate child order after sub-entity children have been reattached without clearing explicit overrides.
	m_pRootEntity->SetChildrenDisplayOrder(false);

	// Based on mode and `m_SelectedItemList`, show/hide transform and shape edit ctrls
	for(IDrawExItem *pItem : m_ItemList)
		static_cast<EntityDrawItem *>(pItem)->HideTransformCtrl();
	if(m_SelectedItemList.size() == 1)
	{
		if(static_cast<EntityDrawItem *>(m_SelectedItemList[0])->GetEntityTreeItemData()->IsFixtureItem() == false)
			m_SelectedItemList[0]->ShowTransformCtrl(true);
	}

	RefreshTransforms();
}

/*virtual*/ void EntityDraw::OnResizeRenderer() /*override*/
{
	glm::vec2 vWindowSize = HyEngine::Window().GetWindowSize();
	m_EditModeWindowOutline.SetAsBox(0, HyRect(vWindowSize.x, vWindowSize.y), 5.0f);
	m_EditModeWindowOutline.pos.Set(vWindowSize.x * 0.5f, vWindowSize.y * 0.5f);
}

/*virtual*/ void EntityDraw::OnRequestSelection(QList<IDrawExItem *> selectionList) /*override*/
{
	selectionList = QSet<IDrawExItem *>(selectionList.begin(), selectionList.end()).values();

	bool bValidRequest = m_SelectedItemList.size() != selectionList.size(); // Ensure this request isn't redundant
	QList<QUuid> uuidList;
	for(IDrawExItem *pDrawItem : selectionList)
	{
		if(m_SelectedItemList.contains(pDrawItem) == false)
			bValidRequest = true;

		uuidList.push_back(static_cast<EntityDrawItem *>(pDrawItem)->GetEntityTreeItemData()->GetThisUuid());
	}

	if(bValidRequest == false)
		return;

	EntityWidget *pWidget = static_cast<EntityWidget *>(m_pProjItem->GetWidget());
	pWidget->RequestSelectedItems(uuidList);
}

/*virtual*/ void EntityDraw::OnPerformTransform() /*override*/
{
	QList<EntityTreeItemData *> treeItemDataList;
	QList<glm::mat4> newTransformList;
	for(IDrawExItem *pDrawItem : m_SelectedItemList)
	{
		EntityDrawItem *pEntDrawItem = static_cast<EntityDrawItem *>(pDrawItem);

		newTransformList.push_back(pEntDrawItem->GetHyNode()->GetSceneTransform(0.0f));

		EntityTreeItemData *pTreeItemData = static_cast<EntityModel *>(m_pProjItem->GetModel())->GetTreeModel().FindTreeItemData(static_cast<EntityDrawItem *>(pDrawItem)->GetEntityTreeItemData()->GetThisUuid());
		treeItemDataList.push_back(pTreeItemData);
	}

	int iStateIndex = 0;
	int iFrameIndex = 0;
	if(m_pProjItem->GetWidget() == nullptr)
		HyGuiLog("EntityDraw::DoMouseRelease_Transform - m_pProjItem->GetWidget() is nullptr", LOGTYPE_Error);
	else
	{
		iStateIndex = m_pProjItem->GetWidget()->GetCurStateIndex();

		EntityDopeSheetScene &dopeSheetSceneRef = static_cast<EntityStateData *>(m_pProjItem->GetModel()->GetStateData(iStateIndex))->GetDopeSheetScene();
		iFrameIndex = dopeSheetSceneRef.GetCurrentFrame();
	}

	// Transferring the children in 'm_ActiveTransform' back into 'm_pRootEntity' will be done automatically in OnApplyJsonMeta()
	QUndoCommand *pCmd = new EntityUndoCmd_Transform(*m_pProjItem, iStateIndex, iFrameIndex, treeItemDataList, newTransformList, m_PrevTransformList);
	m_pProjItem->GetUndoStack()->push(pCmd);
}
