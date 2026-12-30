/**************************************************************************
*	EntityTreeItemData.cpp
*
*	Harmony Engine - HyEditor
*	Copyright (c) 2023 Jason Knobler
*
*	GPL/LGPL License:
*	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
*************************************************************************/
#include "Global.h"
#include "EntityTreeItemData.h"
#include "EntityModel.h"
#include "Project.h"
#include "EntityUndoCmds.h"
#include "VectorModel.h"
#include "TileMapModel.h"

#include <QVariant>
#include <QStack>


EntityPropertiesTreeModel::EntityPropertiesTreeModel(ProjectItemData &projItemRef, QUndoStack *pUndoStack, int iStateIndex, QVariant subState, QObject *pParent /*= nullptr*/) :
	PropertiesTreeModel(&projItemRef, pUndoStack, iStateIndex, subState, pParent)
{
}

/*virtual*/ EntityPropertiesTreeModel::~EntityPropertiesTreeModel()
{ }

/*virtual*/ QUndoCommand *EntityPropertiesTreeModel::AllocateUndoCmd(const QModelIndex &index, const QVariant &newData) /*override*/
{
	if(index.column() == PROPERTIESCOLUMN_Value && GetIndexDefinition(index).eType == PROPERTIESTYPE_ShapeData)
	{
		int iStateIndex = m_pProjItemData->GetWidget()->GetCurStateIndex();
		EntityDopeSheetScene &dopeSheetSceneRef = static_cast<EntityStateData *>(m_pProjItemData->GetWidget()->GetCurStateData())->GetDopeSheetScene();
		int iFrameIndex = dopeSheetSceneRef.GetCurrentFrame();
		QString sUndoText = "Changed Shape's Data";

		EntityTreeItemData *pTreeItemData = GetIndexDefinition(index).delegateBuilder.value<EntityTreeItemData *>();
		QPair<QString, QString> catPropPair = GetCatPropPairName(index);
		return new EntityUndoCmd_EditModelData(sUndoText, *m_pProjItemData, iStateIndex, iFrameIndex, pTreeItemData, newData.toJsonObject(), catPropPair.first, catPropPair.second);
	}
	else
		return new EntityUndoCmd_PropertyModified(this, index, newData);
}

EntityPropertiesTreeMultiModel::EntityPropertiesTreeMultiModel(ProjectItemData &projItemRef, QUndoStack *pUndoStack, int iStateIndex, QVariant subState, QList<PropertiesTreeModel *> multiModelList, QObject *pParent /*= nullptr*/) :
	PropertiesTreeMultiModel(&projItemRef, pUndoStack, iStateIndex, subState, multiModelList, pParent)
{
}

/*virtual*/ EntityPropertiesTreeMultiModel::~EntityPropertiesTreeMultiModel()
{ }

/*virtual*/ QUndoCommand *EntityPropertiesTreeMultiModel::AllocateUndoCmd(const QModelIndex &index, const QVariant &newData) /*override*/
{
	return new EntityUndoCmd_PropertyModified(this, index, newData);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

EntityTreeItemData::EntityTreeItemData(EntityModel &entityModelRef, EntityItemDeclarationType eDeclarationType, QString sCodeName, ItemType eItemType, EntityItemType eEntType, QUuid uuidOfReferencedItem, QUuid uuidOfThis) :
	TreeModelItemData(eItemType, uuidOfThis, sCodeName),
	m_EntityModelRef(entityModelRef),
	m_eEntType(eEntType),
	m_pPropertiesModel(nullptr),
	m_pEditModel(nullptr),
	m_eDeclarationType(eDeclarationType),
	m_ReferencedItemUuid(uuidOfReferencedItem),
	m_bIsLocked(false),
	m_bIsSelected(false),
	m_bIsDopeExpanded(true),
	m_PreviewComponent()
{
	QVariant ptrVariant;
	ptrVariant.setValue<TreeModelItemData *>(this);
	m_pPropertiesModel = new EntityPropertiesTreeModel(entityModelRef.GetItem(), entityModelRef.GetItem().GetUndoStack(), -1, ptrVariant, this);

	if(m_eEntType == ENTTYPE_Root || m_eEntType == ENTTYPE_FusedItem || m_eEntType == ENTTYPE_Item || m_eEntType == ENTTYPE_SubItem || m_eEntType == ENTTYPE_ArrayItem)
		InitalizePropertyModel();
}

EntityTreeItemData::EntityTreeItemData(EntityModel &entityModelRef, QJsonObject descObj, EntityItemType eEntType) :
	TreeModelItemData(HyGlobal::GetTypeFromString(descObj["itemType"].toString()), QUuid(descObj["UUID"].toString()), descObj["codeName"].toString()),
	m_EntityModelRef(entityModelRef),
	m_eEntType(eEntType),
	m_pPropertiesModel(nullptr),
	m_pEditModel(nullptr),
	m_eDeclarationType(HyGlobal::GetEntityDeclType(descObj["declarationType"].toString())),
	m_ReferencedItemUuid(descObj["itemUUID"].toString()),
	m_bIsLocked(descObj["isLocked"].toBool(false)),
	m_bIsSelected(descObj["isSelected"].toBool(false)),
	m_bIsDopeExpanded(descObj["isDopeExpanded"].toBool(true)),
	m_PreviewComponent()
{
	QVariant ptrVariant;
	ptrVariant.setValue<TreeModelItemData *>(this);
	m_pPropertiesModel = new EntityPropertiesTreeModel(entityModelRef.GetItem(), entityModelRef.GetItem().GetUndoStack(), -1, ptrVariant, this);

	InitalizePropertyModel();
}

/*virtual*/ EntityTreeItemData::~EntityTreeItemData()
{
	delete m_pEditModel;
	delete m_pPropertiesModel;
}

bool EntityTreeItemData::IsSelectable() const
{
	return m_bIsLocked == false;
}

bool EntityTreeItemData::IsEditable() const
{
	return m_pEditModel != nullptr && m_bIsLocked == false;
}

void EntityTreeItemData::SetLocked(bool bIsLocked)
{
	m_bIsLocked = bIsLocked;
	m_bIsSelected = IsSelectable() ? m_bIsSelected : false;
}

EntityItemType EntityTreeItemData::GetEntType() const
{
	return m_eEntType;
}

QString EntityTreeItemData::GetHyNodeTypeName(bool bIncludeNamespace) const
{
	switch(m_eTYPE)
	{
	case ITEM_TileMap:			return "HyTileMapLayer";
	case ITEM_PrimNode:			return "HyPrimitive2d";
	case ITEM_Audio:			return "HyAudio2d";
	case ITEM_Text:				return "HyText2d";
	case ITEM_Spine:			return "HySpine2d";
	case ITEM_Sprite:			return "HySprite2d";
	case ITEM_AtlasFrame:		return "HyTexturedQuad2d";
	case ITEM_ShapeFixture: 	return "HyShape2d";
	case ITEM_ChainFixture: 	return "HyChain2d";
	case ITEM_PointFixture:		return "glm::vec2";
	case ITEM_SubEntity: {
		QUuid referencedItemUuid = GetReferencedItemUuid();
		ProjectItemData *pReferencedItemData = static_cast<ProjectItemData *>(m_EntityModelRef.GetItem().GetProject().FindItemData(referencedItemUuid));
		if(pReferencedItemData == nullptr)
			HyGuiLog("Could not find referenced item data from Sub-Entity's UUID: " + referencedItemUuid.toString(), LOGTYPE_Error);

		if(bIncludeNamespace)
			return "hy::" + pReferencedItemData->GetName(false);
		else
			return pReferencedItemData->GetName(false);
	}

	case ITEM_UiLabel:			return "HyLabel";
	case ITEM_UiRichLabel:		return "HyRichLabel";
	case ITEM_UiButton:			return "HyButton";
	case ITEM_UiRackMeter:		return "HyRackMeter";
	case ITEM_UiBarMeter:		return "HyBarMeter";
	case ITEM_UiCheckBox:		return "HyCheckBox";
	case ITEM_UiRadioButton:	return "HyRadioButton";
	case ITEM_UiTextField:		return "HyTextField";
	case ITEM_UiComboBox:		return "HyComboBox";
	case ITEM_UiSlider:			return "HySlider";

	case ITEM_UiLayout:
	case ITEM_UiSpacer:
	case ITEM_SoundClip:
	case ITEM_Model:
	case ITEM_Particles:
	default:
		HyGuiLog("EntityTreeItemData::GetHyNodeTypeName() - Unhandled item type: " % HyGlobal::ItemName(m_eTYPE, false), LOGTYPE_Error);
		break;
	}

	return QString();
}

QString EntityTreeItemData::GetCodeName() const
{
	return m_sName;
}

const QUuid &EntityTreeItemData::GetThisUuid() const
{
	return GetUuid();
}

const QUuid &EntityTreeItemData::GetReferencedItemUuid() const
{
	return m_ReferencedItemUuid;
}

void EntityTreeItemData::SetReferencedItemUuid(QUuid uuidOfReferencedItem)
{
	m_ReferencedItemUuid = uuidOfReferencedItem;
}

EntityItemDeclarationType EntityTreeItemData::GetDeclarationType() const
{
	return m_eDeclarationType;
}

EntityModel &EntityTreeItemData::GetEntityModel() const
{
	return m_EntityModelRef;
}

EntityPropertiesTreeModel &EntityTreeItemData::GetPropertiesModel() const
{
	return *m_pPropertiesModel;
}

IEditModeModel *EntityTreeItemData::GetEditModel()
{
	return m_pEditModel;
}

bool EntityTreeItemData::IsSelected() const
{
	return m_bIsSelected;
}

void EntityTreeItemData::SetSelected(bool bIsSelected)
{
	m_bIsSelected = IsSelectable() ? bIsSelected : false;
}

bool EntityTreeItemData::IsDopeExpanded() const
{
	return m_bIsDopeExpanded;
}

void EntityTreeItemData::SetDopeExpanded(bool bIsDopeExpanded)
{
	m_bIsDopeExpanded = bIsDopeExpanded;
}

bool EntityTreeItemData::IsReallocateDrawItem() const
{
	return m_PreviewComponent.m_bReallocateDrawItem;
}

void EntityTreeItemData::SetReallocateDrawItem(bool bReallocateDrawItem)
{
	m_PreviewComponent.m_bReallocateDrawItem = bReallocateDrawItem;
}

EntityPreviewComponent &EntityTreeItemData::GetPreviewComponent()
{
	return m_PreviewComponent;
}

int EntityTreeItemData::GetArrayIndex() const
{
	if(m_eEntType == ENTTYPE_ArrayItem || m_eEntType == ENTTYPE_SubItem)
	{
		QModelIndex thisIndex = m_EntityModelRef.GetTreeModel().FindIndex<EntityTreeItemData *>(const_cast<EntityTreeItemData *>(this), 0);
		if(thisIndex.isValid())
			return thisIndex.row();
		else
			HyGuiLog("EntityTreeItemData::GetArrayIndex() - Failed to find index of this array item", LOGTYPE_Error);
	}
	
	return -1;
}

int EntityTreeItemData::GetNumArrayItems() const
{
	if(m_eEntType == ENTTYPE_ArrayItem || m_eEntType == ENTTYPE_SubItem)
	{
		QModelIndex thisIndex = m_EntityModelRef.GetTreeModel().FindIndex<EntityTreeItemData *>(const_cast<EntityTreeItemData *>(this), 0);
		QModelIndex parentFolderIndex = m_EntityModelRef.GetTreeModel().parent(thisIndex);
		if(thisIndex.isValid() && parentFolderIndex.isValid())
			return m_EntityModelRef.GetTreeModel().rowCount(parentFolderIndex);
		else
			HyGuiLog("EntityTreeItemData::GetNumArrayItems() - Failed to find parent index of this array item", LOGTYPE_Error);
	}

	return -1;
}

void EntityTreeItemData::InsertJsonInfo_Desc(QJsonObject &childObjRef)
{
	// Common stuff
	childObjRef.insert("codeName", GetCodeName());
	childObjRef.insert("itemType", HyGlobal::ItemName(m_eTYPE, false));
	childObjRef.insert("UUID", GetUuid().toString(QUuid::WithoutBraces));
	childObjRef.insert("declarationType", ENTITYITEMDECLARATIONTYPE_STRINGS[m_eDeclarationType]);
	childObjRef.insert("itemUUID", m_ReferencedItemUuid.toString(QUuid::WithoutBraces));
	childObjRef.insert("isLocked", m_bIsLocked);
	childObjRef.insert("isSelected", m_bIsSelected);
	childObjRef.insert("isDopeExpanded", m_bIsDopeExpanded);
	if(m_EntityModelRef.GetCtorKeyFramesMap().contains(this))
		childObjRef.insert("ctor", m_EntityModelRef.GetCtorKeyFramesMap()[this]);
	else
		childObjRef.insert("ctor", QJsonObject());

	if(m_eTYPE == ITEM_SubEntity)
	{
		QJsonObject subEntChildrenUuidMapObj;
		QModelIndex subEntityIndex = GetEntityModel().GetTreeModel().FindIndex<EntityTreeItemData *>(this, 0);
		QList<TreeModelItemData *> recursiveItemList = GetEntityModel().GetTreeModel().GetItemsRecursively(subEntityIndex);
		for(int i = 0; i < recursiveItemList.size(); ++i)
		{
			if(this == recursiveItemList[i])
				continue;

			EntityTreeItemData *pChildItemData = static_cast<EntityTreeItemData *>(recursiveItemList[i]);

			QJsonObject referencedItemObj;
			referencedItemObj.insert("itemUUID", pChildItemData->GetReferencedItemUuid().toString(QUuid::WithoutBraces));
			referencedItemObj.insert("ctor", GetEntityModel().GetCtorKeyFramesMap()[pChildItemData]);

			subEntChildrenUuidMapObj.insert(pChildItemData->GetThisUuid().toString(QUuid::WithoutBraces), referencedItemObj);
		}

		childObjRef.insert("subEntChildUuidMap", subEntChildrenUuidMapObj);
	}
}

// NOTE: The listed 5 functions below share logic that process all item properties. Any updates should reflect to all of them
//       Specifically any Category/Property naming changes, node API changes, etc. TODO: Create data structure of unique IDs + name pairs
//             - EntityTreeItemData::InitalizePropertyModel
//             - EntityModel::GenerateSrc_SetStateImpl
//             - EntityModel::GenerateSrc_SetProperties
//             - EntityDrawItem::ExtractPropertyData
//             - ExtrapolateProperties
void EntityTreeItemData::InitalizePropertyModel()
{
	// Default ranges
	const int iRANGE = MAX_INT_RANGE;        // Uses 3 bytes (0xFFFFFF)... Qt uses this value for their default ranges in QSpinBox
	const double fRANGE = 16777215.0f;
	const double dRANGE = 16777215.0;

	bool bHasPanel = false;
	const bool bIsBody = GetType() != ITEM_Audio;
	if(HyGlobal::IsItemType_Project(m_eTYPE) || IsWidgetItem() || m_eTYPE == ITEM_PrimNode || m_eTYPE == ITEM_TileMap)
	{
		if(GetEntType() == ENTTYPE_Root || GetType() == ITEM_SubEntity)
		{
			m_pPropertiesModel->InsertCategory(-1, "Timeline");
			m_pPropertiesModel->AppendProperty("Timeline", "State", PROPERTIESTYPE_StatesComboBox, 0, "Jump to a new state after processing this frame", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), GetReferencedItemUuid());
			m_pPropertiesModel->AppendProperty("Timeline", "Pause", PROPERTIESTYPE_bool, Qt::Unchecked, "Pausing the timeline will stop processing key frames, after this frame", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Timeline", "Frame", PROPERTIESTYPE_int, 0, "Jump to a different frame on the timeline, after processing this frame", PROPERTIESACCESS_ToggleUnchecked, 0, iRANGE, 1);
		}
		//else if(IsAssetItem() == false && IsWidgetItem() == false && m_eTYPE != ITEM_PrimNode && m_eTYPE != ITEM_TileMap)
		//{
		//	m_pPropertiesModel->InsertCategory(-1, "Common");
		//	m_pPropertiesModel->AppendProperty("Common", "State", PROPERTIESTYPE_StatesComboBox, 0, "The " % HyGlobal::ItemName(GetType(), false) % "'s state to be displayed", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), GetReferencedItemUuid());
		//}

		m_pPropertiesModel->InsertCategory(-1, "Transformation");
		m_pPropertiesModel->AppendProperty("Transformation", "Position", PROPERTIESTYPE_vec2, QPointF(0.0f, 0.0f), "Position is relative to parent node", PROPERTIESACCESS_ToggleUnchecked, -fRANGE, fRANGE, 1.0, "[", "]");
		m_pPropertiesModel->AppendProperty("Transformation", "Scale", PROPERTIESTYPE_vec2, QPointF(1.0f, 1.0f), "Scale is relative to parent node", PROPERTIESACCESS_ToggleUnchecked, -fRANGE, fRANGE, 0.01, "[", "]");
		m_pPropertiesModel->AppendProperty("Transformation", "Rotation", PROPERTIESTYPE_double, 0.0, "Rotation is relative to parent node", PROPERTIESACCESS_ToggleUnchecked, -360.0, 360.0, 0.1);

		if(bIsBody)
		{
			m_pPropertiesModel->InsertCategory(-1, "Body");
			m_pPropertiesModel->AppendProperty("Body", "Visible", PROPERTIESTYPE_bool, Qt::Checked, "Enabled dictates whether this gets rendered", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Body", "Color Tint", PROPERTIESTYPE_Color, QRect(255, 255, 255, 0), "A color to alpha blend this item with", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Body", "Alpha", PROPERTIESTYPE_double, 1.0, "A value from 0.0 to 1.0 that indicates how opaque/transparent this item is", PROPERTIESACCESS_ToggleUnchecked, 0.0, 1.0, 0.05);
			m_pPropertiesModel->AppendProperty("Body", "Override Display Order", PROPERTIESTYPE_int, 0, "Higher display orders get drawn above other items with less. Undefined ordering when equal", PROPERTIESACCESS_ToggleUnchecked, -iRANGE, iRANGE, 1);
		}
		
		if(GetEntType() == ENTTYPE_Root)
		{
			bHasPanel = true;
			QString sCategory;

			//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			// These are base class specific properties that only show when set to the respective base class type.
			
			//QString sCategory = ENTITYBASECLASSCATEGORY_STRINGS[ENTBASECLASS_HyGui];
			//m_pPropertiesModel->InsertCategory(0, sCategory, QVariant(), false, "The main visual background portion of this container");
			//m_pPropertiesModel->AppendProperty(sCategory, "Size", PROPERTIESTYPE_vec2, QPointF(0.0f, 0.0f), "Size of the root layout that arrange the UI widgets", PROPERTIESACCESS_ToggleUnchecked, 0.0f, fRANGE, 1.0f);
			//m_pPropertiesModel->AppendProperty(sCategory, "Panel Setup", PROPERTIESTYPE_UiPanel, QVariant(), "Initializes and setup the main panel of this container", PROPERTIESACCESS_ToggleUnchecked);
			//m_pPropertiesModel->AppendProperty(sCategory, "Panel Visible", PROPERTIESTYPE_bool, Qt::Checked, "Enabled dictates whether this gets drawn and updated", PROPERTIESACCESS_ToggleUnchecked);
			//m_pPropertiesModel->AppendProperty(sCategory, "Panel Alpha", PROPERTIESTYPE_double, 1.0, "A value from 0.0 to 1.0 that indicates how opaque/transparent this item is", PROPERTIESACCESS_ToggleUnchecked, 0.0, 1.0, 0.05);
			
			sCategory = ENTITYBASECLASSCATEGORY_STRINGS[ENTBASECLASS_HyActor2d];
			m_pPropertiesModel->InsertCategory(0, sCategory);
			m_pPropertiesModel->AppendProperty(sCategory, "Jump", PROPERTIESTYPE_bool, Qt::Checked, "Actor attempts to perform a jump", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty(sCategory, "Size", PROPERTIESTYPE_vec2, QPointF(0.0f, 0.0f), "Actors are simulated as an upright capsule, based on this width and height", PROPERTIESACCESS_ToggleUnchecked, 0.0f, fRANGE, 1.0f);
			//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

			// All entities have "Physics"
			m_pPropertiesModel->InsertCategory(-1, "Physics", QVariant(), true, "Optionally create a physics component that can affect the transformation of this entity");
			m_pPropertiesModel->AppendProperty("Physics", "Activate/Deactivate", PROPERTIESTYPE_bool, Qt::Checked, "This entity will begin its physics simulation", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Physics", "Type", PROPERTIESTYPE_ComboBoxInt, 0, "A static body does not move. A kinematic body moves only by forces. A dynamic body moves by forces and collision (fully simulated)", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), "", "", QStringList() << "Static" << "Kinematic" << "Dynamic");
			m_pPropertiesModel->AppendProperty("Physics", "Fixed Rotation", PROPERTIESTYPE_bool, Qt::Unchecked, "Prevents this body from rotating if checked. Useful for characters", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Physics", "Initially Awake", PROPERTIESTYPE_bool, Qt::Unchecked, "Check to make body initially awake. Start sleeping otherwise", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Physics", "Allow Sleep", PROPERTIESTYPE_bool, Qt::Checked, "Uncheck this if this body should never fall asleep. This increases CPU usage", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Physics", "Gravity Scale", PROPERTIESTYPE_double, 1.0, "Adjusts the gravity on this single body. Negative values will reverse gravity. Increased gravity can decrease stability", PROPERTIESACCESS_ToggleUnchecked, -100.0, 100.0, 0.1);
			m_pPropertiesModel->AppendProperty("Physics", "Dynamic CCD", PROPERTIESTYPE_bool, Qt::Unchecked, "Continuous collision detection for other dynamic moving bodies. Note that all bodies are prevented from tunneling through kinematic and static bodies. This setting is only considered on dynamic bodies. You should use this flag sparingly since it increases processing time", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Physics", "Linear Damping", PROPERTIESTYPE_double, 0.0, "Reduces the world linear velocity over time. 0 means no damping. Normally you will use a damping value between 0 and 0.1", PROPERTIESACCESS_ToggleUnchecked, 0.0, 100.0, 0.01);
			m_pPropertiesModel->AppendProperty("Physics", "Angular Damping", PROPERTIESTYPE_double, 0.01, "Reduces the world angular velocity over time. 0 means no damping. Normally you will use a damping value between 0 and 0.1", PROPERTIESACCESS_ToggleUnchecked, 0.0, 100.0, 0.01);
			m_pPropertiesModel->AppendProperty("Physics", "Linear Velocity", PROPERTIESTYPE_vec2, QPointF(0.0f, 0.0f), "Starting Linear velocity of the body's origin in scene coordinates", PROPERTIESACCESS_ToggleUnchecked, -fRANGE, fRANGE, 1.0, "[", "]");
			m_pPropertiesModel->AppendProperty("Physics", "Angular Velocity", PROPERTIESTYPE_double, 0.0, "Starting Angular velocity of the body", PROPERTIESACCESS_ToggleUnchecked, 0.0, 100.0, 0.01);
		}

		m_pPropertiesModel->InsertCategory(-1, "Common"); // Will just return 'false' if "Common" category already exists
		m_pPropertiesModel->AppendProperty("Common", "Update During Pause", PROPERTIESTYPE_bool, Qt::Unchecked, "Only items with this checked will receive updates when the game/application is paused", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Common", "User Tag", PROPERTIESTYPE_int, 0, "Not used by Harmony. You can set it to anything you like", PROPERTIESACCESS_ToggleUnchecked, -iRANGE, iRANGE, 1);
	}

	switch(GetType())
	{
	case ITEM_Audio:
		m_pPropertiesModel->InsertCategory(0, "Audio", GetReferencedItemUuid().toString(QUuid::WithoutBraces));
		m_pPropertiesModel->AppendProperty("Audio", "State", PROPERTIESTYPE_StatesComboBox, 0, "The " % HyGlobal::ItemName(GetType(), false) % "'s state to be displayed", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), GetReferencedItemUuid());
		// TODO: m_pPropertiesModel->AppendProperty("Audio", "Play List Mode", PROPERTIESTYPE_ComboBoxString, HyGlobal::GetAudioPlayListModeList()[HYPLAYLIST_Shuffle], "The method by which the next audio asset is chosen when played", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), "", "", HyGlobal::GetAudioPlayListModeList());
		// TODO: m_pPropertiesModel->AppendProperty("Audio", "Play", 
		m_pPropertiesModel->AppendProperty("Audio", "Volume", PROPERTIESTYPE_double, 1.0, "The volume of the audio", PROPERTIESACCESS_ToggleUnchecked, 0.0, 1.0, 0.01);
		m_pPropertiesModel->AppendProperty("Audio", "Pitch", PROPERTIESTYPE_double, 1.0, "The pitch of the audio", PROPERTIESACCESS_ToggleUnchecked, 0.0, fRANGE, 0.01);
		break;

	case ITEM_Text:
		m_pPropertiesModel->InsertCategory(0, "Text", GetReferencedItemUuid().toString(QUuid::WithoutBraces));
		m_pPropertiesModel->AppendProperty("Text", "State", PROPERTIESTYPE_StatesComboBox, 0, "The " % HyGlobal::ItemName(GetType(), false) % "'s state to be displayed", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), GetReferencedItemUuid());
		m_pPropertiesModel->AppendProperty("Text", "Text", PROPERTIESTYPE_LineEdit, "Text123", "What UTF-8 string to be displayed", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Text", "Style", PROPERTIESTYPE_ComboBoxString, HyGlobal::GetTextTypeNameList()[HYTEXT_Line], "The style of how the text is shown", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), "", "", HyGlobal::GetTextTypeNameList());
		// TODO: Custom Text Style widget
		m_pPropertiesModel->AppendProperty("Text", "Style Dimensions", PROPERTIESTYPE_vec2, QPointF(200.0f, 50.0f), "Text box size used when required by the style (like ScaleBox or Column)", PROPERTIESACCESS_ToggleUnchecked, 0.0f, fRANGE, 1.0f);
		m_pPropertiesModel->AppendProperty("Text", "Alignment", PROPERTIESTYPE_ComboBoxString, HyGlobal::AlignmentName(HYALIGN_Left), "The alignment of the text", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), "", "", HyGlobal::GetAlignmentNameList());
		m_pPropertiesModel->AppendProperty("Text", "Monospaced Digits", PROPERTIESTYPE_bool, false, "Check to use monospaced digits, which ensures all digits use the same width", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Text", "Text Indent", PROPERTIESTYPE_int, 0, "The number of pixels to indent the text", PROPERTIESACCESS_ToggleUnchecked, 0, iRANGE, 1);
		break;

	case ITEM_Spine:
		m_pPropertiesModel->InsertCategory(0, "Spine", GetReferencedItemUuid().toString(QUuid::WithoutBraces));
		m_pPropertiesModel->AppendProperty("Spine", "State", PROPERTIESTYPE_StatesComboBox, 0, "The " % HyGlobal::ItemName(GetType(), false) % "'s state to be displayed", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), GetReferencedItemUuid());
		break;

	case ITEM_Sprite:
		m_pPropertiesModel->InsertCategory(0, "Sprite", GetReferencedItemUuid().toString(QUuid::WithoutBraces));
		m_pPropertiesModel->AppendProperty("Sprite", "State", PROPERTIESTYPE_StatesComboBox, 0, "The " % HyGlobal::ItemName(GetType(), false) % "'s state to be displayed", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), GetReferencedItemUuid());
		m_pPropertiesModel->AppendProperty("Sprite", "Frame", PROPERTIESTYPE_SpriteFrames, 0, "The sprite frame index to start on", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), GetReferencedItemUuid());
		m_pPropertiesModel->AppendProperty("Sprite", "Anim Pause", PROPERTIESTYPE_bool, false, "The current state's animation starts paused", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Sprite", "Anim Rate", PROPERTIESTYPE_double, 1.0, "The animation rate modifier", PROPERTIESACCESS_ToggleUnchecked, 0.0, fRANGE, 0.1);
		m_pPropertiesModel->AppendProperty("Sprite", "Anim Loop", PROPERTIESTYPE_bool, false, "Override whatever the sprite's loop flag is, and make the animation loop (check) or don't loop (uncheck)", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Sprite", "Anim Reverse", PROPERTIESTYPE_bool, false, "Override whatever the sprite's reverse flag is, and make the animation play in reverse (checked) or don't play in reverse (uncheck)", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Sprite", "Anim Bounce", PROPERTIESTYPE_bool, false, "Override whatever the sprite's bounce flag is, and make the animation bounce (check) or don't bounce (uncheck)", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Sprite", "Texture Tiling", PROPERTIESTYPE_vec2, QPointF(1.0f, 1.0f), "Repeats/Tiles/Crops the sampled texture based on these specified dimensions", PROPERTIESACCESS_ToggleUnchecked, 0.0f, fRANGE, 1.0f);
		break;

	case ITEM_Entity:
	case ITEM_SubEntity:
		m_pPropertiesModel->InsertCategory(0, "Entity", QVariant(), false, "Entity is an object that controls multiple nodes and components");
		m_pPropertiesModel->AppendProperty("Entity", "Mouse Input", PROPERTIESTYPE_bool, Qt::Unchecked, "Mouse hover and button inputs over this bounding volume or specified shapes", PROPERTIESACCESS_ToggleUnchecked);
		break;

	case ITEM_AtlasFrame:
		m_pPropertiesModel->InsertCategory(0, "Textured Quad", GetReferencedItemUuid().toString(QUuid::WithoutBraces));
		m_pPropertiesModel->AppendProperty("Textured Quad", "Texture Tiling", PROPERTIESTYPE_vec2, QPointF(1.0f, 1.0f), "Repeats/Tiles/Crops the sampled texture based on these specified dimensions", PROPERTIESACCESS_ToggleUnchecked, 0.0f, fRANGE, 1.0f);
		break;

	case ITEM_TileMap: {
		m_pEditModel = new TileMapModel(m_EntityModelRef.GetItem().GetProject(),
										m_EntityModelRef.GetItem().GetUndoStack(),
										GetCodeName());

		m_pPropertiesModel->InsertCategory(0, "Tile Map", QVariant(), false, "A Tile Map layer using tiles from a Tile Set on a grid");
		QVariant tileMapDataVariant;
		tileMapDataVariant.setValue<EntityTreeItemData *>(this);
		m_pPropertiesModel->AppendProperty("Tile Map", "Data", PROPERTIESTYPE_TileMapLayerData, QVariant(), "Sets this Tile Map's tile data", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), tileMapDataVariant);
		m_pPropertiesModel->AppendProperty("Tile Map", "Grid Size", PROPERTIESTYPE_ivec2, QPoint(32, 32), "The grid size, in pixels which tiles are placed in. For all tile shapes, this size corresponds to the bounding rectangle of the tile shape. This is independent to the tile's actual size, or the region sampled on the texture atlas", PROPERTIESACCESS_ToggleUnchecked, 1, iRANGE, 1.0, "[", "]");
		m_pPropertiesModel->AppendProperty("Tile Map", "Layout", PROPERTIESTYPE_ComboBoxString, HyGlobal::GetTileMapLayoutNameList()[HYTILEMAPLAYOUT_Square], "The tile map orientation which controls how the grid is projected and how tiles are positioned relative to each other", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), "", "", HyGlobal::GetTileMapLayoutNameList());
		break; }

	case ITEM_PrimNode:
		break;
	case ITEM_PrimLayer: {
		m_pEditModel = new VectorModel(EDITMODETYPE_PrimitiveShape);

		m_pPropertiesModel->InsertCategory(0, "Primitive Layer", QVariant(), false, "A collection of shape layers that can be drawn to the screen");
		QVariant primLayerDataVariant;
		primLayerDataVariant.setValue<EntityTreeItemData *>(this);
		m_pPropertiesModel->AppendProperty("Primitive Layer", "Data", PROPERTIESTYPE_ShapeData, QVariant(), "Sets this primitive layer's data", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), primLayerDataVariant);
		m_pPropertiesModel->AppendProperty("Primitive Layer", "Offset", PROPERTIESTYPE_vec2, QPointF(0.0f, 0.0f), "An additional positional offset to apply to this layer", PROPERTIESACCESS_ToggleUnchecked, -fRANGE, fRANGE, 1.0, "[", "]");
		m_pPropertiesModel->AppendProperty("Primitive Layer", "Visible", PROPERTIESTYPE_bool, Qt::Checked, "Enabled dictates whether this layer gets rendered", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Primitive Layer", "Color", PROPERTIESTYPE_Color, QRect(255, 255, 255, 0), "A color to alpha blend this layer with", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Primitive Layer", "Alpha", PROPERTIESTYPE_double, 1.0, "A value from 0.0 to 1.0 that indicates how opaque/transparent this layer is", PROPERTIESACCESS_ToggleUnchecked, 0.0, 1.0, 0.05);
		break; }

	case ITEM_ShapeFixture: {
		m_pEditModel = new VectorModel(EDITMODETYPE_FixtureShape);
		static_cast<VectorModel *>(m_pEditModel)->SetColor(HyGlobal::GetEditorColor(EDITORCOLOR_Fixtures));

		// NOTE: This should be the first categories added for fixtures
		m_pPropertiesModel->InsertCategory(-1, "Shape", QVariant(), false, "Use shapes to establish collision, mouse input, hitbox, etc");
		QVariant shapeDataVariant;
		shapeDataVariant.setValue<EntityTreeItemData *>(this);
		m_pPropertiesModel->AppendProperty("Shape", "Data", PROPERTIESTYPE_ShapeData, QVariant(), "Sets the shape's type and data", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), shapeDataVariant);
		m_pPropertiesModel->InsertCategory(-1, "Fixture", QVariant(), false, "Become a fixture used in physics simulations and collision");
		m_pPropertiesModel->AppendProperty("Fixture", "Density", PROPERTIESTYPE_double, 0.0, "Usually in kg / m^2. A shape should have a non-zero density when the entity's physics is dynamic", PROPERTIESACCESS_ToggleUnchecked, 0.0, fRANGE, 0.001, QString(), QString(), 5);
		m_pPropertiesModel->AppendProperty("Fixture", "Friction", PROPERTIESTYPE_double, 0.2, "The friction coefficient, usually in the range [0,1]", PROPERTIESACCESS_ToggleUnchecked, 0.0, fRANGE, 0.001, QString(), QString(), 5);
		m_pPropertiesModel->AppendProperty("Fixture", "Restitution", PROPERTIESTYPE_double, 0.0, "The restitution (elasticity) usually in the range [0,1]", PROPERTIESACCESS_ToggleUnchecked, 0.0, fRANGE, 0.001, QString(), QString(), 5);
		m_pPropertiesModel->AppendProperty("Fixture", "Sensor", PROPERTIESTYPE_bool, Qt::Unchecked, "A sensor shape collects contact information but never generates a collision response", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Fixture", "Filter: Category Mask", PROPERTIESTYPE_int, 0x0001, "The collision category bits for this shape. Normally you would just set one bit", PROPERTIESACCESS_ToggleUnchecked, 0, 0xFFFF, 1, QString(), QString(), QVariant());
		m_pPropertiesModel->AppendProperty("Fixture", "Filter: Collision Mask", PROPERTIESTYPE_int, 0xFFFF, "The collision mask bits. This states the categories that this shape would accept for collision", PROPERTIESACCESS_ToggleUnchecked, 0, 0xFFFF, 1, QString(), QString(), QVariant());
		m_pPropertiesModel->AppendProperty("Fixture", "Filter: Group Override", PROPERTIESTYPE_int, 0, "Collision overrides allow a certain group of objects to never collide (negative) or always collide (positive). Zero means no collision override", PROPERTIESACCESS_ToggleUnchecked, std::numeric_limits<int16>::min(), std::numeric_limits<int16>::max(), 1, QString(), QString(), QVariant());
		break; }

	case ITEM_ChainFixture: {
		m_pEditModel = new VectorModel(EDITMODETYPE_FixtureChain);
		static_cast<VectorModel *>(m_pEditModel)->SetColor(HyGlobal::GetEditorColor(EDITORCOLOR_Fixtures));

		// NOTE: This should be the first categories added for fixtures
		m_pPropertiesModel->InsertCategory(-1, "Chain", QVariant(), false, "Use chain to establish collision, ideally for terrain");
		QVariant chainDataVariant;
		chainDataVariant.setValue<EntityTreeItemData *>(this);
		m_pPropertiesModel->AppendProperty("Chain", "Data", PROPERTIESTYPE_ShapeData, QVariant(), "Representing the chain's data", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), chainDataVariant);
		m_pPropertiesModel->InsertCategory(-1, "Fixture", QVariant(), false, "Become a fixture used in physics simulations and collision");
		m_pPropertiesModel->AppendProperty("Fixture", "Friction", PROPERTIESTYPE_double, 0.2, "The friction coefficient, usually in the range [0,1]", PROPERTIESACCESS_ToggleUnchecked, 0.0, fRANGE, 0.001, QString(), QString(), 5);
		m_pPropertiesModel->AppendProperty("Fixture", "Restitution", PROPERTIESTYPE_double, 0.0, "The restitution (elasticity) usually in the range [0,1]", PROPERTIESACCESS_ToggleUnchecked, 0.0, fRANGE, 0.001, QString(), QString(), 5);
		m_pPropertiesModel->AppendProperty("Fixture", "Filter: Category Mask", PROPERTIESTYPE_int, 0x0001, "The collision category bits for this shape. Normally you would just set one bit", PROPERTIESACCESS_ToggleUnchecked, 0, 0xFFFF, 1, QString(), QString(), QVariant());
		m_pPropertiesModel->AppendProperty("Fixture", "Filter: Collision Mask", PROPERTIESTYPE_int, 0xFFFF, "The collision mask bits. This states the categories that this shape would accept for collision", PROPERTIESACCESS_ToggleUnchecked, 0, 0xFFFF, 1, QString(), QString(), QVariant());
		m_pPropertiesModel->AppendProperty("Fixture", "Filter: Group Override", PROPERTIESTYPE_int, 0, "Collision overrides allow a certain group of objects to never collide (negative) or always collide (positive). Zero means no collision override", PROPERTIESACCESS_ToggleUnchecked, std::numeric_limits<int16>::min(), std::numeric_limits<int16>::max(), 1, QString(), QString(), QVariant());
		break; }

	case ITEM_PointFixture: {
		m_pEditModel = new VectorModel(EDITMODETYPE_FixturePoint);
		static_cast<VectorModel *>(m_pEditModel)->SetColor(HyGlobal::GetEditorColor(EDITORCOLOR_Fixtures));

		m_pPropertiesModel->InsertCategory(-1, "Point", QVariant(), false, "Creates a point in space, usually for reference");
		QVariant pointDataVariant;
		pointDataVariant.setValue<EntityTreeItemData *>(this);
		m_pPropertiesModel->AppendProperty("Point", "Data", PROPERTIESTYPE_ShapeData, QVariant(), "Representing the point's data", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), pointDataVariant);
		break; }

	case ITEM_ActorMover:
		break;

	case ITEM_UiLayout:
		m_pPropertiesModel->InsertCategory(-1, "Layout", QVariant(), false, "Holds UI widget entities and arranges them programatically");
		m_pPropertiesModel->AppendProperty("Layout", "Orientation", PROPERTIESTYPE_ComboBoxString, HyGlobal::OrientationName(HYORIENT_Horizontal), "The orientation of this layout. This determines which direction UI widgets are arranged", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), HyGlobal::GetOrientationNameList());
		m_pPropertiesModel->AppendProperty("Layout", "Reverse", PROPERTIESTYPE_bool, false, "Reverse the order of the widgets within the layout. This determines which direction UI widgets are arranged", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Layout", "Margins", PROPERTIESTYPE_vec4, QRectF(0.0f, 0.0f, 0.0f, 0.0f), "The layout's margins (Left, Bottom, Right, Top) to keep its contained widgets within (in pixels)", PROPERTIESACCESS_ToggleUnchecked, -fRANGE, fRANGE);
		m_pPropertiesModel->AppendProperty("Layout", "Widget Spacing", PROPERTIESTYPE_int, HY_GUI_DEFAULT_WIDGET_SPACING, "Sets the spacing in pixels between widgets inside the layout", PROPERTIESACCESS_ToggleUnchecked);
		break;

	case ITEM_UiSpacer:
		m_pPropertiesModel->InsertCategory(-1, "Spacer", QVariant(), false, "Pads space between widgets within a layout");
		m_pPropertiesModel->AppendProperty("Spacer", "Size Policy", PROPERTIESTYPE_ComboBoxString, HyGlobal::SizePolicyName(HYSIZEPOLICY_PriorityExpand), "Hints to the spacer on how it should size itself", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), HyGlobal::GetSizePolicyNameList());
		m_pPropertiesModel->AppendProperty("Spacer", "Size", PROPERTIESTYPE_int, 0, "Sets the spacer's size hint in pixels", PROPERTIESACCESS_ToggleUnchecked, 0, iRANGE, 1);
		break;

	case ITEM_UiLabel:
	case ITEM_UiRichLabel:
	case ITEM_UiButton:
	case ITEM_UiRackMeter:
	case ITEM_UiBarMeter:
	case ITEM_UiCheckBox:
	case ITEM_UiRadioButton:
	case ITEM_UiTextField:
	case ITEM_UiComboBox: // TODO: Implement custom properties to populate combobox
	case ITEM_UiSlider:
		m_pPropertiesModel->InsertCategory(-1, "Widget", QVariant(), false, "Widgets are a 'user interface' type of entity");
		m_pPropertiesModel->AppendProperty("Widget", "Enabled", PROPERTIESTYPE_bool, Qt::Checked, "Use to disable or reenable a widget", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Widget", "KB Focus Allowed", PROPERTIESTYPE_bool, Qt::Checked, "Allow this widget to be the target of keyboard input", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Widget", "Highlighted", PROPERTIESTYPE_bool, Qt::Unchecked, "Whether to specify to the widget that it is highlighted", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Widget", "Hide Disabled", PROPERTIESTYPE_bool, Qt::Checked, "Whether to not show and visually indicate if disabled", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Widget", "Hide Hover State", PROPERTIESTYPE_bool, Qt::Checked, "Whether to not show and visually indicate a mouse 'hover state' when available", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Widget", "Hide Down State", PROPERTIESTYPE_bool, Qt::Checked, "Whether to not show and visually indicate a mouse 'down state' when available", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Widget", "Hide Highlighted", PROPERTIESTYPE_bool, Qt::Checked, "Whether to not show and visually indicate when the widget is considered 'highlighted'", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Widget", "Size Policy", PROPERTIESTYPE_SizePolicy, QVariant(), "Indicate how this widget will size itself within a layout", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Widget", "Min Size", PROPERTIESTYPE_ivec2, QPoint(0, 0), "The widget's minimum size it'll use when resizing", PROPERTIESACCESS_ToggleUnchecked, 0, MAX_INT_RANGE, 1, "[", "]");
		m_pPropertiesModel->AppendProperty("Widget", "Max Size", PROPERTIESTYPE_ivec2, QPoint(MAX_INT_RANGE, MAX_INT_RANGE), "The widget's maximum size it'll use when resizing", PROPERTIESACCESS_ToggleUnchecked, 0, MAX_INT_RANGE, 1, "[", "]");

		if(GetType() != ITEM_UiSlider) // AKA all widgets derived from Label
		{
			m_pPropertiesModel->InsertCategory(0, "Label", QVariant(), false, "UI widget that displays text on a panel");
			m_pPropertiesModel->AppendProperty("Label", "Text Item", PROPERTIESTYPE_ComboBoxItems, QVariant(), "The specified project Text item used on this widget", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), ITEM_Text);
			if(GetType() == ITEM_UiRackMeter)
			{
				m_pPropertiesModel->InsertCategory(0, "Rack Meter", QVariant(), false, "UI widget that displays a numeric value that can rack to new values");
				m_pPropertiesModel->AppendProperty("Rack Meter", "Set Value", PROPERTIESTYPE_int64, 0, "The numerical value represented in the rack meter", PROPERTIESACCESS_ToggleUnchecked, -iRANGE, iRANGE, 1);
				// TODO: m_pPropertiesModel->AppendProperty("Rack Meter", "Rack Value", PROPERTIESTYPE_ivec2, 0, "X: The numerical value represented in the rack meter", PROPERTIESACCESS_ToggleUnchecked);

				m_pPropertiesModel->AppendProperty("Rack Meter", "Show As Cash", PROPERTIESTYPE_bool, false, "Check to format the text as currency/money", PROPERTIESACCESS_ToggleUnchecked);
				m_pPropertiesModel->AppendProperty("Rack Meter", "Spinning Digits", PROPERTIESTYPE_bool, false, "Check to have digits spin when racking to new values", PROPERTIESACCESS_ToggleUnchecked);
				m_pPropertiesModel->AppendProperty("Rack Meter", "Number Formatting", PROPERTIESTYPE_NumberFormat, HyNumberFormat().Serialize(), "The number formatting to use when displaying the value", PROPERTIESACCESS_ToggleUnchecked);
				// TODO: SetNumFormat(HyNumberFormat format);
				// TODO: SetDenomination(uint32 uiDenom);
			}
			else
			{
				m_pPropertiesModel->AppendProperty("Label", "Text", PROPERTIESTYPE_LineEdit, "Text123", "What UTF-8 string to be displayed on the label", PROPERTIESACCESS_ToggleUnchecked);

				if(GetType() == ITEM_UiTextField)
					m_pPropertiesModel->AppendProperty("Label", "Input Validator", PROPERTIESTYPE_LineEdit, "", "A case-sensitive regex that checks and permits only valid keyboard input", PROPERTIESACCESS_ToggleUnchecked);
			}
			m_pPropertiesModel->AppendProperty("Label", "Margins", PROPERTIESTYPE_vec4, QRectF(0.0f, 0.0f, 0.0f, 0.0f), "The text's margins (Left, Bottom, Right, Top) within the main panel of this widget", PROPERTIESACCESS_ToggleUnchecked, -fRANGE, fRANGE);
			//m_pPropertiesModel->AppendProperty("Label", "Style", PROPERTIESTYPE_ComboBoxString, HyGlobal::GetTextTypeNameList()[HYTEXT_Line], "The style of how the text is shown", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), "", "", HyGlobal::GetTextTypeNameList());
			// TODO: m_pPropertiesModel->AppendProperty("Label", "Text State", PROPERTIESTYPE_StatesComboBox, 0, "The text's state to be displayed", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), GetReferencedItemUuid());
			// TODO: virtual void SetTextLayerColor(uint32 uiStateIndex, uint32 uiLayerIndex, HyColor topColor, HyColor botColor);
			// TODO: void SetAsSideBySide(bool bPanelBeforeText = true, int32 iPadding = 5, HyOrientation eOrientation = HYORIENT_Horizontal);	// Show the panel and text side by side specified accordingly to the arguments passed
			m_pPropertiesModel->AppendProperty("Label", "Text Visible", PROPERTIESTYPE_bool, Qt::Checked, "Enabled dictates whether this widget's main text gets rendered", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Label", "Alignment", PROPERTIESTYPE_ComboBoxString, HyGlobal::AlignmentName(HYALIGN_Left), "The alignment of the text", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), "", "", HyGlobal::GetAlignmentNameList());
			m_pPropertiesModel->AppendProperty("Label", "Monospaced Digits", PROPERTIESTYPE_bool, false, "Check to use monospaced digits, which ensures all digits use the same width which looks better when racking", PROPERTIESACCESS_ToggleUnchecked);
			if(GetType() == ITEM_UiButton || GetType() == ITEM_UiCheckBox || GetType() == ITEM_UiRadioButton)
			{
				m_pPropertiesModel->InsertCategory(0, "Button", QVariant(), false, "A button is a label that can be depressed");
				m_pPropertiesModel->AppendProperty("Button", "Checked", PROPERTIESTYPE_bool, Qt::Unchecked, "Sets this button as 'checked'", PROPERTIESACCESS_ToggleUnchecked);
			}
			else if(GetType() == ITEM_UiBarMeter)
			{
				m_pPropertiesModel->InsertCategory(0, "Bar Meter", QVariant(), false, "Bar meter useful for things like a health bar or progress bar");
				m_pPropertiesModel->AppendProperty("Bar Meter", "Min Value", PROPERTIESTYPE_int, 0, "The minimum, clamped value that indicates the bar is empty", PROPERTIESACCESS_ToggleUnchecked, -iRANGE, iRANGE, 1);
				m_pPropertiesModel->AppendProperty("Bar Meter", "Max Value", PROPERTIESTYPE_int, 0, "The maximum, clamped value that indicates the bar is full", PROPERTIESACCESS_ToggleUnchecked, -iRANGE, iRANGE, 1);
				m_pPropertiesModel->AppendProperty("Bar Meter", "Value", PROPERTIESTYPE_int, 0, "The current bar meter's value, clamped to the Min and Max values", PROPERTIESACCESS_ToggleUnchecked, -iRANGE, iRANGE, 1);
				m_pPropertiesModel->AppendProperty("Bar Meter", "Number Formatting", PROPERTIESTYPE_NumberFormat, HyNumberFormat().Serialize(), "The number formatting to use when displaying the value", PROPERTIESACCESS_ToggleUnchecked);
			}

			bHasPanel = true;
		}
		else // Is ITEM_UiSlider
		{
			m_pPropertiesModel->InsertCategory(0, "Slider", QVariant(), false, "Bar meter useful for things like a health bar or progress bar");
			// TODO: m_pPropertiesModel->AppendProperty("Slider", "Set Range", PROPERTIESTYPE_UiSliderRange, 0, "Set the value range, or specify each value step along the slider", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Slider", "Value", PROPERTIESTYPE_int, 0, "The current slider value, clamped or corrected to a value appropriate from 'Set Range'", PROPERTIESACCESS_ToggleUnchecked, -iRANGE, iRANGE, 1);
			m_pPropertiesModel->AppendProperty("Slider", "Vertical", PROPERTIESTYPE_bool, Qt::Unchecked, "When set the slider will be vertical instead of horizontal", PROPERTIESACCESS_ToggleUnchecked);
			// TODO: SetBarColors(HyColor posColor, HyColor negColor, HyColor strokeColor);
		}
		break;

	default:
		HyGuiLog(QString("EntityTreeItem::InitalizePropertiesTree - unsupported type: ") % QString::number(GetType()), LOGTYPE_Error);
		break;
	}

	if(bHasPanel)
	{
		m_pPropertiesModel->InsertCategory(1, "Panel", QVariant(), false, "The main visual background portion of this widget");
		m_pPropertiesModel->AppendProperty("Panel", "Setup", PROPERTIESTYPE_UiPanel, QVariant(), "Initializes and setup the main panel of this widget", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Panel", "Visible", PROPERTIESTYPE_bool, Qt::Checked, "Enabled dictates whether this gets drawn and updated", PROPERTIESACCESS_ToggleUnchecked);
		m_pPropertiesModel->AppendProperty("Panel", "Alpha", PROPERTIESTYPE_double, 1.0, "A value from 0.0 to 1.0 that indicates how opaque/transparent this item is", PROPERTIESACCESS_ToggleUnchecked, 0.0, 1.0, 0.05);

		if(GetEntType() == ENTTYPE_Root) // Extra panel properties for GUI root entity
		{
			m_pPropertiesModel->AppendProperty("Panel", "H Scroll Bar", PROPERTIESTYPE_bool, Qt::Checked, "If the root layout's (non-zero) horizontal panel size cannot contain all its widgets, a horizontal scroll bar will appear", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Panel", "V Scroll Bar", PROPERTIESTYPE_bool, Qt::Checked, "If the root layout's (non-zero) vertical panel size cannot contain all its widgets, a vertical scroll bar will appear", PROPERTIESACCESS_ToggleUnchecked);
		}

		if(GetType() == ITEM_UiBarMeter) // Extra panel properties for Bar Meter
		{
			m_pPropertiesModel->AppendProperty("Panel", "Bar Setup", PROPERTIESTYPE_UiPanel, QVariant(), "Initializes and setup the inner bar of this Bar Meter", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Panel", "Bar Offset", PROPERTIESTYPE_ivec2, QPoint(0, 0), "The inner bar's positional offset from the main panel", PROPERTIESACCESS_ToggleUnchecked);
			// TODO: bool SetBarState(uint32 uiStateIndex);
			m_pPropertiesModel->AppendProperty("Panel", "Bar Vertical", PROPERTIESTYPE_bool, Qt::Unchecked, "When set the bar will grow vertically instead of rightward, horizontally", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Panel", "Bar Inverted", PROPERTIESTYPE_bool, Qt::Unchecked, "When set the bar will grow from right to left or bottom to top", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Panel", "Bar Stretched", PROPERTIESTYPE_bool, Qt::Unchecked, "When set and the 'Bar Setup' is a Node item, the bar node will be scaled to fit the range of the progress bar. Otherwise, the bar is stenciled/cropped to fit the range (default)", PROPERTIESACCESS_ToggleUnchecked);
			m_pPropertiesModel->AppendProperty("Panel", "Bar Under Panel", PROPERTIESTYPE_bool, Qt::Unchecked, "When set the bar will be drawn under the main panel instead of over it. Only useful if main panel is a node item with transparent center", PROPERTIESACCESS_ToggleUnchecked);
		}
	}

	// TWEENS - Make sure these Category names match HyGlobal's sm_TweenPropNames
	if(IsFixtureItem() == false && IsLayoutItem() == false && GetType() != ITEM_ActorMover && GetType() != ITEM_PrimLayer)
	{
		m_pPropertiesModel->InsertCategory(-1, "Tween Position", QVariant(), true, "Start a positional tween from the currently selected frame");
		m_pPropertiesModel->AppendProperty("Tween Position", "Destination", PROPERTIESTYPE_vec2, QPointF(0.0f, 0.0f), "The target destination for the tween to reach", PROPERTIESACCESS_Mutable, -fRANGE, fRANGE, 1.0, "[", "]");
		m_pPropertiesModel->AppendProperty("Tween Position", "Duration", PROPERTIESTYPE_double, 0.0, "How long it will take to reach the target destination for the tween", PROPERTIESACCESS_Mutable, 0.0, QVariant(), 0.01, QString(), "sec");
		m_pPropertiesModel->AppendProperty("Tween Position", "Tween Type", PROPERTIESTYPE_ComboBoxString, HyGlobal::TweenFuncName(TWEENFUNC_Linear), "The type of tween to use", PROPERTIESACCESS_Mutable, QVariant(), QVariant(), QVariant(), "", "", HyGlobal::GetTweenFuncNameList());

		m_pPropertiesModel->InsertCategory(-1, "Tween Rotation", QVariant(), true, "Start a rotational tween from the currently selected frame");
		m_pPropertiesModel->AppendProperty("Tween Rotation", "Destination", PROPERTIESTYPE_double, 0.0, "The target rotation (in degrees) for the tween to reach", PROPERTIESACCESS_Mutable, -360, 360, 1.0);
		m_pPropertiesModel->AppendProperty("Tween Rotation", "Duration", PROPERTIESTYPE_double, 0.0, "How long it will take to reach the target rotation for the tween", PROPERTIESACCESS_Mutable, 0.0, QVariant(), 0.01, QString(), "sec");
		m_pPropertiesModel->AppendProperty("Tween Rotation", "Tween Type", PROPERTIESTYPE_ComboBoxString, HyGlobal::TweenFuncName(TWEENFUNC_Linear), "The type of tween to use", PROPERTIESACCESS_Mutable, QVariant(), QVariant(), QVariant(), "", "", HyGlobal::GetTweenFuncNameList());

		m_pPropertiesModel->InsertCategory(-1, "Tween Scale", QVariant(), true, "Start a scaling tween from the currently selected frame");
		m_pPropertiesModel->AppendProperty("Tween Scale", "Destination", PROPERTIESTYPE_vec2, QPointF(0.0f, 0.0f), "The target scale for the tween to reach", PROPERTIESACCESS_Mutable, -fRANGE, fRANGE, 0.01, "[", "]");
		m_pPropertiesModel->AppendProperty("Tween Scale", "Duration", PROPERTIESTYPE_double, 0.0, "How long it will take to reach the target scale for the tween", PROPERTIESACCESS_Mutable, 0.0, QVariant(), 0.01, QString(), "sec");
		m_pPropertiesModel->AppendProperty("Tween Scale", "Tween Type", PROPERTIESTYPE_ComboBoxString, HyGlobal::TweenFuncName(TWEENFUNC_Linear), "The type of tween to use", PROPERTIESACCESS_Mutable, QVariant(), QVariant(), QVariant(), "", "", HyGlobal::GetTweenFuncNameList());

		if(bIsBody)
		{
			m_pPropertiesModel->InsertCategory(-1, "Tween Alpha", QVariant(), true, "Start an alpha/transparency tween from the currently selected frame");
			m_pPropertiesModel->AppendProperty("Tween Alpha", "Destination", PROPERTIESTYPE_double, 1.0, "The target alpha for the tween to reach", PROPERTIESACCESS_Mutable, 0.0, 1.0, 0.01);
			m_pPropertiesModel->AppendProperty("Tween Alpha", "Duration", PROPERTIESTYPE_double, 0.0, "How long it will take to reach the target rotation for the tween", PROPERTIESACCESS_Mutable, 0.0, QVariant(), 0.01, QString(), "sec");
			m_pPropertiesModel->AppendProperty("Tween Alpha", "Tween Type", PROPERTIESTYPE_ComboBoxString, HyGlobal::TweenFuncName(TWEENFUNC_Linear), "The type of tween to use", PROPERTIESACCESS_Mutable, QVariant(), QVariant(), QVariant(), "", "", HyGlobal::GetTweenFuncNameList());
		}
	}
}
