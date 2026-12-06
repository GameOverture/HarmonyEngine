/**************************************************************************
*	EntityDrawItem.cpp
*
*	Harmony Engine - HyEditor
*	Copyright (c) 2023 Jason Knobler
*
*	GPL/LGPL License:
*	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
*************************************************************************/
#include "Global.h"
#include "EntityDrawItem.h"
#include "EntityModel.h"
#include "EntityDraw.h"
#include "DlgSetUiPanel.h"
#include "MainWindow.h"
#include "TileMapView.h"
#include "VectorView.h"
#include "VectorModel.h"
#include "TileMapModel.h"

EntityDrawItem::EntityDrawItem(EntityTreeItemData *pEntityTreeItemData, EntityDraw *pEntityDraw, HyEntity2d *pParent) :
	IDrawExItem(pEntityDraw),
	m_pEntityTreeItemData(pEntityTreeItemData),
	m_pChild(nullptr),
	m_pEditView(nullptr)
{
	FlushHyNode(pParent);
	HideTransformCtrl();
}

/*virtual*/ EntityDrawItem::~EntityDrawItem()
{
	//if(m_pChild != m_pEditView)
	//	delete m_pEditView;
	delete m_pChild;
}

EntityDraw &EntityDrawItem::GetEntityDraw()
{
	return static_cast<EntityDraw &>(*m_pEntityTreeItemData->GetEntityModel().GetItem().GetDraw());
}

EntityTreeItemData *EntityDrawItem::GetEntityTreeItemData() const
{
	return m_pEntityTreeItemData;
}

/*virtual*/ IHyBody2d *EntityDrawItem::GetHyNode() /*override*/
{
	return m_pChild;
}

void EntityDrawItem::FlushHyNode(HyEntity2d *pParent)
{
	// Cache old node pointer to be deleted after reallocating (to avoid Harmony unloading and reloading assets)
	IHyBody2d *pOldChild = m_pChild;
	IEditModeView *pOldEditView = m_pEditView;
	m_pChild = nullptr;
	m_pEditView = nullptr;

	Project &projectRef = m_pEntityTreeItemData->GetEntityModel().GetItem().GetProject();

	QUuid referencedItemUuid = m_pEntityTreeItemData->GetReferencedItemUuid();
	TreeModelItemData *pReferencedItemData = projectRef.FindItemData(referencedItemUuid);

	if(m_pEntityTreeItemData->GetEntType() == ENTTYPE_FusedItem)
	{
		if(m_pEntityTreeItemData->GetType() == ITEM_UiLayout)
		{
			m_pChild = new HyPrimitive2d(pParent);

			//float fWidth = 0.0f;
			//float fHeight = 0.0f;
			//EntityModel &entModelRef = m_pEntityTreeItemData->GetEntityModel();
			//EntityTreeItemData *pRootItem = entModelRef.GetTreeModel().GetRootTreeItemData();
			//QJsonObject ctorObj = entModelRef.GetCtorKeyFramesMap()[pRootItem];
			//if(ctorObj.contains("Panel"))
			//{
			//	QJsonObject actorObj = ctorObj[ENTITYBASECLASSCATEGORY_STRINGS[ENTBASECLASS_HyActor2d]].toObject();
			//	if(actorObj.contains("Size"))
			//	{
			//		QJsonArray sizeArray = actorObj["Size"].toArray();
			//		fWidth = sizeArray[0].toDouble();
			//		fHeight = sizeArray[1].toDouble();
			//	}
			//}
		}
		if(m_pEntityTreeItemData->GetType() == ITEM_ActorMover)
		{
			// SPECIAL CASE: HyActor fused item (show as capsule)
			m_pChild = new HyPrimitive2d(pParent);

			float fWidth = 0.0f;
			float fHeight = 0.0f;
			EntityModel &entModelRef = m_pEntityTreeItemData->GetEntityModel();
			EntityTreeItemData *pRootItem = entModelRef.GetTreeModel().GetRootTreeItemData();
			if(entModelRef.GetCtorKeyFramesMap().contains(pRootItem))
			{
				QJsonObject ctorObj = entModelRef.GetCtorKeyFramesMap()[pRootItem];
				if(ctorObj.contains(ENTITYBASECLASSCATEGORY_STRINGS[ENTBASECLASS_HyActor2d]))
				{
					QJsonObject actorObj = ctorObj[ENTITYBASECLASSCATEGORY_STRINGS[ENTBASECLASS_HyActor2d]].toObject();
					if(actorObj.contains("Size"))
					{
						QJsonArray sizeArray = actorObj["Size"].toArray();
						fWidth = sizeArray[0].toDouble();
						fHeight = sizeArray[1].toDouble();
					}
				}
			}

			if(entModelRef.GetBaseClassType() == ENTBASECLASS_HyActor2d && GetEntityDraw().GetRootEntity() != nullptr)
			{
				static_cast<HyActor2d *>(GetEntityDraw().GetRootEntity())->SetSize(fWidth, fHeight);
				const b2Capsule &capsuleRef = static_cast<const HyActor2d *>(GetEntityDraw().GetRootEntity())->GetMover();
				glm::vec2 pt1 = { capsuleRef.center1.x * HyEngine::GetPixelsPerMeter(), capsuleRef.center1.y * HyEngine::GetPixelsPerMeter() };
				glm::vec2 pt2 = { capsuleRef.center2.x * HyEngine::GetPixelsPerMeter(), capsuleRef.center2.y * HyEngine::GetPixelsPerMeter() };
				float fRadius = capsuleRef.radius * HyEngine::GetPixelsPerMeter();

				static_cast<HyPrimitive2d *>(m_pChild)->SetAsCapsule(0, pt1, pt2, fRadius, 0.0f);
				static_cast<HyPrimitive2d *>(m_pChild)->SetLayerColor(0, HyGlobal::GetEditorColor(EDITORCOLOR_Fixtures));
			}
		}

		m_pEditView = nullptr;
	}
	else if(m_pEntityTreeItemData->IsAssetItem())
	{
		if(m_pEntityTreeItemData->GetType() == ITEM_AtlasFrame)
			m_pChild = new HyTexturedQuad2d(static_cast<IAssetItemData *>(pReferencedItemData)->GetChecksum(), static_cast<IAssetItemData *>(pReferencedItemData)->GetBankId(), pParent);
		else
			HyGuiLog("EntityDrawItem ctor - asset item not handled: " % HyGlobal::ItemName(m_pEntityTreeItemData->GetType(), false), LOGTYPE_Error);
	}
	else if(HyGlobal::IsItemType_Project(m_pEntityTreeItemData->GetType()))
	{
		if(pReferencedItemData == nullptr || pReferencedItemData->IsProjectItemData() == false)
		{
			HyGuiLog("EntityDrawItem ctor - could not find referenced item data UUID: " % referencedItemUuid.toString(), LOGTYPE_Error);
			return;
		}

		ProjectItemData *pReferencedProjItemData = static_cast<ProjectItemData *>(pReferencedItemData);

		FileDataPair fileDataPair;
		pReferencedProjItemData->GetSavedFileData(fileDataPair);

		if(m_pEntityTreeItemData->GetType() == ITEM_Entity)
		{
			m_pChild = new SubEntity(projectRef,
									 //fileDataPair.m_Meta["framesPerSecond"].toInt(),
									 QUuid(fileDataPair.m_Meta["UUID"].toString()),
									 fileDataPair.m_Meta["descChildList"].toArray(),
									 fileDataPair.m_Meta["stateArray"].toArray(),
									 pParent);
		}
		else
		{
			QByteArray src = JsonValueToSrc(fileDataPair.m_Data);
			HyJsonDoc itemDataDoc;
			if(itemDataDoc.ParseInsitu(src.data()).HasParseError())
				HyGuiLog("EntityDrawItem ctor - failed to parse its file data", LOGTYPE_Error);

#undef GetObject
			switch(m_pEntityTreeItemData->GetType())
			{
			case ITEM_Text:
				m_pChild = new HyText2d("", HY_GUI_DATAOVERRIDE, pParent);
				static_cast<HyText2d *>(m_pChild)->GuiOverrideData<HyTextData>(itemDataDoc.GetObject(), false); // The 'false' here has it so HyTextData loads the atlas as it would normally
				break;

			case ITEM_Spine:
				m_pChild = new HySpine2d("", HY_GUI_DATAOVERRIDE, pParent);
				static_cast<HySpine2d *>(m_pChild)->GuiOverrideData<HySpineData>(itemDataDoc.GetObject());
				break;

			case ITEM_Sprite:
				m_pChild = new HySprite2d("", HY_GUI_DATAOVERRIDE, pParent);
				static_cast<HySprite2d *>(m_pChild)->GuiOverrideData<HySpriteData>(itemDataDoc.GetObject());
				static_cast<HySprite2d *>(m_pChild)->SetAllBoundsIncludeAlphaCrop(true);
				break;

			case ITEM_PrimNode:
			case ITEM_PrimLayer:
			case ITEM_Audio:
			case ITEM_SoundClip:
			default:
				HyGuiLog("EntityDrawItem ctor - unhandled project item type: " % HyGlobal::ItemName(m_pEntityTreeItemData->GetType(), false), LOGTYPE_Error);
				break;
			}
		}
	}
	else if(HyGlobal::IsItemType_Widget(m_pEntityTreeItemData->GetType()))
	{
		switch(m_pEntityTreeItemData->GetType())
		{
		case ITEM_UiLabel:
			m_pChild = new HyLabel(pParent);
			break;
		case ITEM_UiRichLabel:
			m_pChild = new HyRichLabel(pParent);
			break;
		case ITEM_UiButton:
			m_pChild = new HyButton(pParent);
			break;
		case ITEM_UiRackMeter:
			m_pChild = new HyRackMeter(pParent);
			break;
		case ITEM_UiBarMeter:
			m_pChild = new HyBarMeter(pParent);
			break;
		case ITEM_UiCheckBox:
			m_pChild = new HyCheckBox(pParent);
			break;
		case ITEM_UiRadioButton:
			m_pChild = new HyRadioButton(pParent);
			break;
		case ITEM_UiTextField:
			m_pChild = new HyTextField(pParent);
			break;
		case ITEM_UiComboBox:
			m_pChild = new HyComboBox(pParent);
			break;
		default:
			HyGuiLog("EntityDrawItem ctor - unhandled widget item type: " % HyGlobal::ItemName(m_pEntityTreeItemData->GetType(), false), LOGTYPE_Error);
			break;
		};
	}
	else if(m_pEntityTreeItemData->GetType() == ITEM_TileMap)
	{
		m_pEditView = new TileMapView(pParent);

		m_pEditView->SetModel(m_pEntityTreeItemData->GetEditModel());
		m_pChild = m_pEditView;
	}
	else if(m_pEntityTreeItemData->GetType() == ITEM_PrimNode)
	{
		m_pChild = new HyPrimitive2d(pParent);
	}
	else if(m_pEntityTreeItemData->GetType() == ITEM_PrimLayer)
	{
		m_pEditView = new VectorView(pParent);
		static_cast<VectorModel *>(m_pEntityTreeItemData->GetEditModel())->FlushPrimLayer();
		m_pEditView->SetModel(m_pEntityTreeItemData->GetEditModel());

		m_pChild = m_pEditView;
	}
	else if(m_pEntityTreeItemData->IsFixtureItem())
	{
		if(m_pEntityTreeItemData->GetType() == ITEM_ShapeFixture ||
		   m_pEntityTreeItemData->GetType() == ITEM_ChainFixture ||
		   m_pEntityTreeItemData->GetType() == ITEM_PointFixture)
		{
			m_pEditView = new VectorView(pParent);
		}
		else
			HyGuiLog("EntityDrawItem ctor - unhandled fixture item type: " % HyGlobal::ItemName(m_pEntityTreeItemData->GetType(), false), LOGTYPE_Error);

		static_cast<VectorModel *>(m_pEntityTreeItemData->GetEditModel())->FlushPrimLayer();
		m_pEditView->SetModel(m_pEntityTreeItemData->GetEditModel());
		m_pChild = new HyPrimitive2d(pParent);
	}
	else if(m_pEntityTreeItemData->GetType() == ITEM_UiLayout || m_pEntityTreeItemData->GetType() == ITEM_UiSpacer)
	{
		m_pChild = new HyPrimitive2d(pParent);
	}

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	if(m_pEditView && m_pEditView->GetModel() == nullptr)
		HyGuiLog("EntityDrawItem ctor - m_pEditView has no model for item type: " % HyGlobal::ItemName(m_pEntityTreeItemData->GetType(), false), LOGTYPE_Error);

	if(m_pChild)
		m_pChild->Load();
	else
		HyGuiLog("EntityDrawItem ctor - m_pChild remained null for item type: " % HyGlobal::ItemName(m_pEntityTreeItemData->GetType(), false), LOGTYPE_Error);

	// Delete the old cached nodes (if they existed)
	if(pOldChild != pOldEditView)
		delete pOldEditView;
	delete pOldChild;
}

/*virtual*/ bool EntityDrawItem::IsSelectable() const /*override*/
{
	return m_pEntityTreeItemData->IsSelectable() && m_pEntityTreeItemData->IsFixtureItem() == false && m_pEntityTreeItemData->GetType() != ITEM_PrimLayer;
}

/*virtual*/ bool EntityDrawItem::IsSelected() /*override*/
{
	return m_pEntityTreeItemData->IsSelected();
}

/*virtual*/ void EntityDrawItem::RefreshTransform() /*override*/
{
	if(m_pEntityTreeItemData->GetType() == ITEM_PrimLayer || m_pEntityTreeItemData->IsLayoutItem())
		m_Transform.Hide();
	else
		IDrawExItem::RefreshTransform();

	bool bIsActiveEditModeItem = static_cast<EntityDraw *>(m_pEntityTreeItemData->GetEntityModel().GetItem().GetDraw())->GetCurEditItem() == this;
	EditModeState eCurEditModeState = bIsActiveEditModeItem ? static_cast<EntityDraw *>(m_pEntityTreeItemData->GetEntityModel().GetItem().GetDraw())->GetEditModeState() : EDITMODE_Off;
	if(m_pEntityTreeItemData->GetEditModel())
		m_pEntityTreeItemData->GetEditModel()->SyncViews(eCurEditModeState);
}

/*virtual*/ void EntityDrawItem::ExtractTransform(HyShape2d &boundingShapeOut, glm::mat4 &transformMtxOut) /*override*/
{
	if(m_pEntityTreeItemData->IsLayoutItem())
	{
		boundingShapeOut.SetAsNothing();
		transformMtxOut = glm::mat4(1.0f);
		return;
	}

	//if(m_pEntityTreeItemData->GetType() == ITEM_PrimNode)
	//{
	//	std::vector<EntityTreeItemData *> primLayerList = m_pEntityTreeItemData->GetEntityModel().GetTreeModel().FindPrimLayers(m_pEntityTreeItemData);

	//	transformMtxOut = GetHyNode()->GetSceneTransform(0.0f);

	//	// Combine all the layers to get an encompassing bounding shape 
	//	b2AABB localAABB;
	//	HyMath::InvalidateAABB(localAABB);

	//	QList<IDrawExItem *> drawItemList = static_cast<EntityDraw *>(m_pEntityTreeItemData->GetEntityModel().GetItem().GetDraw())->GetDrawItemList();
	//	for(EntityTreeItemData *pPrimLayer : primLayerList)
	//	{
	//		// Find the draw item for this primitive layer
	//		for(IDrawExItem *pDrawItem : drawItemList)
	//		{
	//			EntityDrawItem *pEntDrawItem = static_cast<EntityDrawItem *>(pDrawItem);
	//			if(pEntDrawItem->GetEntityTreeItemData() == pPrimLayer)
	//			{
	//				HyShape2d layerShape;
	//				glm::mat4 layerTransform;
	//				pEntDrawItem->ExtractTransform(layerShape, layerTransform);

	//				if(b2IsValidAABB(localAABB) == false)
	//					layerShape.ComputeAABB(localAABB, layerTransform);
	//				else
	//				{
	//					b2AABB tmpAABB;
	//					layerShape.ComputeAABB(tmpAABB, layerTransform);
	//					localAABB = b2AABB_Union(localAABB, tmpAABB);
	//				}
	//				break;
	//			}
	//		}
	//	}

	//	if(b2IsValidAABB(localAABB))
	//		boundingShapeOut.SetAsBox(HyRect(b2AABB_Extents(localAABB).x, b2AABB_Extents(localAABB).y, glm::vec2(b2AABB_Center(localAABB).x, b2AABB_Center(localAABB).y), 0.0f));
	//	else
	//		boundingShapeOut.SetAsNothing();
	//}
	//else
		IDrawExItem::ExtractTransform(boundingShapeOut, transformMtxOut);
}

IEditModeView *EntityDrawItem::GetEditView()
{
	return m_pEditView;
}

// NOTE: The listed 4 functions below share logic that process all item properties. Any updates should reflect to all of them
//             - EntityTreeItemData::InitalizePropertyModel
//             - EntityModel::GenerateSrc_SetStateImpl
//             - EntityDrawItem::ExtractPropertyData
//             - ExtrapolateProperties
QJsonValue EntityDrawItem::ExtractPropertyData(QString sCategory, QString sPropertyName)
{
	IHyBody2d *pThisHyNode = GetHyNode();
	if(pThisHyNode == nullptr)
		return QJsonValue();

	// TODO: Use conditional checks against the item type instead of testing every string compare

	if(sCategory == "Timeline")
	{
		if(sPropertyName == "State")
			return QJsonValue(static_cast<qint64>(pThisHyNode->GetState()));
		if(sPropertyName == "Pause")
			return QJsonValue(static_cast<SubEntity *>(pThisHyNode)->IsTimelinePaused());
		if(sPropertyName == "Frame")
			return QJsonValue(static_cast<SubEntity *>(pThisHyNode)->GetTimelineFrame());
	}
	else if(sCategory == "Common")
	{
		if(sPropertyName == "Update During Paused")
			return QJsonValue(pThisHyNode->IsPauseUpdate());
		if(sPropertyName == "User Tag")
			return QJsonValue(pThisHyNode->GetTag());
	}
	else if(sCategory == "Transformation")
	{
		if(sPropertyName == "Position")
			return QJsonValue(QJsonArray({ QJsonValue(static_cast<double>(pThisHyNode->pos.GetX())), QJsonValue(static_cast<double>(pThisHyNode->pos.GetY())) }));
		if(sPropertyName == "Scale")
			return QJsonValue(QJsonArray({ QJsonValue(static_cast<double>(pThisHyNode->scale.GetX())), QJsonValue(static_cast<double>(pThisHyNode->scale.GetY())) }));
		if(sPropertyName == "Rotation")
			return QJsonValue(static_cast<double>(pThisHyNode->rot.Get()));
	}
	else if(sCategory == "Body")
	{
		if(sPropertyName == "Visible")
			return QJsonValue(pThisHyNode->IsVisible());
		if(sPropertyName == "Color Tint")
			QJsonValue(QJsonArray({ QJsonValue(static_cast<IHyBody2d *>(pThisHyNode)->topColor.GetX()), QJsonValue(static_cast<IHyBody2d *>(pThisHyNode)->topColor.GetY()), QJsonValue(static_cast<IHyBody2d *>(pThisHyNode)->topColor.GetZ()) }));
		if(sPropertyName == "Alpha")
			return QJsonValue(static_cast<double>(static_cast<IHyBody2d *>(pThisHyNode)->alpha.Get()));
		if(sPropertyName == "Override Display Order")
			return QJsonValue(static_cast<IHyBody2d *>(pThisHyNode)->GetDisplayOrder());
	}
	//else if(sCategory == "Physics")
	//{
	//}
	else if(sCategory == "Entity")
	{
		if(sPropertyName == "Mouse Input")
			return QJsonValue(static_cast<HyEntity2d *>(pThisHyNode)->IsMouseInputEnabled());
	}
	else if(sCategory == "Sprite")
	{
		if(sPropertyName == "State")
			return QJsonValue(static_cast<qint64>(pThisHyNode->GetState()));
		if(sPropertyName == "Frame")
			return QJsonValue(static_cast<int>(static_cast<HySprite2d *>(pThisHyNode)->GetFrame()));
		if(sPropertyName == "Anim Pause")
			return QJsonValue(static_cast<HySprite2d *>(pThisHyNode)->IsAnimPaused());
		if(sPropertyName == "Anim Rate")
			return QJsonValue(static_cast<double>(static_cast<HySprite2d *>(pThisHyNode)->GetAnimRate()));
		if(sPropertyName == "Anim Loop")
			return QJsonValue(static_cast<HySprite2d *>(pThisHyNode)->IsAnimLoop());
		if(sPropertyName == "Anim Reverse")
			return QJsonValue(static_cast<HySprite2d *>(pThisHyNode)->IsAnimReverse());
		if(sPropertyName == "Anim Bounce")
			return QJsonValue(static_cast<HySprite2d *>(pThisHyNode)->IsAnimBounce());
		if(sPropertyName == "Texture Tiling")
			return QJsonValue(QJsonArray({ QJsonValue(static_cast<double>(static_cast<HySprite2d *>(pThisHyNode)->GetTextureTiling().x)), QJsonValue(static_cast<double>(static_cast<HySprite2d *>(pThisHyNode)->GetTextureTiling().y)) }));
	}
	else if(sCategory == "Text")
	{
		if(sPropertyName == "State")
			return QJsonValue(static_cast<qint64>(pThisHyNode->GetState()));
		if(sPropertyName == "Text")
			return QJsonValue(QString::fromUtf8(static_cast<HyText2d *>(pThisHyNode)->GetUtf8String().c_str()));
		if(sPropertyName == "Style")
			return QJsonValue(HyGlobal::GetTextTypeNameList()[static_cast<HyText2d *>(pThisHyNode)->GetTextType()]);
		if(sPropertyName == "Style Dimensions")
			return QJsonValue(QJsonArray({ QJsonValue(static_cast<double>(static_cast<HyText2d *>(pThisHyNode)->GetTextBoxDimensions().x)), QJsonValue(static_cast<double>(static_cast<HyText2d *>(pThisHyNode)->GetTextBoxDimensions().y)) }));
		if(sPropertyName == "Alignment")
			return QJsonValue(HyGlobal::GetAlignmentNameList()[static_cast<HyText2d *>(pThisHyNode)->GetAlignment()]);
		if(sPropertyName == "Monospaced Digits")
			return QJsonValue(static_cast<HyText2d *>(pThisHyNode)->IsMonospacedDigits());
		if(sPropertyName == "Text Indent")
			return QJsonValue(static_cast<int>(static_cast<HyText2d *>(pThisHyNode)->GetTextIndent()));
	}
	else if(sCategory == "Primitive Layer" || sCategory == "Shape" || sCategory == "Chain")
	{
		if(sPropertyName == "Data")
		{
			return m_pEntityTreeItemData->GetEditModel()->Serialize();
		}
		if(sPropertyName == "Offset" || sPropertyName == "Visible" || sPropertyName == "Color" || sPropertyName == "Alpha")
		{
			EntityTreeItemData *pPrimNodeItemData = nullptr;
			int iLayerIndex = m_pEntityTreeItemData->GetEntityModel().GetTreeModel().GetPrimLayerIndex(m_pEntityTreeItemData, pPrimNodeItemData);

			EntityDrawItem *pPrimNode = nullptr;
			QList<IDrawExItem *> drawItemList = static_cast<EntityDraw *>(m_pEntityTreeItemData->GetEntityModel().GetItem().GetDraw())->GetDrawItemList();
			for(IDrawExItem *pDrawItem : drawItemList)
			{
				EntityDrawItem *pEntDrawItem = static_cast<EntityDrawItem *>(pDrawItem);
				if(pEntDrawItem->GetEntityTreeItemData() == pPrimNodeItemData)
				{
					if(sPropertyName == "Offset")
					{
						glm::vec2 ptOffset = static_cast<HyPrimitive2d *>(pEntDrawItem->GetHyNode())->GetLayerOffset(iLayerIndex)->Get();
						return QJsonValue(QJsonArray({ QJsonValue(static_cast<double>(ptOffset.x)), QJsonValue(static_cast<double>(ptOffset.y)) }));
					}
					if(sPropertyName == "Visible")
						return QJsonValue(static_cast<HyPrimitive2d *>(pEntDrawItem->GetHyNode())->IsLayerVisible(iLayerIndex));
					if(sPropertyName == "Color")
					{
						HyColor color = static_cast<HyPrimitive2d *>(pEntDrawItem->GetHyNode())->GetLayerColor(iLayerIndex);
						return QJsonValue(QJsonArray({ QJsonValue(color.GetRedF()), QJsonValue(color.GetGreenF()), QJsonValue(color.GetBlueF()) }));
					}
					if(sPropertyName == "Alpha")
						return QJsonValue(static_cast<double>(static_cast<HyPrimitive2d *>(pEntDrawItem->GetHyNode())->GetLayerAlpha(iLayerIndex)->Get()));
				}
			}
		}
	}
	else if(sCategory == "Spine")
	{
		if(sPropertyName == "State")
			return QJsonValue(static_cast<qint64>(pThisHyNode->GetState()));
	}
	else if(sCategory == "Textured Quad")
	{
		if(sPropertyName == "Texture Tiling")
			return QJsonValue(QJsonArray({ QJsonValue(static_cast<double>(static_cast<HyTexturedQuad2d *>(pThisHyNode)->GetTextureTiling().x)), QJsonValue(static_cast<double>(static_cast<HyTexturedQuad2d *>(pThisHyNode)->GetTextureTiling().y)) }));
		
	}
	else if(sCategory == "Widget")
	{
		if(sPropertyName == "Enabled")
			return QJsonValue(static_cast<IHyWidget *>(pThisHyNode)->IsEnabled());
		if(sPropertyName == "KB Focus Allowed")
			return QJsonValue(static_cast<IHyWidget *>(pThisHyNode)->IsKeyboardFocusAllowed());
		if(sPropertyName == "Highlighted")
			return QJsonValue(static_cast<IHyWidget *>(pThisHyNode)->IsHighlighted());
		if(sPropertyName == "Hide Disabled")
			return QJsonValue(static_cast<IHyWidget *>(pThisHyNode)->IsHideDisabled());
		if(sPropertyName == "Hide Hover State")
			return QJsonValue(static_cast<IHyWidget *>(pThisHyNode)->IsHideHoverState());
		if(sPropertyName == "Hide Down State")
			return QJsonValue(static_cast<IHyWidget *>(pThisHyNode)->IsHideDownState());
		if(sPropertyName == "Hide Highlighted")
			return QJsonValue(static_cast<IHyWidget *>(pThisHyNode)->IsHideHighlighted());
		if(sPropertyName == "Horizontal Policy")
			return QJsonValue(HyGlobal::SizePolicyName(static_cast<IHyWidget *>(pThisHyNode)->GetHorizontalPolicy()));
		if(sPropertyName == "Vertical Policy")
			return QJsonValue(HyGlobal::SizePolicyName(static_cast<IHyWidget *>(pThisHyNode)->GetVerticalPolicy()));
		if(sPropertyName == "Lock Proportions")
			return QJsonValue(static_cast<IHyWidget *>(pThisHyNode)->IsLockedProportions());
		if(sPropertyName == "Min Size")
		{
			glm::ivec2 vMinSize = static_cast<IHyWidget *>(pThisHyNode)->GetMinSize();
			return QJsonValue(QJsonArray({ QJsonValue(vMinSize.x), QJsonValue(vMinSize.y) }));
		}
		if(sPropertyName == "Max Size")
		{
			glm::ivec2 vMaxSize = static_cast<IHyWidget *>(pThisHyNode)->GetMaxSize();
			return QJsonValue(QJsonArray({ QJsonValue(vMaxSize.x), QJsonValue(vMaxSize.y) }));
		}
	}
	else if(sCategory == "Panel") // Guaranteed to be IHyWidget
	{
		HyPanel &panelRef = static_cast<HyLabel *>(pThisHyNode)->panel;

		if(sPropertyName == "Setup")
			return QJsonValue(DlgSetUiPanel::SerializePanelInit(panelRef.ClonePanelInit(), m_pEntityTreeItemData->GetPreviewComponent().m_CurrentWidgetPanelNodeUuid).toJsonObject());
		if(sPropertyName == "Visible")
			return QJsonValue(panelRef.IsVisible());
		if(sPropertyName == "Alpha" && panelRef.Alpha())
			return QJsonValue(panelRef.Alpha()->Get());

		// HyBarMeter specific
		if(sPropertyName == "Bar Setup")
			return QJsonValue(DlgSetUiPanel::SerializePanelInit(static_cast<HyBarMeter *>(pThisHyNode)->CloneBarPanelInit(), m_pEntityTreeItemData->GetPreviewComponent().m_CurrentWidgetBarPanelNodeUuid).toJsonObject());
		if(sPropertyName == "Bar Offset")
		{
			glm::vec2 vBarOffset = static_cast<HyBarMeter *>(pThisHyNode)->GetBarOffset();
			return QJsonValue(QJsonArray({ QJsonValue(vBarOffset.x), QJsonValue(vBarOffset.y) }));
		}
		if(sPropertyName == "Bar Vertical")
			return QJsonValue(static_cast<HyBarMeter *>(pThisHyNode)->IsVertical());
		if(sPropertyName == "Bar Inverted")
			return QJsonValue(static_cast<HyBarMeter *>(pThisHyNode)->IsInverted());
		if(sPropertyName == "Bar Stretched")
			return QJsonValue(static_cast<HyBarMeter *>(pThisHyNode)->IsBarStretched());
		if(sPropertyName == "Bar Under Panel")
			return QJsonValue(static_cast<HyBarMeter *>(pThisHyNode)->IsBarUnderPanel());
	}
	else if(sCategory == "Label")
	{
		if(sPropertyName == "Text")
			return QJsonValue(QString::fromUtf8(static_cast<HyLabel *>(pThisHyNode)->GetUtf8String().c_str()));
		if(sPropertyName == "Input Validator")
			return QJsonValue(QString::fromUtf8(static_cast<HyTextField *>(pThisHyNode)->GetInputValidator().c_str()));
		if(sPropertyName == "Text Item")
			return QJsonValue(m_pEntityTreeItemData->GetPreviewComponent().m_CurrentWidgetTextNodeUuid.toString(QUuid::WithoutBraces));
		if(sPropertyName == "Margins") {
			HyMargins<float> margins = static_cast<HyLabel *>(pThisHyNode)->GetTextMargins();
			return QJsonValue(QJsonArray({ margins.left, margins.bottom, margins.right, margins.top }));
		}
		if(sPropertyName == "Style")
			return QJsonValue(HyGlobal::GetTextTypeNameList()[static_cast<HyLabel *>(pThisHyNode)->GetTextType()]);
		if(sPropertyName == "Text Visible")
			return QJsonValue(static_cast<HyLabel *>(pThisHyNode)->IsTextVisible());
		if(sPropertyName == "Alignment")
			return QJsonValue(QString(HyGlobal::GetAlignmentNameList()[static_cast<HyLabel *>(pThisHyNode)->GetAlignment()]));
		if(sPropertyName == "Monospaced Digits")
			return QJsonValue(static_cast<HyLabel *>(pThisHyNode)->IsMonospacedDigits());
		
	}
	else if(sCategory == "Button")
	{
		if(sPropertyName == "Checked")
			return QJsonValue(static_cast<HyButton *>(pThisHyNode)->IsChecked());
	}
	else if(sCategory == "Rack Meter")
	{
		if(sPropertyName == "Set Value")
			return QJsonValue(static_cast<HyRackMeter *>(pThisHyNode)->GetValue());
		if(sPropertyName == "Show As Cash")
			return QJsonValue(static_cast<HyRackMeter *>(pThisHyNode)->IsShowAsCash());
		if(sPropertyName == "Spinning Digits")
			return QJsonValue(static_cast<HyRackMeter *>(pThisHyNode)->IsSpinningMeter());
		if(sPropertyName == "Number Formatting")
			return QJsonValue(static_cast<qint64>(static_cast<HyRackMeter *>(pThisHyNode)->GetNumFormat().Serialize()));
	}
	else if(sCategory == "Bar Meter")
	{
		if(sPropertyName == "Min Value")
			return QJsonValue(static_cast<HyBarMeter *>(pThisHyNode)->GetMinimum());
		if(sPropertyName == "Max Value")
			return QJsonValue(static_cast<HyBarMeter *>(pThisHyNode)->GetMaximum());
		if(sPropertyName == "Value")
			return QJsonValue(static_cast<HyBarMeter *>(pThisHyNode)->GetValue());
		if(sPropertyName == "Number Formatting")
			return QJsonValue(static_cast<qint64>(static_cast<HyBarMeter *>(pThisHyNode)->GetNumFormat().Serialize()));
	}
	else if(sCategory == "Slider")
	{
		if(sPropertyName == "Value")
			return QJsonValue(static_cast<HySlider *>(pThisHyNode)->GetValue());
		if(sPropertyName == "Vertical")
			return QJsonValue(static_cast<HySlider *>(pThisHyNode)->GetOrientation() == HYORIENT_Vertical);
	}
	else if(sCategory == "Audio")
	{
		if(sPropertyName == "State")
			return QJsonValue(static_cast<qint64>(pThisHyNode->GetState()));
	}

	HyGuiLog("EntityDrawItem::ExtractPropertyData - unhandled property: " % sCategory % " -> " % sPropertyName, LOGTYPE_Error);
	return QJsonValue();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
SubEntity::SubEntity(Project &projRef, QUuid subEntityUuid, const QJsonArray &descArray, const QJsonArray &stateArray, HyEntity2d *pParent) :
	HyEntity2d(pParent),
	m_ProjectRef(projRef),
	m_bSubTimelinePaused(false),
	m_iSubTimelineStartFrame(0),
	m_iSubTimelineRemainingFrames(0),
	m_bSubTimelineDirty(false),
	m_iElapsedTimelineFrames(0),
	m_iRemainingTimelineFrames(0)
{
	QMap<QUuid, IHyLoadable2d *> uuidChildMap; // Temporary map to hold the QUuid's of the children so we can link them up with their key frame properties
	
	for(int i = 0; i < descArray.size(); ++i)
	{
		if(descArray[i].isObject())
		{
			QJsonObject childObj = descArray[i].toObject();
			CtorInitJsonObj(uuidChildMap, childObj);
		}
		else // isArray()
		{
			QJsonArray childArray = descArray[i].toArray();
			for(int i = 0; i < childArray.size(); ++i)
			{
				QJsonObject childObj = childArray[i].toObject();
				CtorInitJsonObj(uuidChildMap, childObj);
			}
		}
	}

	for(int i = 0; i < stateArray.size(); ++i)
	{
		m_StateInfoList.push_back(StateInfo());

		// Store the child properties
		QJsonObject stateObj = stateArray[i].toObject();
		QJsonObject keyFramesObj = stateObj["keyFrames"].toObject();
		for(auto iter = keyFramesObj.begin(); iter != keyFramesObj.end(); ++iter)
		{
			QUuid uuid(iter.key());
			QJsonArray itemKeyFrameArray = iter.value().toArray();

			if(subEntityUuid == uuid)
			{
				for(int iKeyFrameArrayIndex = 0; iKeyFrameArrayIndex < itemKeyFrameArray.size(); ++iKeyFrameArrayIndex)
				{
					QJsonObject itemKeyFrameObj = itemKeyFrameArray[iKeyFrameArrayIndex].toObject();
					int iFrame = itemKeyFrameObj["frame"].toInt();
					QJsonObject propsObj = itemKeyFrameObj["props"].toObject();

					m_StateInfoList.back().m_RootPropertiesMap.insert(iFrame, propsObj);
				}
			}
			else
			{
				m_StateInfoList.back().m_ChildPropertiesMap.insert(uuidChildMap[uuid], QMap<int, QJsonObject>());
				QMap<int, QJsonObject> &childPropMapRef = m_StateInfoList.back().m_ChildPropertiesMap[uuidChildMap[uuid]];

				for(int iKeyFrameArrayIndex = 0; iKeyFrameArrayIndex < itemKeyFrameArray.size(); ++iKeyFrameArrayIndex)
				{
					QJsonObject itemKeyFrameObj = itemKeyFrameArray[iKeyFrameArrayIndex].toObject();
					int iFrame = itemKeyFrameObj["frame"].toInt();
					QJsonObject propsObj = itemKeyFrameObj["props"].toObject();

					childPropMapRef.insert(iFrame, propsObj);
				}
			}
		}
	}
}
/*virtual*/ SubEntity::~SubEntity()
{
	for(ChildInfo &childInfo : m_ChildInfoList)
	{
		if(childInfo.m_pChild == this)
			continue;

		delete childInfo.m_pChild;
		delete childInfo.m_pPreviewComponent;
	}
}
void SubEntity::CtorInitJsonObj(QMap<QUuid, IHyLoadable2d *> &uuidChildMapRef, const QJsonObject &childObj)
{
	ItemType eItemType = HyGlobal::GetTypeFromString(childObj["itemType"].toString());
	IHyLoadable2d *pNewChild = nullptr;
	switch(eItemType)
	{
	case ITEM_PrimNode:
		pNewChild = new HyPrimitive2d(this);
		break;

	case ITEM_PrimLayer:
		HyGuiLog("SubEntity ctor - PrimLayer not implemented", LOGTYPE_Error);
		break;

	case ITEM_Audio:
		pNewChild = new HyAudio2d("", HY_GUI_DATAOVERRIDE, this);
		HyError("SubEntity ctor - Audio not implemented");
		// TODO: how do we GuiOverrideData for audio?
		//static_cast<HyAudio2d *>(pNewChild)->GuiOverrideData<HyAudioData>(itemDataDoc.GetObject());
		break;

	case ITEM_Particles:
		HyError("SubEntity ctor - Particles not implemented");
		break;

	case ITEM_Text: {
		pNewChild = new HyText2d("", HY_GUI_DATAOVERRIDE, this);

		TreeModelItemData *pReferencedItemData = m_ProjectRef.FindItemData(QUuid(childObj["itemUUID"].toString()));
		FileDataPair fileDataPair;
		static_cast<ProjectItemData *>(pReferencedItemData)->GetSavedFileData(fileDataPair);
		QByteArray src = JsonValueToSrc(fileDataPair.m_Data);
		HyJsonDoc itemDataDoc;
		if(itemDataDoc.ParseInsitu(src.data()).HasParseError())
			HyGuiLog("SubEntity ctor failed to parse audio: " % HyGlobal::ItemName(eItemType, false) % " JSON data", LOGTYPE_Error);

		static_cast<HyText2d *>(pNewChild)->GuiOverrideData<HyTextData>(itemDataDoc.GetObject());
		break; }

	case ITEM_Spine: {
		pNewChild = new HySpine2d("", HY_GUI_DATAOVERRIDE, this);

		TreeModelItemData *pReferencedItemData = m_ProjectRef.FindItemData(QUuid(childObj["itemUUID"].toString()));
		FileDataPair fileDataPair;
		static_cast<ProjectItemData *>(pReferencedItemData)->GetSavedFileData(fileDataPair);
		QByteArray src = JsonValueToSrc(fileDataPair.m_Data);
		HyJsonDoc itemDataDoc;
		if(itemDataDoc.ParseInsitu(src.data()).HasParseError())
			HyGuiLog("SubEntity ctor failed to parse audio: " % HyGlobal::ItemName(eItemType, false) % " JSON data", LOGTYPE_Error);

		static_cast<HySpine2d *>(pNewChild)->GuiOverrideData<HySpineData>(itemDataDoc.GetObject());
		break; }

	case ITEM_Sprite: {
		pNewChild = new HySprite2d("", HY_GUI_DATAOVERRIDE, this);

		TreeModelItemData *pReferencedItemData = m_ProjectRef.FindItemData(QUuid(childObj["itemUUID"].toString()));
		FileDataPair fileDataPair;
		static_cast<ProjectItemData *>(pReferencedItemData)->GetSavedFileData(fileDataPair);
		QByteArray src = JsonValueToSrc(fileDataPair.m_Data);
		HyJsonDoc itemDataDoc;
		if(itemDataDoc.ParseInsitu(src.data()).HasParseError())
			HyGuiLog("SubEntity ctor failed to parse audio: " % HyGlobal::ItemName(eItemType, false) % " JSON data", LOGTYPE_Error);

		static_cast<HySprite2d *>(pNewChild)->GuiOverrideData<HySpriteData>(itemDataDoc.GetObject());
		break; }

	case ITEM_Model:
		HyGuiLog("SubEntity ctor - Prefab not implemented", LOGTYPE_Error);
		break;

	case ITEM_Entity: {
		TreeModelItemData *pReferencedItemData = m_ProjectRef.FindItemData(QUuid(childObj["itemUUID"].toString()));
		FileDataPair fileDataPair;
		static_cast<ProjectItemData *>(pReferencedItemData)->GetSavedFileData(fileDataPair);
		pNewChild = new SubEntity(m_ProjectRef,
			//fileDataPair.m_Meta["framesPerSecond"].toInt(),
			QUuid(fileDataPair.m_Meta["UUID"].toString()),
			fileDataPair.m_Meta["descChildList"].toArray(),
			fileDataPair.m_Meta["stateArray"].toArray(),
			this);
		break; }

	case ITEM_AtlasFrame: {
		TreeModelItemData *pReferencedItemData = m_ProjectRef.FindItemData(QUuid(childObj["itemUUID"].toString()));
		pNewChild = new HyTexturedQuad2d(static_cast<IAssetItemData *>(pReferencedItemData)->GetChecksum(),
			static_cast<IAssetItemData *>(pReferencedItemData)->GetBankId(),
			this);
		break; }

	default:
		HyGuiLog("SubEntity ctor - unhandled child node type: " % HyGlobal::ItemName(eItemType, false), LOGTYPE_Error);
		break;
	}

	m_ChildInfoList.append(ChildInfo(pNewChild, eItemType, new EntityPreviewComponent()));
	uuidChildMapRef.insert(QUuid(childObj["UUID"].toString()), pNewChild);

	pNewChild->Load();
}

void SubEntity::Extrapolate(const QMap<int, QJsonObject> &propMapRef, EntityPreviewComponent &previewComponentRef, bool bIsSelected, float fFrameDuration, int iMainDestinationFrame)
{
	m_bSubTimelinePaused = false;
	m_iElapsedTimelineFrames = 0;
	m_iRemainingTimelineFrames = iMainDestinationFrame;
	m_iSubTimelineStartFrame = 0;
	m_iSubTimelineRemainingFrames = iMainDestinationFrame;
	do
	{
		m_bSubTimelineDirty = false;

		QMap<int, QJsonObject> mergedMap = propMapRef;
		MergeRootProperties(mergedMap);

		// NOTE: ExtrapolateProperties may invoke `this::TimelineEvent()` and exit early.
		//       If so, it will set `m_bSubTimelineDirty` to true in order to re-merge the properties and then continue the extrapolation
		ExtrapolateProperties(m_ProjectRef,
							  this,
							  nullptr,
							  bIsSelected,
							  false,
							  ITEM_Entity,
							  fFrameDuration,
							  m_iElapsedTimelineFrames, // Starting frame to extrapolate from
							  m_iElapsedTimelineFrames + m_iRemainingTimelineFrames,
							  mergedMap,
							  previewComponentRef);

	} while(m_bSubTimelineDirty);

	if(m_iSubTimelineRemainingFrames > 0 && m_bSubTimelinePaused == false)
		ExtrapolateChildProperties(m_iSubTimelineRemainingFrames, GetState());
}

void SubEntity::MergeRootProperties(QMap<int, QJsonObject> &mergeMapOut)
{
	m_ConflictingPropsList.clear(); // TODO: Fix this because of re-merging timelines

	QMap<int, QJsonObject> &rootPropMapRef = m_StateInfoList[GetState()].m_RootPropertiesMap;
	for(auto iter = rootPropMapRef.begin(); iter != rootPropMapRef.end(); ++iter)
	{
		int iFrameIndex = iter.key() + m_iElapsedTimelineFrames; // NOTE: Ensure to offset the frames by 'm_iElapsedTimelineFrames' to align with the main timeline
		QJsonObject &subEntPropsObjRef = iter.value();

		if(mergeMapOut.contains(iFrameIndex) == false)
			mergeMapOut.insert(iFrameIndex, subEntPropsObjRef);
		else
		{
			QJsonObject &mergePropsObjRef = mergeMapOut[iFrameIndex];

			for(auto subEntIter = subEntPropsObjRef.begin(); subEntIter != subEntPropsObjRef.end(); ++subEntIter)
			{
				QString sSubEntCategoryName = subEntIter.key();

				if(mergePropsObjRef.contains(sSubEntCategoryName) == false) // Doesn't contain the category
					mergePropsObjRef.insert(sSubEntCategoryName, subEntIter.value());
				else // Contains the same category, check if the properties are unique to merge. If not, add to `m_ConflictingPropsList`
				{
					QJsonObject mergePropsCatObj = mergePropsObjRef[sSubEntCategoryName].toObject();
					QJsonObject subEntCatObj = subEntIter.value().toObject();

					for(QString sSubEntPropertyName : subEntCatObj.keys())
					{
						if(mergePropsCatObj.contains(sSubEntPropertyName) == false)
							mergePropsCatObj.insert(sSubEntPropertyName, subEntCatObj[sSubEntPropertyName]);
						else // Conflict detected - don't overwrite main ent's property and store in conflict list
							m_ConflictingPropsList.push_back(QPair<int, QString>(iFrameIndex, sSubEntCategoryName + '/' + sSubEntPropertyName));
					}

					mergePropsObjRef[sSubEntCategoryName] = mergePropsCatObj;
				}
			}
		}
	}
}
bool SubEntity::IsTimelinePaused() const
{
	return m_bSubTimelinePaused;
}
int SubEntity::GetTimelineFrame() const
{
	return m_iSubTimelineStartFrame;
}
bool SubEntity::TimelineEvent(int iMainTimelineFrame, QJsonObject timelineObj)
{
	int iPrevState = GetState(); // If the state is changing, we need to extrapolate the children on the current state's timeline up to this point

	// Extrapolate the children on the current state timeline, up until this event was invoked on `iMainTimelineFrame`
	bool bStateUpdated = timelineObj.contains("State") && SetState(timelineObj["State"].toInt());
	bool bPausedUpdated = timelineObj.contains("Paused");
	bool bFrameUpdated = timelineObj.contains("Frame");
	if(bStateUpdated || bPausedUpdated || bFrameUpdated)
	{
		int iNumFramesPassed = iMainTimelineFrame - m_iElapsedTimelineFrames;

		if(m_bSubTimelinePaused == false) // Checking if we were paused prior, NOT if we just got paused
			ExtrapolateChildProperties(iNumFramesPassed, iPrevState);

		iNumFramesPassed += 1; // This frame has been processed, so add 1 when offsetting frame counters below

		m_iElapsedTimelineFrames += iNumFramesPassed;
		m_iRemainingTimelineFrames -= iNumFramesPassed;
		m_iSubTimelineRemainingFrames -= iNumFramesPassed;
	}

	// After extrapolating children up until this point, now update the timeline properties, which will be re-merged
	// NOTE: If the state was set, it has already been done above when initializing `bStateUpdated`
	if(bPausedUpdated)
		m_bSubTimelinePaused = timelineObj["Paused"].toBool();

	if(bFrameUpdated) // If both state and frame are updated, the specified frame will take precedence (runtime invokes setframe after setstate)
		m_iSubTimelineStartFrame = timelineObj["Frame"].toInt();
	else if(bStateUpdated)
		m_iSubTimelineStartFrame = 0;

	m_bSubTimelineDirty = bStateUpdated || bPausedUpdated || bFrameUpdated;
	return m_bSubTimelineDirty;
}

void SubEntity::ExtrapolateChildProperties(int iNumFramesDuration, uint32 uiStateIndex)
{
	const QMap<IHyNode2d *, QMap<int, QJsonObject>> &childPropMapRef = m_StateInfoList[uiStateIndex].m_ChildPropertiesMap;

	for(ChildInfo &childInfoRef : m_ChildInfoList)
		ExtrapolateProperties(m_ProjectRef, childInfoRef.m_pChild, nullptr, false, false, childInfoRef.m_eItemType, 1.0f / 60, m_iSubTimelineStartFrame, m_iSubTimelineStartFrame + iNumFramesDuration, childPropMapRef[childInfoRef.m_pChild], *childInfoRef.m_pPreviewComponent);
}
// SubEntity
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// NOTE: The listed 4 functions below share logic that process all item properties. Any updates should reflect to all of them
//             - EntityTreeItemData::InitalizePropertyModel
//             - EntityModel::GenerateSrc_SetStateImpl
//             - EntityDrawItem::ExtractPropertyData
//             - ExtrapolateProperties
void ExtrapolateProperties(Project &projectRef,
						   IHyLoadable2d *pThisHyNode,
						   EntityTreeItemData *pEntityTreeItemData,
						   bool bIsSelected,
						   bool bIsActiveEditModeItem,
						   ItemType eItemType,
						   const float fFRAME_DURATION,
						   const int iSTART_FRAME,
						   const int iDESTINATION_FRAME,
						   const QMap<int, QJsonObject> &keyFrameMapRef,
						   EntityPreviewComponent &previewComponentRef)
{
	// Flush pThisHyNode & pEditModel if iSTART_FRAME == -1?

	if(eItemType == ITEM_Sprite)
		static_cast<HySprite2d *>(pThisHyNode)->SetAnimPause(true); // We always pause the animation because it is set manually by extrapolating what frame it should be, and don't want time passing to affect it.

	for(int iFrame : keyFrameMapRef.keys())
	{
		if(iFrame > iDESTINATION_FRAME)
			break;

		if(iFrame < iSTART_FRAME)
			continue;

		// Process all properties that occurred on frame 'iFrame'
		const QJsonObject &propsObj = keyFrameMapRef[iFrame];

		// Parse all and only the potential categories of the 'eItemType' type, and set the values to 'pHyNode'
		if(HyGlobal::IsItemType_Fixture(eItemType) == false && eItemType != ITEM_PrimLayer)
		{
			if(propsObj.contains("Common"))
			{
				QJsonObject commonObj = propsObj["Common"].toObject();
				if(commonObj.contains("Update During Paused"))
					pThisHyNode->SetPauseUpdate(commonObj["Update During Paused"].toBool());
				if(commonObj.contains("User Tag"))
					pThisHyNode->SetTag(commonObj["User Tag"].toVariant().toLongLong());
			}

			if(propsObj.contains("Transformation"))
			{
				QJsonObject transformObj = propsObj["Transformation"].toObject();
				if(transformObj.contains("Position"))
				{
					QJsonArray posArray = transformObj["Position"].toArray();
					pThisHyNode->pos.Set(glm::vec2(posArray[0].toDouble(), posArray[1].toDouble()));
					previewComponentRef.m_TweenInfo[TWEENPROP_Position].Clear();
				}
				if(transformObj.contains("Rotation"))
				{
					pThisHyNode->rot.Set(transformObj["Rotation"].toDouble());
					previewComponentRef.m_TweenInfo[TWEENPROP_Rotation].Clear();
				}
				if(transformObj.contains("Scale"))
				{
					QJsonArray scaleArray = transformObj["Scale"].toArray();
					pThisHyNode->scale.Set(glm::vec2(scaleArray[0].toDouble(), scaleArray[1].toDouble()));
					previewComponentRef.m_TweenInfo[TWEENPROP_Scale].Clear();
				}
			}

			if(eItemType != ITEM_Audio && (pThisHyNode->GetInternalFlags() & IHyNode::NODETYPE_IsBody) != 0)
			{
				if(propsObj.contains("Body"))
				{
					QJsonObject bodyObj = propsObj["Body"].toObject();
					if(bodyObj.contains("Visible"))
						pThisHyNode->SetVisible(bodyObj["Visible"].toBool());
					if(bodyObj.contains("Color Tint"))
					{
						QJsonArray colorArray = bodyObj["Color Tint"].toArray();
						static_cast<IHyBody2d *>(pThisHyNode)->SetTint(HyColor(colorArray[0].toInt(), colorArray[1].toInt(), colorArray[2].toInt()));
					}
					if(bodyObj.contains("Alpha"))
					{
						static_cast<IHyBody2d *>(pThisHyNode)->alpha.Set(bodyObj["Alpha"].toDouble());
						previewComponentRef.m_TweenInfo[TWEENPROP_Alpha].Clear();
					}
					if(bodyObj.contains("Override Display Order"))
						static_cast<IHyBody2d *>(pThisHyNode)->SetDisplayOrder(bodyObj["Override Display Order"].toInt());
				}
			}

			// Ensure all tweens' respective properties have been parsed above
			// Then parse and store the start of any tween this frame
			for(int iTweenProp = 0; iTweenProp < NUM_TWEENPROPS; ++iTweenProp)
			{
				TweenProperty eTweenProp = static_cast<TweenProperty>(iTweenProp);
				QString sCategory = "Tween " % HyGlobal::TweenPropName(eTweenProp);
				if(propsObj.contains(sCategory))
				{
					// If a tween is already active, then we need to extrapolate the tween's value to the current frame before replacing it
					if(previewComponentRef.m_TweenInfo[iTweenProp].IsActive())
						previewComponentRef.m_TweenInfo[iTweenProp].ExtrapolateIntoNode(pThisHyNode, iFrame, fFRAME_DURATION);


					// TODO: THIS IS WRONG! You cannot use pThisHyNode's current values. Need to store last good known value for each tween property, and it needs to work between states!
					// Update: This may be resolved as all nodes are "flushed" before setting properties - needs testing
					QVariant startValue;

					

					switch(iTweenProp)
					{
					case TWEENPROP_Position:
						startValue = QPointF(pThisHyNode->pos.GetX(), pThisHyNode->pos.GetY());
						break;
					case TWEENPROP_Rotation:
						startValue = pThisHyNode->rot.Get();
						break;
					case TWEENPROP_Scale:
						startValue = QPointF(pThisHyNode->scale.GetX(), pThisHyNode->scale.GetY());
						break;
					case TWEENPROP_Alpha:
						startValue = static_cast<IHyBody2d *>(pThisHyNode)->alpha.Get();
						break;

					default:
						HyGuiLog("HyEntity2d::ExtrapolateProperties - Unknown TweenProperty", LOGTYPE_Error);
						break;
					}

					QJsonObject tweenObj = propsObj[sCategory].toObject();
					previewComponentRef.m_TweenInfo[iTweenProp].Set(iFrame, tweenObj, startValue);
				}
			}
		} // IsFixture != true

		IEditModeModel *pEditModel = nullptr;
		if(pEntityTreeItemData)
			pEditModel = pEntityTreeItemData->GetEditModel();

		switch(eItemType)
		{
		case ITEM_None:		// 'ITEM_None' is passed for the main entity root node
		case ITEM_Entity:	// 'ITEM_Entity' is passed when this is a sub-entity (NOTE: sub-entity timeline events are handled above)
			break;

		case ITEM_TileMap:
			if(propsObj.contains("Tile Map"))
			{
				QJsonObject tileMapObj = propsObj["Tile Map"].toObject();
				if(tileMapObj.contains("Data"))
					pEditModel->Deserialize(bIsActiveEditModeItem, tileMapObj["Data"].toObject());
				if(tileMapObj.contains("Grid Size"))
				{
					QJsonArray gridSizeArray = tileMapObj["Grid Size"].toArray();
					if(gridSizeArray.size() == 2)
						static_cast<TileMapModel *>(pEditModel)->SetCellDimensions(glm::ivec2(gridSizeArray[0].toInt(), gridSizeArray[1].toInt()));
				}
				if(tileMapObj.contains("Layout"))
					static_cast<TileMapModel *>(pEditModel)->SetLayout(HyGlobal::GetTileMapLayoutFromString(tileMapObj["Layout"].toString()));
			}
			break;

		case ITEM_PrimNode:
			break;

		case ITEM_PrimLayer:
			if(propsObj.contains("Primitive Layer"))
			{
				QJsonObject primitiveObj = propsObj["Primitive Layer"].toObject();
				if(primitiveObj.contains("Data"))
					pEditModel->Deserialize(bIsActiveEditModeItem, primitiveObj["Data"].toObject());
				if(primitiveObj.contains("Offset"))
				{
					QJsonArray offsetArray = primitiveObj["Offset"].toArray();
					if(offsetArray.size() == 2)
						static_cast<VectorModel *>(pEditModel)->SetOffset(glm::vec2(offsetArray[0].toDouble(), offsetArray[1].toDouble()));
				}
				if(primitiveObj.contains("Visible"))
					static_cast<VectorModel *>(pEditModel)->SetVisible(primitiveObj["Visible"].toBool());
				if(primitiveObj.contains("Color"))
				{
					QJsonArray colorArray = primitiveObj["Color"].toArray();
					static_cast<VectorModel *>(pEditModel)->SetColor(HyColor(colorArray[0].toInt(), colorArray[1].toInt(), colorArray[2].toInt()));
				}
				if(primitiveObj.contains("Alpha"))
					static_cast<VectorModel *>(pEditModel)->SetAlpha(primitiveObj["Alpha"].toDouble());
			}
			break;
		
		case ITEM_ShapeFixture:
			if(propsObj.contains("Shape"))
			{
				QJsonObject shapeObj = propsObj["Shape"].toObject();

				QList<float> floatList;
				if(shapeObj.contains("Data"))
					pEditModel->Deserialize(bIsActiveEditModeItem, shapeObj["Data"].toObject());
			}
			break;

		case ITEM_ChainFixture:
			if(propsObj.contains("Chain"))
			{
				QJsonObject chainObj = propsObj["Chain"].toObject();
				if(chainObj.contains("Data"))
					pEditModel->Deserialize(bIsActiveEditModeItem, chainObj["Data"].toObject());
			}
			break;

		case ITEM_PointFixture:
			if(propsObj.contains("Point"))
			{
				QJsonObject pointObj = propsObj["Point"].toObject();
				if(pointObj.contains("Data"))
					pEditModel->Deserialize(bIsActiveEditModeItem, pointObj["Data"].toObject());
			}
			break;

		case ITEM_ActorMover:
			break;

		case ITEM_Text:
			if(propsObj.contains("Text"))
			{
				QJsonObject textObj = propsObj["Text"].toObject();

				if(textObj.contains("State"))
					pThisHyNode->SetState(textObj["State"].toInt());

				HyText2d *pTextNode = static_cast<HyText2d *>(pThisHyNode);

				// Apply all text properties before the style, so the ShapeCtrl can properly calculate itself within ShapeCtrl::SetAsText()
				if(textObj.contains("Text"))
					pTextNode->SetText(textObj["Text"].toString().toStdString());
				if(textObj.contains("Alignment"))
					pTextNode->SetAlignment(HyGlobal::GetAlignmentFromString(textObj["Alignment"].toString()));
				if(textObj.contains("Monospaced Digits"))
					pTextNode->SetMonospacedDigits(textObj["Monospaced Digits"].toBool());
				if(textObj.contains("Text Indent"))
					pTextNode->SetTextIndent(textObj["Text Indent"].toInt());

				// Apply the style and call ShapeCtrl::SetAsText()
				if(textObj.contains("Style"))
				{
					HyTextType eTextStyle = HyGlobal::GetTextTypeFromString(textObj["Style"].toString());
					if(eTextStyle == HYTEXT_Line)
					{
						if(pTextNode->IsLine() == false)
							pTextNode->SetAsLine();
					}
					else if(eTextStyle == HYTEXT_Vertical)
					{
						if(pTextNode->IsVertical() == false)
							pTextNode->SetAsVertical();
					}
					else
					{
						if(textObj.contains("Style Dimensions"))
						{
							glm::vec2 vStyleSize;
							QJsonArray styleDimensionsArray = textObj["Style Dimensions"].toArray();
							if(styleDimensionsArray.size() == 2)
								HySetVec(vStyleSize, styleDimensionsArray[0].toDouble(), styleDimensionsArray[1].toDouble());
							else
								HyGuiLog("Invalid 'Style Dimensions' array size", LOGTYPE_Error);

							if(eTextStyle == HYTEXT_Column)
							{
								if(pTextNode->IsColumn() == false || vStyleSize.x != pTextNode->GetTextBoxDimensions().x)
									pTextNode->SetAsColumn(vStyleSize.x);
							}
							else if(eTextStyle == HYTEXT_Box)
							{
								if(pTextNode->IsBox() == false ||
									vStyleSize.x != pTextNode->GetTextBoxDimensions().x ||
									vStyleSize.y != pTextNode->GetTextBoxDimensions().y)
								{
									pTextNode->SetAsBox(vStyleSize.x, vStyleSize.y, false); // TODO: Add ability to set vertical alignment
								}
							}
							else if(eTextStyle == HYTEXT_ScaleBox)
							{
								if(pTextNode->IsScaleBox() == false ||
									vStyleSize.x != pTextNode->GetTextBoxDimensions().x ||
									vStyleSize.y != pTextNode->GetTextBoxDimensions().y)
								{
									pTextNode->SetAsScaleBox(vStyleSize.x, vStyleSize.y, true); // TODO: Add ability to set vertical alignment
								}
							}
						}
					}
				}
			}
			break;

		case ITEM_Sprite:
			// If the state was changed on this frame 'iFrame', it was already applied to pThisNode above in "Common", "State"
			if(propsObj.contains("Sprite"))
			{
				QJsonObject spriteObj = propsObj["Sprite"].toObject();

				if(spriteObj.contains("State"))
				{
					if(pThisHyNode->SetState(spriteObj["State"].toInt()))
						previewComponentRef.m_SpriteInfo = EntityPreviewComponent::LastKnownSpriteInfo(iFrame, -1, false, previewComponentRef.m_SpriteInfo.m_bPaused);
				}

				// Set the sprite to the last known anim info, and let it "naturally" AdvanceAnim() to frame 'iFrame'
				if(previewComponentRef.m_SpriteInfo.m_iSpriteFrame == -1)
					static_cast<HySprite2d *>(pThisHyNode)->SetAnimCtrl(HYANIMCTRL_Reset);
				else
				{
					static_cast<HySprite2d *>(pThisHyNode)->SetFrame(previewComponentRef.m_SpriteInfo.m_iSpriteFrame);
					static_cast<HySprite2d *>(pThisHyNode)->SetAnimInBouncePhase(previewComponentRef.m_SpriteInfo.m_bBouncePhase);
				}

				if(previewComponentRef.m_SpriteInfo.m_bPaused == false)
					static_cast<HySprite2d *>(pThisHyNode)->AdvanceAnim((iFrame - previewComponentRef.m_SpriteInfo.m_iEntityFrame) * fFRAME_DURATION);

				// Update the last known anim info after AdvanceAnim()
				previewComponentRef.m_SpriteInfo.m_iSpriteFrame = static_cast<HySprite2d *>(pThisHyNode)->GetFrame();
				previewComponentRef.m_SpriteInfo.m_iEntityFrame = iFrame;
				previewComponentRef.m_SpriteInfo.m_bBouncePhase = static_cast<HySprite2d *>(pThisHyNode)->IsAnimInBouncePhase();

				
				if(spriteObj.contains("Frame"))
					static_cast<HySprite2d *>(pThisHyNode)->SetFrame(spriteObj["Frame"].toInt());
				if(spriteObj.contains("Anim Rate"))
					static_cast<HySprite2d *>(pThisHyNode)->SetAnimRate(spriteObj["Anim Rate"].toDouble());
				if(spriteObj.contains("Anim Loop"))
					static_cast<HySprite2d *>(pThisHyNode)->SetAnimCtrl(spriteObj["Anim Loop"].toBool() ? HYANIMCTRL_Loop : HYANIMCTRL_DontLoop);
				if(spriteObj.contains("Anim Reverse"))
					static_cast<HySprite2d *>(pThisHyNode)->SetAnimCtrl(spriteObj["Anim Reverse"].toBool() ? HYANIMCTRL_Reverse : HYANIMCTRL_DontReverse);
				if(spriteObj.contains("Anim Bounce"))
					static_cast<HySprite2d *>(pThisHyNode)->SetAnimCtrl(spriteObj["Anim Bounce"].toBool() ? HYANIMCTRL_Bounce : HYANIMCTRL_DontBounce);
				if(spriteObj.contains("Texture Tiling"))
				{
					QJsonArray textureTilingArray = spriteObj["Texture Tiling"].toArray();
					static_cast<HySprite2d *>(pThisHyNode)->SetTextureTiling(glm::vec2(textureTilingArray[0].toDouble(), textureTilingArray[1].toDouble()));
				}

				// Store whether the animation is paused, so we don't AdvanceAnim()
				if(spriteObj.contains("Anim Pause"))
					previewComponentRef.m_SpriteInfo.m_bPaused = spriteObj["Anim Pause"].toBool();

				// Update again to get the above properties of this frame
				previewComponentRef.m_SpriteInfo.m_iSpriteFrame = static_cast<HySprite2d *>(pThisHyNode)->GetFrame();
				previewComponentRef.m_SpriteInfo.m_bBouncePhase = static_cast<HySprite2d *>(pThisHyNode)->IsAnimInBouncePhase();
			}
			break;

		case ITEM_AtlasFrame:
			if(propsObj.contains("Textured Quad"))
			{
				QJsonObject texturedQuadObj = propsObj["Textured Quad"].toObject();
				if(texturedQuadObj.contains("Texture Tiling"))
				{
					QJsonArray textureTilingArray = texturedQuadObj["Texture Tiling"].toArray();
					static_cast<HyTexturedQuad2d *>(pThisHyNode)->SetTextureTiling(glm::vec2(textureTilingArray[0].toDouble(), textureTilingArray[1].toDouble()));
				}
			}
			break;

		case ITEM_UiLayout:
			if(propsObj.contains("Layout"))
			{
				EntityDraw *pEntityDraw = static_cast<EntityDraw *>(pEntityTreeItemData->GetEntityModel().GetItem().GetDraw());
				HyGui *pHyGui = static_cast<HyGui *>(pEntityDraw->GetRootEntity());

				QUuid layoutUuid = pEntityTreeItemData->GetThisUuid();
				HyLayoutHandle hCurHandle = pEntityTreeItemData->GetEntityModel().GetTreeModel().GetGuiHandle(layoutUuid);

				QJsonObject layoutObj = propsObj["Layout"].toObject();
				if(layoutObj.contains("Reverse"))
					pHyGui->SetLayoutReverseOrder(layoutObj["Reverse"].toBool(), hCurHandle);
				if(layoutObj.contains("Margins"))
				{
					QJsonArray marginArray = layoutObj["Margins"].toArray();
					pHyGui->SetLayoutMargins(HyMargins<uint16>(marginArray[0].toInt(), marginArray[1].toInt(), marginArray[2].toInt(), marginArray[3].toInt()), hCurHandle);
				}
				if(layoutObj.contains("Widget Spacing"))
					pHyGui->SetLayoutWidgetSpacing(layoutObj["Widget Spacing"].toInt(), hCurHandle);

				//pHyGui->CalculateLayoutDebugBox(*static_cast<HyPrimitive2d *>(pThisHyNode), HyEngine::Window().GetCamera2d(0));
			}
			break;

		case ITEM_UiSpacer:
			if(propsObj.contains("Spacer"))
			{
				EntityDraw *pEntityDraw = static_cast<EntityDraw *>(pEntityTreeItemData->GetEntityModel().GetItem().GetDraw());
				HyGui *pHyGui = static_cast<HyGui *>(pEntityDraw->GetRootEntity());

				HySpacerHandle hCurHandle = pEntityTreeItemData->GetEntityModel().GetTreeModel().GetGuiHandle(pEntityTreeItemData->GetThisUuid());

				QJsonObject spacerObj = propsObj["Spacer"].toObject();
				if(spacerObj.contains("Size Policy"))
				{
					pHyGui->SetSpacerSizePolicy(hCurHandle, HyGlobal::GetSizePolicyFromString(spacerObj["Size Policy"].toString()));
				}
				if(spacerObj.contains("Size"))
				{
					pHyGui->SetSpacerSize(hCurHandle, spacerObj["Size"].toInt());
				}
			}
			break;

		case ITEM_UiLabel:
		case ITEM_UiRichLabel:
		case ITEM_UiButton:
		case ITEM_UiRackMeter:
		case ITEM_UiBarMeter:
		case ITEM_UiCheckBox:
		case ITEM_UiRadioButton:
		case ITEM_UiTextField:
		case ITEM_UiComboBox:
		case ITEM_UiSlider:
			if(propsObj.contains("Widget"))
			{
				QJsonObject widgetObj = propsObj["Widget"].toObject();

				if(widgetObj.contains("Enabled"))
					static_cast<IHyWidget *>(pThisHyNode)->SetEnabled(widgetObj["Enabled"].toBool());
				if(widgetObj.contains("KB Focus Allowed"))
					static_cast<IHyWidget *>(pThisHyNode)->SetKeyboardFocusAllowed(widgetObj["KB Focus Allowed"].toBool());
				if(widgetObj.contains("Highlighted"))
					static_cast<IHyWidget *>(pThisHyNode)->SetHighlighted(widgetObj["Highlighted"].toBool());
				if(widgetObj.contains("Hide Disabled"))
					static_cast<IHyWidget *>(pThisHyNode)->SetHideDisabled(widgetObj["Hide Disabled"].toBool());
				if(widgetObj.contains("Hide Hover State"))
					static_cast<IHyWidget *>(pThisHyNode)->SetHideHoverState(widgetObj["Hide Hover State"].toBool());
				if(widgetObj.contains("Hide Down State"))
					static_cast<IHyWidget *>(pThisHyNode)->SetHideDownState(widgetObj["Hide Down State"].toBool());
				if(widgetObj.contains("Hide Highlighted"))
					static_cast<IHyWidget *>(pThisHyNode)->SetHideHighlighted(widgetObj["Hide Highlighted"].toBool());
				if(widgetObj.contains("Horizontal Policy"))
					static_cast<IHyWidget *>(pThisHyNode)->SetHorizontalPolicy(HyGlobal::GetSizePolicyFromString(widgetObj["Horizontal Policy"].toString()));
				if(widgetObj.contains("Vertical Policy"))
					static_cast<IHyWidget *>(pThisHyNode)->SetVerticalPolicy(HyGlobal::GetSizePolicyFromString(widgetObj["Vertical Policy"].toString()));
				if(widgetObj.contains("Lock Proportions"))
					static_cast<IHyWidget *>(pThisHyNode)->SetLockedProportions(widgetObj["Lock Proportions"].toBool());
				if(widgetObj.contains("Min Size"))
				{
					QJsonArray minSizeArray = widgetObj["Min Size"].toArray();
					static_cast<IHyWidget *>(pThisHyNode)->SetMinSize(minSizeArray[0].toInt(), minSizeArray[1].toInt());
				}
				if(widgetObj.contains("Max Size"))
				{
					QJsonArray maxSizeArray = widgetObj["Max Size"].toArray();
					static_cast<IHyWidget *>(pThisHyNode)->SetMaxSize(maxSizeArray[0].toInt(), maxSizeArray[1].toInt());
				}
			}
			if(propsObj.contains("Panel"))
			{
				QJsonObject panelObj = propsObj["Panel"].toObject();

				if(panelObj.contains("Setup"))
				{
					QJsonObject setupObj = panelObj["Setup"].toObject();

					QUuid panelNodeUuid;
					HyPanelInit panelInit = DlgSetUiPanel::DeserializePanelInit(setupObj, panelNodeUuid);
					static_cast<HyLabel *>(pThisHyNode)->Setup(panelInit);

					previewComponentRef.m_CurrentWidgetPanelNodeUuid = QUuid(setupObj["nodeUuid"].toString());
					TreeModelItemData *pItemData = projectRef.FindItemData(previewComponentRef.m_CurrentWidgetPanelNodeUuid);
					if(pItemData && pItemData->IsProjectItemData())
					{
						ProjectItemData *pReferencedProjItemData = static_cast<ProjectItemData *>(pItemData);

						FileDataPair fileDataPair;
						pReferencedProjItemData->GetSavedFileData(fileDataPair);

						QByteArray src = JsonValueToSrc(fileDataPair.m_Data);
						HyJsonDoc itemDataDoc;
						if(itemDataDoc.ParseInsitu(src.data()).HasParseError())
							HyGuiLog("ExtrapolateProperties() - failed to parse HyPanel node file data", LOGTYPE_Error);
						static_cast<HyLabel *>(pThisHyNode)->panel.GuiOverridePanelNodeData(panelInit.m_eNodeType, itemDataDoc.GetObject(), true, static_cast<HyEntity2d *>(pThisHyNode));
					}
				}
				if(panelObj.contains("Visible"))
					static_cast<HyLabel *>(pThisHyNode)->panel.SetVisible(panelObj["Visible"].toBool());
				if(panelObj.contains("Alpha") && static_cast<HyLabel *>(pThisHyNode)->panel.Alpha())
					static_cast<HyLabel *>(pThisHyNode)->panel.Alpha()->Set(panelObj["Alpha"].toDouble());
				if(panelObj.contains("Bar Setup"))
				{
					QJsonObject barSetupObj = panelObj["Bar Setup"].toObject();

					HyPanelInit barPanelInit;
					barPanelInit.m_eNodeType = HyGlobal::ConvertItemType(HyGlobal::GetTypeFromString(barSetupObj["nodeType"].toString()));
					barPanelInit.m_fWidth = barSetupObj["width"].toDouble(0.0);
					barPanelInit.m_fHeight = barSetupObj["height"].toDouble(0.0);
					barPanelInit.m_NodePath.Set("");
					barPanelInit.m_fStrokeSize = barSetupObj["strokeSize"].toDouble();
					barPanelInit.m_PanelColor = HyColor(barSetupObj["panelColor"].toInt());
					barPanelInit.m_StrokeColor = HyColor(barSetupObj["strokeColor"].toInt());
					barPanelInit.m_TertiaryColor = HyColor(barSetupObj["tertiaryColor"].toInt());
					static_cast<HyBarMeter *>(pThisHyNode)->SetupBar(barPanelInit);

					previewComponentRef.m_CurrentWidgetBarPanelNodeUuid = QUuid(barSetupObj["nodeUuid"].toString());
					TreeModelItemData *pBarItemData = projectRef.FindItemData(previewComponentRef.m_CurrentWidgetBarPanelNodeUuid);
					if(pBarItemData && pBarItemData->IsProjectItemData())
					{
						ProjectItemData *pReferencedProjItemData = static_cast<ProjectItemData *>(pBarItemData);

						FileDataPair fileDataPair;
						pReferencedProjItemData->GetSavedFileData(fileDataPair);

						QByteArray src = JsonValueToSrc(fileDataPair.m_Data);
						HyJsonDoc itemDataDoc;
						if(itemDataDoc.ParseInsitu(src.data()).HasParseError())
							HyGuiLog("ExtrapolateProperties() - HyBarMeter failed to parse its panel node file data", LOGTYPE_Error);
						static_cast<HyBarMeter *>(pThisHyNode)->GuiOverrideBarNodeData(barPanelInit.m_eNodeType, itemDataDoc.GetObject(), true);
					}
				}
				if(panelObj.contains("Bar Offset"))
				{
					QJsonArray barOffsetArray = panelObj["Bar Offset"].toArray();
					static_cast<HyBarMeter *>(pThisHyNode)->SetBarOffset(barOffsetArray[0].toInt(), barOffsetArray[1].toInt());
				}
				if(panelObj.contains("Bar Vertical"))
					static_cast<HyBarMeter *>(pThisHyNode)->SetVertical(panelObj["Bar Vertical"].toBool());
				if(panelObj.contains("Bar Inverted"))
					static_cast<HyBarMeter *>(pThisHyNode)->SetInverted(panelObj["Bar Inverted"].toBool());
				if(panelObj.contains("Bar Stretched"))
					static_cast<HyBarMeter *>(pThisHyNode)->SetBarStreteched(panelObj["Bar Stretched"].toBool());
				//if(panelObj.contains("Bar Under Panel"))
				//	static_cast<HyBarMeter *>(pThisHyNode)->SetBarUnderPanel(panelObj["Bar Under Panel"].toBool());
			}
			if(propsObj.contains("Label"))
			{
				QJsonObject labelObj = propsObj["Label"].toObject();

				if(labelObj.contains("Text"))
					static_cast<HyLabel *>(pThisHyNode)->SetText(labelObj["Text"].toString().toStdString());
				if(labelObj.contains("Text Item"))
				{
					previewComponentRef.m_CurrentWidgetTextNodeUuid = QUuid(labelObj["Text Item"].toString());
					TreeModelItemData *pTextItemData = projectRef.FindItemData(previewComponentRef.m_CurrentWidgetTextNodeUuid);
					if(pTextItemData && pTextItemData->IsProjectItemData())
					{
						ProjectItemData *pReferencedProjItemData = static_cast<ProjectItemData *>(pTextItemData);
						static_cast<HyLabel *>(pThisHyNode)->Setup(HyUiTextInit(HyNodePath(pReferencedProjItemData->GetName(true).toStdString().c_str())));
						//static_cast<HyLabel *>(pThisHyNode)->Load();

						FileDataPair fileDataPair;
						pReferencedProjItemData->GetSavedFileData(fileDataPair);

						QByteArray src = JsonValueToSrc(fileDataPair.m_Data);
						HyJsonDoc itemDataDoc;
						if(itemDataDoc.ParseInsitu(src.data()).HasParseError())
							HyGuiLog("ExtrapolateProperties() - Label failed to parse its text node file data", LOGTYPE_Error);
						static_cast<HyLabel *>(pThisHyNode)->GuiOverrideTextNodeData(itemDataDoc.GetObject(), false);
						static_cast<HyLabel *>(pThisHyNode)->Load();

						// Also register this HyText with EntityDraw in order to avoid unloading/reloading the text's sub-atlas (when this item gets flushed)
						EntityDraw *pEntityDraw = static_cast<EntityDraw *>(pEntityTreeItemData->GetEntityModel().GetItem().GetDraw());
						if(pEntityDraw == nullptr)
							HyGuiLog("ExtrapolateProperties() - failed to get EntityDraw from EntityModel for registering HyLabel's text atlas", LOGTYPE_Error);
						pEntityDraw->RegisterWidgetText(previewComponentRef.m_CurrentWidgetTextNodeUuid, itemDataDoc.GetObject());
					}
				}
				if(labelObj.contains("Margins"))
				{
					QJsonArray marginArray = labelObj["Margins"].toArray();
					static_cast<HyLabel *>(pThisHyNode)->SetTextMargins(HyMargins<float>(marginArray[0].toDouble(), marginArray[1].toDouble(), marginArray[2].toDouble(), marginArray[3].toDouble()));
				}
				if(labelObj.contains("Style"))
				{
					HyTextType eTextStyle = HyGlobal::GetTextTypeFromString(labelObj["Style"].toString());
					switch(eTextStyle)
					{
					case HYTEXT_Line:
						if(static_cast<HyLabel *>(pThisHyNode)->IsLine() == false)
							static_cast<HyLabel *>(pThisHyNode)->SetAsLine();
						break;

					case HYTEXT_Vertical:
						if(static_cast<HyLabel *>(pThisHyNode)->IsVertical() == false)
							static_cast<HyLabel *>(pThisHyNode)->SetAsVertical();
						break;

					case HYTEXT_Column:
						if(static_cast<HyLabel *>(pThisHyNode)->IsColumn() == false)
							static_cast<HyLabel *>(pThisHyNode)->SetAsColumn();
						break;

					case HYTEXT_Box:
						if(static_cast<HyLabel *>(pThisHyNode)->IsBox() == false)
							static_cast<HyLabel *>(pThisHyNode)->SetAsBox(); // TODO: Add ability to set vertical alignment
						break;

					case HYTEXT_ScaleBox:
						if(static_cast<HyLabel *>(pThisHyNode)->IsScaleBox() == false)
							static_cast<HyLabel *>(pThisHyNode)->SetAsScaleBox(); // TODO: Add ability to set vertical alignment
						break;
					}
				}
				if(labelObj.contains("Text Visible"))
					static_cast<HyLabel *>(pThisHyNode)->SetTextVisible(labelObj["Text Visible"].toBool());
				if(labelObj.contains("Alignment"))
					static_cast<HyLabel *>(pThisHyNode)->SetAlignment(HyGlobal::GetAlignmentFromString(labelObj["Alignment"].toString()));
				if(labelObj.contains("Monospaced Digits"))
					static_cast<HyLabel *>(pThisHyNode)->SetMonospacedDigits(labelObj["Monospaced Digits"].toBool());
			}
			if(propsObj.contains("Button"))
			{
				QJsonObject buttonObj = propsObj["Button"].toObject();
				if(buttonObj.contains("Checked"))
					static_cast<HyButton *>(pThisHyNode)->SetChecked(buttonObj["Checked"].toBool());
			}
			if(propsObj.contains("Rack Meter"))
			{
				QJsonObject rackMeterObj = propsObj["Rack Meter"].toObject();

				if(rackMeterObj.contains("Set Value"))
					static_cast<HyRackMeter *>(pThisHyNode)->SetValue(rackMeterObj["Set Value"].toInt(), 0.0f);
				if(rackMeterObj.contains("Show As Cash"))
					static_cast<HyRackMeter *>(pThisHyNode)->ShowAsCash(rackMeterObj["Show As Cash"].toBool());
				if(rackMeterObj.contains("Spinning Digits"))
					static_cast<HyRackMeter *>(pThisHyNode)->SetAsSpinningMeter(rackMeterObj["Spinning Digits"].toBool());
				if(rackMeterObj.contains("Number Formatting"))
					static_cast<HyRackMeter *>(pThisHyNode)->SetNumFormat(HyNumberFormat(rackMeterObj["Number Formatting"].toInteger()));
			}
			if(propsObj.contains("Bar Meter"))
			{
				QJsonObject barMeterObj = propsObj["Bar Meter"].toObject();

				if(barMeterObj.contains("Min Value"))
					static_cast<HyBarMeter *>(pThisHyNode)->SetMinimum(barMeterObj["Min Value"].toInt());
				if(barMeterObj.contains("Max Value"))
					static_cast<HyBarMeter *>(pThisHyNode)->SetMaximum(barMeterObj["Max Value"].toInt());
				if(barMeterObj.contains("Value"))
					static_cast<HyBarMeter *>(pThisHyNode)->SetValue(barMeterObj["Value"].toInt(), 0.0f);
				if(barMeterObj.contains("Number Formatting"))
					static_cast<HyBarMeter *>(pThisHyNode)->SetNumFormat(HyNumberFormat(barMeterObj["Number Formatting"].toInteger()));
			}
			if(propsObj.contains("Slider"))
			{
				QJsonObject sliderObj = propsObj["Slider"].toObject();

				if(sliderObj.contains("Value"))
					static_cast<HySlider *>(pThisHyNode)->SetValue(sliderObj["Value"].toInt());
				if(sliderObj.contains("Vertical"))
					static_cast<HySlider *>(pThisHyNode)->SetOrientation(sliderObj["Vertical"].toBool() ? HYORIENT_Vertical : HYORIENT_Horizontal);
			}
			break;

		default:
			HyGuiLog(QString("ExtrapolateProperties() - unsupported type: ") % HyGlobal::ItemName(eItemType, false), LOGTYPE_Error);
			break;
		}

		// Lastly, if this is a sub-entity, determine if the timeline is changing based on properties this frame
		if(eItemType == ITEM_Entity &&
			propsObj.contains("Timeline") &&
			static_cast<SubEntity *>(pThisHyNode)->TimelineEvent(iFrame, propsObj["Timeline"].toObject()))
		{
			return; // This indicates we need to re-extrapolate, from this point on but with a newly merged sub-entity's timeline
		}
	} // For Loop - keyFrameMapRef.keys()

	// Extrapolate any remaining time to iDESTINATION_FRAME
	// SPRITE ANIMS
	if(eItemType == ITEM_Sprite)
	{
		if(previewComponentRef.m_SpriteInfo.m_iSpriteFrame == -1)
			static_cast<HySprite2d *>(pThisHyNode)->SetAnimCtrl(HYANIMCTRL_Reset);
		else
		{
			static_cast<HySprite2d *>(pThisHyNode)->SetFrame(previewComponentRef.m_SpriteInfo.m_iSpriteFrame);
			static_cast<HySprite2d *>(pThisHyNode)->SetAnimInBouncePhase(previewComponentRef.m_SpriteInfo.m_bBouncePhase);
		}

		if(previewComponentRef.m_SpriteInfo.m_bPaused == false)
			static_cast<HySprite2d *>(pThisHyNode)->AdvanceAnim((iDESTINATION_FRAME - previewComponentRef.m_SpriteInfo.m_iEntityFrame) * fFRAME_DURATION);
	}

	// TWEENS
	for(int iTweenProp = 0; iTweenProp < NUM_TWEENPROPS; ++iTweenProp)
	{
		if(previewComponentRef.m_TweenInfo[iTweenProp].IsActive())
			previewComponentRef.m_TweenInfo[iTweenProp].ExtrapolateIntoNode(pThisHyNode, iDESTINATION_FRAME, fFRAME_DURATION);
	}
}
