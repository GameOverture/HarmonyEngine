/**************************************************************************
*	EntityModel.cpp
*
*	Harmony Engine - HyEditor
*	Copyright (c) 2018 Jason Knobler
*
*	GPL/LGPL License:
*	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
*************************************************************************/
#include "Global.h"
#include "EntityModel.h"
#include "Project.h"
#include "ExplorerModel.h"
#include "MainWindow.h"
#include "EntityDraw.h"
#include "EntityWidget.h"
#include "EntityItemMimeData.h"
#include "IAssetItemData.h"
#include "SourceManager.h"
#include "EntityUndoCmds.h"
#include "TileMapModel.h"
#include "vendor/libtiled/maptovariantconverter.h"

EntityStateData::EntityStateData(int iStateIndex, IModel &modelRef, FileDataPair stateFileData) :
	IStateData(iStateIndex, modelRef, stateFileData),
	m_DopeSheetScene(this, stateFileData.m_Meta)
{
}

/*virtual*/ EntityStateData::~EntityStateData()
{
}

EntityDopeSheetScene &EntityStateData::GetDopeSheetScene()
{
	return m_DopeSheetScene;
}

const EntityDopeSheetScene &EntityStateData::GetDopeSheetScene() const
{
	return m_DopeSheetScene;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

EntityModel::EntityModel(ProjectItemData &itemRef, const FileDataPair &itemFileDataRef) :
	IModel(itemRef, itemFileDataRef),
	m_bEnableAnimStates(itemFileDataRef.m_Meta["isAnimStates"].toBool(false)),
	m_eBaseClass(HyGlobal::GetEntityBaseClassType(itemFileDataRef.m_Meta["baseClass"].toString(ENTITYBASECLASSTYPE_STRINGS[ENTBASECLASS_HyEntity2d]))),
	m_sCustomBaseClass(itemFileDataRef.m_Meta["customBaseClass"].toString()),
	m_TreeModel(*this, m_ItemRef.GetName(false), itemFileDataRef.m_Meta, this)
	//m_AuxWidgetsModel(*this, itemFileDataRef.m_Meta["framesPerSecond"].toInt(60), itemFileDataRef.m_Meta["autoInitialize"].toBool(true))
{
	// The EntityTreeModel ('m_TreeModel') was initialized first so that all the EntityTreeItemData's exist.
	// InitStates will look them up using their UUID when initializing its Key Frames map within the state's DopeSheetScene
	InitStates<EntityStateData>(itemFileDataRef);

	m_TreeModel.Cmd_ResetFusedItems();

	//QJsonObject tiledMapObj = itemFileDataRef.m_Meta["tiledParams"].toObject();
	//m_TiledMapParameters.orientation = Tiled::orientationFromString(tiledMapObj["orientation"].toString());
	//m_TiledMapParameters.renderOrder = Tiled::renderOrderFromString(tiledMapObj["renderorder"].toString());
	//m_TiledMapParameters.width = tiledMapObj["width"].toInt();
	//m_TiledMapParameters.height = tiledMapObj["height"].toInt();
	//m_TiledMapParameters.tileWidth = tiledMapObj["tilewidth"].toInt();
	//m_TiledMapParameters.tileHeight = tiledMapObj["tileheight"].toInt();
	//m_TiledMapParameters.infinite = tiledMapObj["infinite"].toBool();
	//m_TiledMapParameters.hexSideLength = tiledMapObj["hexsidelength"].toInt();
	//m_TiledMapParameters.staggerAxis = Tiled::staggerAxisFromString(tiledMapObj["staggeraxis"].toString());
	//m_TiledMapParameters.staggerIndex = Tiled::staggerIndexFromString(tiledMapObj["staggerindex"].toString());
	//m_TiledMapParameters.skewX = tiledMapObj["skewx"].toInt();
	//m_TiledMapParameters.skewY = tiledMapObj["skewy"].toInt();
	//m_TiledMapParameters.parallaxOrigin = QPointF(tiledMapObj["parallaxoriginx"].toDouble(), tiledMapObj["parallaxoriginy"].toDouble());
	//const QString sBgColor = tiledMapObj["backgroundcolor"].toString();
	//if(QColor::isValidColorName(sBgColor))
	//	m_TiledMapParameters.backgroundColor = QColor(sBgColor);
}

/*virtual*/ EntityModel::~EntityModel()
{
}

bool EntityModel::IsAnimStatesEnabled() const
{
	return m_bEnableAnimStates;
}

EntityBaseClassType EntityModel::GetBaseClassType() const
{
	return m_eBaseClass;
}

QString EntityModel::GetCustomBaseClass() const
{
	return m_sCustomBaseClass;
}

void EntityModel::CacheCustomBaseClassName(QString sCustomBaseClass)
{
	m_sCustomBaseClass = sCustomBaseClass;
}

QString EntityModel::GetBaseClassCodeName() const
{
	if(m_eBaseClass == ENTBASECLASS_Custom)
		return m_sCustomBaseClass;
	else
		return ENTITYBASECLASSTYPE_STRINGS[m_eBaseClass];
}

EntityTreeItemData *EntityModel::GetFusedItem() const
{
	return m_TreeModel.GetAllFusedItemData()[m_eBaseClass];
}

EntityTreeModel &EntityModel::GetTreeModel()
{
	return m_TreeModel;
}

const EntityTreeModel &EntityModel::GetTreeModel() const
{
	return m_TreeModel;
}

//QAbstractItemModel *EntityModel::GetAuxWidgetsModel()
//{
//	return &m_AuxWidgetsModel;
//}

QMap<EntityTreeItemData *, QJsonObject> &EntityModel::GetCtorKeyFramesMap()
{
	return m_CtorKeyFramesMap;
}

QMap<EntityTreeItemData *, QJsonObject> &EntityModel::GetCtorPoppedMap()
{
	return m_CtorPoppedKeyFramesMap;
}

QList<QString *> &EntityModel::GetCallbacksList()
{
	return m_CallbacksList;
}

int EntityModel::GetFinalFrameIndex(int iStateIndex) const
{
	return static_cast<const EntityStateData *>(GetStateData(iStateIndex))->GetDopeSheetScene().GetFinalFrame();
}

void EntityModel::Cmd_SetAnimStatesEnabled(bool bEnable)
{
	m_bEnableAnimStates = bEnable;
	EntityWidget *pWidget = static_cast<EntityWidget *>(m_ItemRef.GetWidget());
	if(pWidget)
		pWidget->SetAnimStatesEnabled(m_bEnableAnimStates);

	// Show/Remove 'Anim States' related properties (if it doesn't break anything)
	//m_TreeModel.GetRootTreeItemData()->GetPropertiesModel().SetPropertyAccessType(bEnable ? PROPERTIESACCESS_ToggleUnchecked : PROPERTIESACCESS_ReadOnly);
}

void EntityModel::Cmd_SetBaseClassType(EntityBaseClassType eNewBaseClassType)
{
	m_eBaseClass = eNewBaseClassType;
	EntityWidget *pWidget = static_cast<EntityWidget *>(m_ItemRef.GetWidget());
	if(pWidget)
		pWidget->ShowCustomBaseClassTextBox(m_eBaseClass == ENTBASECLASS_Custom);

	m_TreeModel.Cmd_ResetFusedItems();
}

QList<EntityTreeItemData *> EntityModel::Cmd_CreateNewChildren(QList<ProjectItemData *> projItemList, int iRow)
{
	QList<EntityTreeItemData *> treeNodeList;
	QList<QUuid> registerList;
	for(auto *pItem : projItemList)
	{
		EntityTreeItemData *pAddedItem = m_TreeModel.Cmd_AllocChildTreeItem(pItem, "m_", iRow);
		if(pAddedItem)
			treeNodeList.push_back(pAddedItem);
		else
			HyGuiLog("EntityModel::Cmd_CreateNewChildren could not insert a child: " % pItem->GetName(true), LOGTYPE_Error);

		registerList.push_back(pItem->GetUuid());
	}

	m_ItemRef.GetProject().IncrementDependencies(&m_ItemRef, registerList);
	
	return treeNodeList;
}

QList<EntityTreeItemData *> EntityModel::Cmd_CreateNewAssets(QList<IAssetItemData *> assetItemList, int iRow)
{
	QList<EntityTreeItemData *> treeNodeList;
	QList<QUuid> registerList;
	for(auto *pAssetItem : assetItemList)
	{
		EntityTreeItemData *pAddedItem = m_TreeModel.Cmd_AllocAssetTreeItem(pAssetItem, "m_", iRow);
		if(pAddedItem)
			treeNodeList.push_back(pAddedItem);
		else
			HyGuiLog("EntityModel::Cmd_CreateNewAssets could not insert an asset child: " % pAssetItem->GetName(), LOGTYPE_Error);

		registerList.push_back(pAssetItem->GetUuid());
	}

	m_ItemRef.GetProject().IncrementDependencies(&m_ItemRef, registerList);

	return treeNodeList;
}

EntityTreeItemData *EntityModel::Cmd_CreateTileMap(int iRow)
{
	EntityTreeItemData *pAddedTileMap = m_TreeModel.Cmd_AllocTileMapTreeItem("m_", iRow);
	if(pAddedTileMap == nullptr)
	{
		HyGuiLog("EntityModel::Cmd_CreateTileMap could not insert a tile map", LOGTYPE_Error);
		return nullptr;
	}

	return pAddedTileMap;
}

EntityTreeItemData *EntityModel::Cmd_AddExistingItem(QJsonObject descObj, EntityItemType eEntType, int iRow)
{
	EntityTreeItemData *pTreeItemData = m_TreeModel.Cmd_AllocExistingTreeItem(descObj, eEntType, iRow);
	if(pTreeItemData == nullptr)
	{
		HyGuiLog("EntityModel::Cmd_AddExistingItem could not insert an existing item: " % descObj["codeName"].toString(), LOGTYPE_Error);
		return nullptr;
	}

	QUuid uuidToRegister(descObj["itemUUID"].toString());
	if(uuidToRegister.isNull() == false)
		m_ItemRef.GetProject().IncrementDependencies(&m_ItemRef, QList<QUuid>() << uuidToRegister);

	// Ctor
	if(descObj.contains("ctor"))
		m_CtorKeyFramesMap[pTreeItemData] = descObj["ctor"].toObject();

	return pTreeItemData;
}

EntityTreeItemData *EntityModel::Cmd_CreateNewGuiItem(ItemType eGuiItemType, QUuid guiLayoutParentUuid, int iRow)
{
	EntityTreeItemData *pTreeItemData = m_TreeModel.Cmd_AllocGuiItemTreeItem(eGuiItemType, HyGlobal::IsItemType_Widget(eGuiItemType) ? "m_" : "", guiLayoutParentUuid, iRow);
	if(pTreeItemData->IsWidgetItem() == false && pTreeItemData->IsLayoutItem() == false)
	{
		HyGuiLog("EntityModel::Cmd_CreateNewGuiItem - Attempting to create a non-widget/layout item in the GUI heirarchy", LOGTYPE_Error);
		return nullptr;
	}

	return pTreeItemData;
}

EntityTreeItemData *EntityModel::Cmd_CreateNewPrimNode(int iRow)
{
	EntityTreeItemData *pTreeItemData = m_TreeModel.Cmd_AllocPrimNodeTreeItem("m_", iRow);
	return pTreeItemData;
}

EntityTreeItemData *EntityModel::Cmd_CreateNewPrimLayer(EntityTreeItemData *pPrimNode, QString sLayerType, int iRow)
{
	EntityTreeItemData *pTreeItemData = m_TreeModel.Cmd_AllocPrimLayerTreeItem(pPrimNode, iRow);

	QJsonObject layerDataObj;
	layerDataObj.insert("type", sLayerType);
	layerDataObj.insert("data", QJsonArray());
	layerDataObj.insert("outline", 0.0);
	static_cast<EntityStateData *>(GetStateData(0))->GetDopeSheetScene().SetKeyFrameProperty(pTreeItemData, -1, "Primitive Layer", "Data", layerDataObj, true);

	return pTreeItemData;
}

EntityTreeItemData *EntityModel::Cmd_CreateNewFixture(EditModeType eEditModeType, int iRow)
{
	EntityTreeItemData *pTreeItemData = m_TreeModel.Cmd_AllocFixtureTreeItem(eEditModeType, "m_", iRow);
	if(eEditModeType == EDITMODETYPE_FixtureShape)
		static_cast<EntityStateData *>(GetStateData(0))->GetDopeSheetScene().SetKeyFrameProperty(pTreeItemData, -1, "Shape", "Data", QJsonArray(), true);
	else if(eEditModeType == EDITMODETYPE_FixturePoint)
		static_cast<EntityStateData *>(GetStateData(0))->GetDopeSheetScene().SetKeyFrameProperty(pTreeItemData, -1, "Point", "Data", QJsonArray(), true);
	else // EDITMODETYPE_FixtureChain
		static_cast<EntityStateData *>(GetStateData(0))->GetDopeSheetScene().SetKeyFrameProperty(pTreeItemData, -1, "Chain", "Data", QJsonArray(), true);

	return pTreeItemData;
}

QList<EntityTreeItemData *> EntityModel::Cmd_AddNewPasteItems(QJsonObject mimeObject, EntityTreeItemData *pArrayFolder)
{
	QList<EntityTreeItemData *> pastedItemList;

	QJsonArray itemArray = mimeObject["itemArray"].toArray();
	for(int i = 0; i < itemArray.size(); ++i)
	{
		QJsonObject itemObj = itemArray[i].toObject();
		QJsonObject descObj = itemObj["descObj"].toObject();
		ItemType eItemType = HyGlobal::GetTypeFromString(descObj["itemType"].toString());
		if(eItemType == ITEM_PrimLayer)
		{
			HyGuiLog("EntityUndoCmd_PasteItems::redo - pasting a Primitive Layer not implemented", LOGTYPE_Error);
			continue;
		}

		QUuid newUuid = QUuid::createUuid();
		descObj.insert("UUID", newUuid.toString(QUuid::StringFormat::WithoutBraces));
		descObj.insert("isSelected", false);

		bool bIsArrayItem = false;
		if(pArrayFolder)
		{
			if(eItemType != pArrayFolder->GetType())
			{
				HyGuiLog("EntityUndoCmd_PasteItems::redo - pasted array item (" % descObj["codeName"].toString() % ") " % descObj["itemType"].toString() % " did match array type", LOGTYPE_Error);
				continue;
			}

			descObj["codeName"] = pArrayFolder->GetCodeName();
			bIsArrayItem = true;
		}

		// NOTE: Error checking the pasted item's states to match current entity should have already been done in EntityWidget::on_actionPasteEntityItems_triggered
		EntityTreeItemData *pPastedTreeItemData = Cmd_AddExistingItem(descObj, bIsArrayItem ? ENTTYPE_ArrayItem : ENTTYPE_Item, -1);
		pastedItemList.push_back(pPastedTreeItemData);

		// Merge the pasted key frame data into the states for the new item
		QJsonArray stateKeyFramesArray = itemObj["stateKeyFramesArray"].toArray();
		for(int iStateIndex = 0; iStateIndex < GetNumStates(); ++iStateIndex)
		{
			if(stateKeyFramesArray.size() <= iStateIndex)
				break;

			EntityStateData *pStateData = static_cast<EntityStateData *>(GetStateData(iStateIndex));

			QJsonObject stateKeyFramesObj = stateKeyFramesArray[iStateIndex].toObject();
			QJsonArray keyFramesArray = stateKeyFramesObj["keyFrames"].toArray();

			for(int iKeyFrameIndex = 0; iKeyFrameIndex < keyFramesArray.size(); ++iKeyFrameIndex)
			{
				QJsonObject keyFrameObj = keyFramesArray[iKeyFrameIndex].toObject();
				pStateData->GetDopeSheetScene().SetKeyFrameProperties(pPastedTreeItemData, keyFrameObj["frame"].toInt(), keyFrameObj["props"].toObject());
			}
		}
	}

	return pastedItemList;
}

QList<EntityTreeItemData *> EntityModel::Cmd_CreateNewArray(QList<EntityTreeItemData *> itemDataList, QString sArrayName, int iArrayFolderRow)
{
	// Create temporary EntityItemMimeData to generate JSON object that contains an "itemList" JSON array of that represents 'itemDataList'
	EntityItemMimeData *pMimeData = new EntityItemMimeData(m_ItemRef, itemDataList);
	QByteArray jsonData = pMimeData->data(HyGlobal::MimeTypeString(MIMETYPE_EntityItems));
	delete pMimeData;
	QJsonDocument jsonDocument = QJsonDocument::fromJson(jsonData);
	QJsonObject mimeObject = jsonDocument.object();
	QJsonArray itemArray = mimeObject["itemArray"].toArray();

	// Parse info from 'itemArray' and invoke Cmd_AddExistingItem on each item
	QList<EntityTreeItemData *> newItemDataList;
	for(int i = 0; i < itemArray.size(); ++i)
	{
		QJsonObject itemObj = itemArray[i].toObject();

		QJsonObject descObj = itemObj["descObj"].toObject();
		QJsonArray stateKeyFramesArray = itemObj["stateKeyFramesArray"].toArray();

		QUuid newUuid = QUuid::createUuid();
		descObj.insert("UUID", newUuid.toString(QUuid::StringFormat::WithoutBraces));
		descObj.insert("codeName", sArrayName);
		descObj.insert("isSelected", false);

		QJsonArray primLayersArray;
		if(descObj["itemType"].toString().compare(HyGlobal::ItemName(ITEM_PrimNode, false)) == 0)
		{
			primLayersArray = descObj["primLayers"].toArray();
			for(int iPrimLayerIndex = 0; iPrimLayerIndex < primLayersArray.size(); ++iPrimLayerIndex)
			{
				QJsonObject primLayerObj = primLayersArray[iPrimLayerIndex].toObject();
				QUuid newLayerUuid = QUuid::createUuid();
				primLayerObj.insert("UUID", newLayerUuid.toString(QUuid::StringFormat::WithoutBraces));
				primLayerObj.insert("itemUUID", newUuid.toString(QUuid::StringFormat::WithoutBraces));

				primLayersArray[iPrimLayerIndex] = primLayerObj;
			}
			descObj.insert("primLayers", primLayersArray);
		}

		EntityTreeItemData *pDuplicateItem = Cmd_AddExistingItem(descObj, ENTTYPE_ArrayItem, i == 0 ? iArrayFolderRow : -1);
		newItemDataList.push_back(pDuplicateItem);

		for(int iPrimLayerIndex = 0; primLayersArray.size(); ++iPrimLayerIndex)
		{
			EntityTreeItemData *pDuplicateLayerItem = Cmd_AddExistingItem(descObj, ENTTYPE_SubItem, iPrimLayerIndex);
			newItemDataList.push_back(pDuplicateLayerItem);
		}

		// TODO: Check if this is setting only 'pDuplicateItem' key frames properly
		// 
		// Copy all its property/key frames into the newly created item
		for(int j = 0; j < stateKeyFramesArray.size(); ++j)
		{
			EntityStateData *pStateData = static_cast<EntityStateData *>(m_StateList[j]);

			QJsonObject stateKeyFramesObj = stateKeyFramesArray[j].toObject();
			if(pStateData->GetName() != stateKeyFramesObj["name"].toString())
				HyGuiLog("EntityModel::Cmd_CreateNewArray - states mismatch", LOGTYPE_Error);
			
			QJsonArray keyFramesArray = stateKeyFramesObj["keyFrames"].toArray();
			for(int iKeyFrameIndex = 0; iKeyFrameIndex < keyFramesArray.size(); ++iKeyFrameIndex)
			{
				QJsonObject keyFrameObj = keyFramesArray[iKeyFrameIndex].toObject();
				pStateData->GetDopeSheetScene().SetKeyFrameProperties(pDuplicateItem, keyFrameObj["frame"].toInt(), keyFrameObj["props"].toObject());
			}
		}
	}

	return newItemDataList;
}

void EntityModel::Cmd_SelectionChanged(QList<EntityTreeItemData *> selectedList, QList<EntityTreeItemData *> deselectedList)
{
	for(EntityTreeItemData *pTreeItem : selectedList)
		pTreeItem->SetSelected(true);
	for(EntityTreeItemData *pTreeItem : deselectedList)
		pTreeItem->SetSelected(false);

	static_cast<EntityStateData *>(m_StateList[static_cast<EntityWidget *>(m_ItemRef.GetWidget())->GetCurStateIndex()])->GetDopeSheetScene().RefreshAllGfxItems();

	EntityDraw *pEntDraw = static_cast<EntityDraw *>(m_ItemRef.GetDraw());
	if(pEntDraw)
		pEntDraw->ApplyJsonData();

	// Determine whether to toggle Edit Mode on or off
	EntityWidget *pEntWidget = static_cast<EntityWidget *>(m_ItemRef.GetWidget());
	QList<EntityTreeItemData *> selectedItemList, selectedFixtureList;
	m_TreeModel.GetSelectedTreeItemData(selectedItemList, selectedFixtureList);
	if(pEntWidget->IsEditMode() == false)
	{
		// If only a single draw item is selected, and it's a fixture, enable edit mode
		if(selectedItemList.size() == 0 && selectedFixtureList.size() == 1)
		{
			EntityTreeItemData *pFixtureItem = selectedFixtureList[0];
			if(pFixtureItem->IsEditable())
				pEntWidget->SetEditMode(pFixtureItem);
		}
	}
	else
	{
		// Turn off Edit Mode if multiple selected items, or selected item is no longer editable
		if(selectedItemList.size() + selectedFixtureList.size() != 1)
			pEntWidget->SetEditMode(nullptr);
		else if((selectedItemList.size() == 1    && selectedItemList[0]->IsEditable() == false) ||
				(selectedFixtureList.size() == 1 && selectedFixtureList[0]->IsEditable() == false))
		{
			pEntWidget->SetEditMode(nullptr);
		}
	}
}

int32 EntityModel::Cmd_RemoveTreeItem(EntityTreeItemData *pItem)
{
	if(pItem == nullptr)
		return -1;

	m_ItemRef.GetProject().DecrementDependencies(&m_ItemRef, QList<QUuid>() << pItem->GetReferencedItemUuid());

	int32 iRow = m_TreeModel.Cmd_PopChild(pItem);
	if(iRow < 0)
		return iRow;

	// Pop all the key frames associated with this item
	for(IStateData *pStateData : m_StateList)
		static_cast<EntityStateData *>(pStateData)->GetDopeSheetScene().PopAllKeyFrames(pItem, true);

	EntityDraw *pEntDraw = static_cast<EntityDraw *>(m_ItemRef.GetDraw());
	if(pEntDraw)
		pEntDraw->ClearHover(); // Flushes out potentially deleted IDrawEx::m_pCurHoverItem

	return iRow;
}

bool EntityModel::Cmd_ReaddChild(EntityTreeItemData *pNodeItem, int iRow)
{
	if(m_TreeModel.Cmd_ReaddChild(pNodeItem, iRow) == false)
		return false;

	m_ItemRef.GetProject().IncrementDependencies(&m_ItemRef, QList<QUuid>() << pNodeItem->GetReferencedItemUuid());

	// Re-add all the key frames associated with this item
	for(IStateData *pStateData : m_StateList)
		static_cast<EntityStateData *>(pStateData)->GetDopeSheetScene().PushAllKeyFrames(pNodeItem, true);

	EntityDraw *pEntDraw = static_cast<EntityDraw *>(m_ItemRef.GetDraw());
	if(pEntDraw)
		pEntDraw->ClearHover(); // Flushes out potentially deleted IDrawEx::m_pCurHoverItem

	return true;
}

void EntityModel::Cmd_RenameItem(EntityTreeItemData *pItemData, QString sNewName)
{
	if(pItemData->GetEntType() == ENTTYPE_ArrayFolder)
	{
		pItemData->SetText(sNewName);

		QList<TreeModelItemData *> arrayChildrenList = m_TreeModel.GetItemsRecursively(m_TreeModel.FindIndex<EntityTreeItemData *>(pItemData, 0));
		for(TreeModelItemData *pItemData : arrayChildrenList)
			pItemData->SetText(sNewName);
	}
	else if(pItemData->GetEntType() == ENTTYPE_ArrayItem || pItemData->GetEntType() == ENTTYPE_SubItem)
	{
		QModelIndex parentFolderIndex = m_TreeModel.parent(m_TreeModel.FindIndex<EntityTreeItemData *>(pItemData, 0));
		EntityTreeItemData *pParentFolderItemData = m_TreeModel.data(parentFolderIndex, Qt::UserRole).value<EntityTreeItemData *>();

		pParentFolderItemData->SetText(sNewName);

		QList<TreeModelItemData *> arrayChildrenList = m_TreeModel.GetItemsRecursively(parentFolderIndex);
		for(TreeModelItemData *pItemData : arrayChildrenList)
			pItemData->SetText(sNewName);
	}
	else
		pItemData->SetText(sNewName);
}

QString EntityModel::GenerateCodeName(QString sDesiredName) const
{
	return m_TreeModel.GenerateCodeName(sDesiredName);
}

QString EntityModel::GenerateSrc_FileIncludes() const
{
	QString sSrc;

	QList<EntityTreeItemData *> itemList, shapeList, layoutList;
	m_TreeModel.GetTreeItemData(itemList, shapeList, layoutList);

	QStringList sIncludeList;
	if(m_eBaseClass == ENTBASECLASS_Custom)
		sIncludeList += m_sCustomBaseClass + ".h";

	for(EntityTreeItemData *pItem : itemList)
	{
		if(pItem->GetType() != ITEM_SubEntity)
			continue;

		QString sIncludeFileName = "hy_" + pItem->GetHyNodeTypeName(false) + ".h";
		sIncludeList.append(sIncludeFileName);
	}
	sIncludeList.removeDuplicates();

	for(QString sInclude : sIncludeList)
		sSrc += "#include \"" + sInclude + "\"\n";

	return sSrc;
}

QString EntityModel::GenerateSrc_StateEnums() const
{
	// Just print states as comments instead of declaring an enum
	QString sSrc;
	for(int i = 0; i < m_StateList.size(); ++i)
		sSrc += "// State " + QString::number(i) + ((i < 10) ? ":  " : ": ") + m_StateList[i]->GetName() + "\n";

	//QString sSrc;
	//sSrc += "\tenum " + m_ItemRef.GetName(false) + "State\n\t{\n\t";
	//for(int i = 0; i < m_StateList.size(); ++i)
	//{
	//	sSrc += "\t\tSTATE_" + m_StateList[i]->GetName();
	//	if(i == 0)
	//		sSrc += " = 0";
	//	if(i < m_StateList.size() - 1)
	//		sSrc += ",\n";
	//}
	//sSrc += "\n\t};";

	return sSrc;
}

QString EntityModel::GenerateSrc_MemberVariables() const
{
	QString sSrc;

	QList<EntityTreeItemData *> itemList, shapeList, layoutList;
	m_TreeModel.GetTreeItemData(itemList, shapeList, layoutList);
	itemList.append(shapeList);
	EntityTreeItemData *pCurArray = nullptr;
	for(EntityTreeItemData *pItem : itemList)
	{
		if(pItem->GetEntType() == ENTTYPE_FusedItem || pItem->IsLayoutItem() || pItem->GetType() == ITEM_PrimLayer)
			continue;

		if(pCurArray)
		{
			if(pCurArray->GetCodeName() == pItem->GetCodeName())
				continue;
			pCurArray = nullptr;
		}

		sSrc += "\t";
		QString sType = pItem->GetHyNodeTypeName(true);
		sSrc += sType;
		const int iNUM_TAB_WIDTH = 7;
		int iNumTabs = iNUM_TAB_WIDTH - (sType.length() / 4); // Do 'iNUM_TAB_WIDTH' tabs (minus sType's length / 4) to align the variable names
		if(iNumTabs > 0)
		{
			for(int i = 0; i < iNumTabs; ++i)
				sSrc += "\t";
		}
		else
			sSrc += " ";
		sSrc += pItem->GetCodeName();
		if(pItem->GetEntType() == ENTTYPE_ArrayItem)
		{
			sSrc += "[" + QString::number(m_TreeModel.GetArrayFolderTreeItem(pItem)->GetNumChildren()) + "];\n";
			pCurArray = pItem;
		}
		else if(pItem->GetEntType() != ENTTYPE_SubItem)
			sSrc += ";\n";
	}

	return sSrc;
}

QString EntityModel::GenerateSrc_AccessorDecl() const
{
	QString sSrc;
	QList<EntityTreeItemData *> itemList, shapeList, layoutList;
	m_TreeModel.GetTreeItemData(itemList, shapeList, layoutList);
	itemList.append(shapeList);

	QStringList arrayList;
	for(EntityTreeItemData *pItem : itemList)
	{
		if(pItem->GetEntType() == ENTTYPE_FusedItem)
			continue;

		QString sCodeName = pItem->GetCodeName();
		if(sCodeName.startsWith("m_"))
			sCodeName.remove(0, 2);

		if(pItem->GetEntType() == ENTTYPE_ArrayItem)
		{
			if(arrayList.contains(sCodeName) == false)
			{
				sSrc += "\n\t" + pItem->GetHyNodeTypeName(true) +
					(pItem->GetDeclarationType() == ENTDECLTYPE_Static ? " &" : " *") +
					"Get" + sCodeName + "(int iIndex);";
				
				arrayList.push_back(sCodeName);
			}
		}
		else if(pItem->IsLayoutItem() == false && pItem->GetEntType() != ENTTYPE_SubItem)
		{
			sSrc += "\n\t" + pItem->GetHyNodeTypeName(true) +
				(pItem->GetDeclarationType() == ENTDECLTYPE_Static ? " &" : " *") +
				"Get" + sCodeName + "();";
		}
	}

	return sSrc;
}

QString EntityModel::GenerateSrc_AccessorDefinition(QString sClassName) const
{
	QString sSrc;
	QList<EntityTreeItemData *> itemList, shapeList, layoutList;
	m_TreeModel.GetTreeItemData(itemList, shapeList, layoutList);
	itemList.append(shapeList);

	QStringList arrayList;
	for(EntityTreeItemData *pItem : itemList)
	{
		if(pItem->GetEntType() == ENTTYPE_FusedItem || pItem->IsLayoutItem() || pItem->GetEntType() == ENTTYPE_SubItem)
			continue;

		QString sCodeName = pItem->GetCodeName();
		if(sCodeName.startsWith("m_"))
			sCodeName.remove(0, 2);

		if(pItem->GetEntType() == ENTTYPE_ArrayItem)
		{
			if(arrayList.contains(sCodeName) == false)
			{
				sSrc += "\n" + pItem->GetHyNodeTypeName(true) +
					(pItem->GetDeclarationType() == ENTDECLTYPE_Static ? " &" : " *") +
					sClassName + "::Get" + sCodeName + "(int iIndex)\n{";
				sSrc += "\n\tHyAssert(iIndex >= 0 && iIndex < " + QString::number(pItem->GetNumArrayItems()) + ", \"" + sClassName + "::Get" + sCodeName + " tried to access an array element '\" << iIndex << \"' which is out of bounds.\");";
				sSrc += "\n\treturn " + pItem->GetCodeName() + "[iIndex];";
				sSrc += "\n}";

				arrayList.push_back(sCodeName);
			}
		}
		else if(pItem->IsLayoutItem() == false)
		{
			sSrc += "\n" + pItem->GetHyNodeTypeName(true) +
				(pItem->GetDeclarationType() == ENTDECLTYPE_Static ? " &" : " *") +
				sClassName + "::Get" + sCodeName + "() { return " + pItem->GetCodeName() + "; }";
		}
	}
	return sSrc;
}

QString EntityModel::GenerateSrc_CallbacksDecl() const
{
	QString sSrc;
	for(QString *pCallback : m_CallbacksList)
		sSrc += "\n\tvirtual void " + *pCallback + "() { }";

	return sSrc;
}

QString EntityModel::GenerateSrc_MemberInitializerList() const
{
	QString sSrc;
	switch(m_eBaseClass)
	{
	case ENTBASECLASS_HyEntity2d:
		sSrc += " :\n\t" + ENTITYBASECLASSTYPE_STRINGS[ENTBASECLASS_HyEntity2d] + "(pParent)";
		break;

	case ENTBASECLASS_HyActor2d:
		sSrc += " :\n\t" + ENTITYBASECLASSTYPE_STRINGS[ENTBASECLASS_HyActor2d] + "(pParent)";
		break;

	case ENTBASECLASS_HyGui: {
		EntityTreeItemData *pFusedItemData = m_TreeModel.GetAllFusedItemData()[ENTBASECLASS_HyGui];
		HyOrientation eOrient = HYORIENT_Horizontal;
		if(m_CtorKeyFramesMap.contains(pFusedItemData))
		{
			QJsonValue val = static_cast<const EntityStateData *>(GetStateData(0))->GetDopeSheetScene().GetKeyFrameProperty(pFusedItemData, -1, "Layout", "Orientation");
			eOrient = HyGlobal::GetOrientationFromString(val.toString());
			if(eOrient == HYORIENT_Null)
				eOrient = HYORIENT_Horizontal;
		}

		// Check ctor for root layout's "Panel/Setup" to be applied in member initalizer list
		QJsonObject panelInitObj = static_cast<const EntityStateData *>(GetStateData(0))->GetDopeSheetScene().GetKeyFrameProperty(m_TreeModel.GetRootTreeItemData(), -1, "Panel", "Setup").toObject();
		if(eOrient == HYORIENT_Horizontal)
			sSrc += " :\n\t" + ENTITYBASECLASSTYPE_STRINGS[ENTBASECLASS_HyGui] + "(HYORIENT_Horizontal, " + DeserializePanelInitAsRuntimeCode(panelInitObj) + ")";
		else
			sSrc += " :\n\t" + ENTITYBASECLASSTYPE_STRINGS[ENTBASECLASS_HyGui] + "(HYORIENT_Vertical, " + DeserializePanelInitAsRuntimeCode(panelInitObj) + ")";
		break; }

	case ENTBASECLASS_Custom:
		sSrc += " :\n\t" + GetCustomBaseClass() + "(pParent)";
		break;

	default:
		HyGuiLog("EntityModel::GenerateSrc_MemberInitializerList() - Unhandled base class type: " % HyGlobal::GetEntityBaseClassName(m_eBaseClass), LOGTYPE_Error);
		break;
	}

	if(m_bEnableAnimStates)
	{
		int iFramesPerSec = GetItem().GetProject().GetEntityUpdatesPerSec();
		sSrc += ",\n\tm_fTIMELINE_FRAME_DURATION(" + QString::number(1.0 / iFramesPerSec, 'f') + "f)";
		sSrc += ",\n\tm_fpTimelineUpdate(nullptr)";
		sSrc += ",\n\tm_fTimelineFrameTime(0.0f)";
		sSrc += ",\n\tm_uiTimelineFrame(0)";
		sSrc += ",\n\tm_bTimelinePaused(false)";
		sSrc += ",\n\tm_uiTimelineFinalFrame(0)";
	}

	QList<EntityTreeItemData *> itemList, shapeList, layoutList;
	m_TreeModel.GetTreeItemData(itemList, shapeList, layoutList);
	itemList.append(shapeList);
	EntityTreeItemData *pCurArray = nullptr;
	for(EntityTreeItemData *pItem : itemList)
	{
		if(pItem->GetEntType() == ENTTYPE_FusedItem || pItem->IsLayoutItem() || pItem->GetEntType() == ENTTYPE_SubItem)
			continue;

		if(pCurArray)
		{
			if(pCurArray->GetCodeName() != pItem->GetCodeName())
			{
				sSrc += "},\n\t" + pItem->GetCodeName();
				pCurArray = nullptr;
			}
		}
		else
			sSrc += ",\n\t" + pItem->GetCodeName();

		TreeModelItemData *pReferencedItemData = GetItem().GetProject().FindItemData(pItem->GetReferencedItemUuid());
		QString sInitialization;
		switch(pItem->GetType())
		{
		case ITEM_PrimNode:
		case ITEM_ShapeFixture:
		case ITEM_ChainFixture:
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
			sInitialization = "(this)";
			break;

		case ITEM_SubEntity:
			if(pReferencedItemData && pReferencedItemData->IsProjectItemData() && static_cast<EntityModel *>(static_cast<ProjectItemData *>(pReferencedItemData)->GetModel())->IsAnimStatesEnabled())
			{
				// Look for the starting state by checking the ctor properties - NOTE: it's being applied in the member initializer list
				int iStartingState = 0;
				if(m_CtorKeyFramesMap.contains(pItem))
				{
					QJsonObject ctorObj = m_CtorKeyFramesMap[pItem];
					if(ctorObj.contains("Timeline"))
					{
						QJsonObject timelineObj = ctorObj["Timeline"].toObject();
						if(timelineObj.contains("State"))
							iStartingState = timelineObj["State"].toInt();
					}
				}

				sInitialization = "(" + QString::number(iStartingState) + ", this)";
			}
			else
				sInitialization = "(this)";
			break;

		case ITEM_Audio:
		case ITEM_Text:
		case ITEM_Spine:
		case ITEM_Sprite:
		case ITEM_TileMap:
			if(pReferencedItemData == nullptr || pReferencedItemData->IsProjectItemData() == false)
				HyGuiLog("EntityModel::GenerateSrc_MemberInitializerList() - Could not find referenced project item for: " % pItem->GetCodeName(), LOGTYPE_Error);
			else
			{
				QString sItemPath = static_cast<ProjectItemData *>(pReferencedItemData)->GetName(true);
				sInitialization = "(HyNodePath(\"" + sItemPath + "\"), this)";
			}
			break;

		case ITEM_AtlasFrame:
			if(pReferencedItemData == nullptr || pReferencedItemData->IsAssetItem() == false)
			{
				HyGuiLog("EntityModel::GenerateSrc_MemberInitializerList() - Could not find referenced asset item for: " % pItem->GetCodeName(), LOGTYPE_Error);
				break;
			}
			sInitialization = "(" + QString::number(static_cast<IAssetItemData *>(pReferencedItemData)->GetChecksum()) + ", " + QString::number(static_cast<IAssetItemData *>(pReferencedItemData)->GetBankId()) + ", this)";
			break;

		case ITEM_PointFixture:
			sInitialization = "(0.0f, 0.0f)";
			break;

		default:
			HyGuiLog("EntityModel::GenerateSrc_MemberInitializerList() - Unhandled item type: " % HyGlobal::ItemName(pItem->GetType(), false), LOGTYPE_Error);
			break;
		}
		
		if(pItem->GetEntType() != ENTTYPE_ArrayItem)
			sSrc += sInitialization;
		else
		{
			if(pCurArray == nullptr)
				sSrc += "{";
			else
				sSrc += ", ";

			sSrc += pItem->GetHyNodeTypeName(true) + sInitialization;
			pCurArray = pItem;
		}
	}

	if(pCurArray)
		sSrc += "}";

	return sSrc;
}

QString EntityModel::GenerateSrc_Ctor() const
{
	QString sSrc;

	// For every PrimNode, initialize the number of layers it will have
	QModelIndex index = m_TreeModel.FindIndex<EntityTreeItemData *>(m_TreeModel.GetRootTreeItemData(), 0);
	QList<TreeModelItemData *> allItemsList = m_TreeModel.GetItemsRecursively(index);
	for(TreeModelItemData *pTreeItemData : allItemsList)
	{
		if(static_cast<EntityTreeItemData *>(pTreeItemData)->GetEntType() == ENTTYPE_ArrayFolder)
			continue;

		if(pTreeItemData->GetType() == ITEM_PrimNode)
		{
			EntityTreeItemData *pPrimNode = static_cast<EntityTreeItemData *>(pTreeItemData);

			QString sCodeName;
			if(pPrimNode->GetEntType() == ENTTYPE_ArrayItem)
				sCodeName = pPrimNode->GetCodeName() % "[" % QString::number(pPrimNode->GetArrayIndex()) % "]";
			else
				sCodeName = pPrimNode->GetCodeName();

			EntityItemDeclarationType eDeclType = pPrimNode->GetDeclarationType();
			QString sDeref = (pPrimNode->GetDeclarationType() == ENTDECLTYPE_Static) ? "." : "->";
			int iNumChildren = static_cast<int>(m_TreeModel.FindPrimLayers(pPrimNode).size());
			sSrc += sCodeName + sDeref + "SetNumLayers(" + QString::number(iNumChildren) + ");\n\t";
		}
	}

	bool bVertListDeclared = false;

	// CALL IN THIS ORDER:
	// 1: Standard Properties
	for(auto iter = m_CtorKeyFramesMap.begin(); iter != m_CtorKeyFramesMap.end(); ++iter)
		sSrc += GenerateSrc_SetProperties(true, bVertListDeclared, iter.key(), iter.value(), "\n\t");

	if(m_bEnableAnimStates)
	{
		// 2: Root Entity Timeline Events - Needs to be invoked in this order: Pause, SetState, SetFrame
		QString sTimeLineFrameSrc;
		if(m_CtorKeyFramesMap.contains(m_TreeModel.GetRootTreeItemData()))
		{
			bool bStateExplicitlySet = false;
			QJsonObject rootPropsObj = m_CtorKeyFramesMap[m_TreeModel.GetRootTreeItemData()];
			for(QString sCategoryName : rootPropsObj.keys())
			{
				if(sCategoryName == "Timeline")
				{
					QJsonObject timelineObj = rootPropsObj["Timeline"].toObject();

					if(timelineObj.contains("Pause"))
						sSrc += "SetTimelinePause(" + QString(timelineObj["Pause"].toBool() ? "true" : "false") + ");" + "\n\t";

					if(timelineObj.contains("State"))
					{
						sSrc += "SetState(" + QString::number(timelineObj["State"].toInt()) + ");" + "\n\t";
						bStateExplicitlySet = true;
					}

					if(timelineObj.contains("Frame"))
						sTimeLineFrameSrc += "SetTimelineFrame(" + QString::number(timelineObj["Frame"].toInt()) + ");" + "\n\t";
				}
			}

			if(bStateExplicitlySet == false)
				sSrc += "SetState(iDefaultStateIndex);";
		}
		else
			sSrc += "SetState(iDefaultStateIndex);";

		sSrc += sTimeLineFrameSrc;
	}
	
	return sSrc;
}

// NOTE: The listed 5 functions below share logic that process all item properties. Any updates should reflect to all of them
//       Specifically any Category/Property naming changes, node API changes, etc. TODO: Create data structure of unique IDs + name pairs
//             - EntityTreeItemData::InitalizePropertyModel
//             - EntityModel::GenerateSrc_SetStateImpl
//             - EntityModel::GenerateSrc_SetProperties
//             - EntityDrawItem::ExtractPropertyData
//             - ExtrapolateProperties
QString EntityModel::GenerateSrc_SetStateImpl() const
{
	QString sSrc = "switch(m_uiState)\n\t{";

	for(int i = 0; i < GetNumStates(); ++i)
	{
		const EntityDopeSheetScene &entDopeSheetSceneRef = static_cast<const EntityStateData *>(GetStateData(i))->GetDopeSheetScene();

		sSrc += "\n\tcase " + QString::number(i) + ": // " + m_StateList[i]->GetName() + "\n\t\t";

		sSrc += "m_uiTimelineFinalFrame = " + QString::number(entDopeSheetSceneRef.GetFinalFrame()) + ";\n\t\t";
		sSrc += "m_fpTimelineUpdate = [this]()\n\t\t{\n\t\t\t";

		sSrc += "std::vector<glm::vec2> vertList;\n\t\t\t";
		bool bVertListDeclared = true;
		sSrc += "switch(m_uiTimelineFrame)\n\t\t\t{\n\t\t\t";
		sSrc += "default:\n\t\t\t\tbreak;\n\n\t\t\t";

		QMap<int, QMap<EntityTreeItemData *, QJsonObject>> propertiesMapByFrame = entDopeSheetSceneRef.GetKeyFrameMapPropertiesByFrame();
		const QMap<int, QList<QString *>> &callbacksMap = entDopeSheetSceneRef.GetCallbacksMap();

		QList<int> callbacksFrameIndexList = callbacksMap.keys();
		QList<int> frameList = propertiesMapByFrame.keys();

		// Combine and remove duplicates
		QSet<int> frameSet(callbacksFrameIndexList.begin(), callbacksFrameIndexList.end());
		frameSet.unite(QSet<int>(frameList.begin(), frameList.end()));
		frameList = QList<int>(frameSet.begin(), frameSet.end());

		std::sort(frameList.begin(), frameList.end()); // Then sort by frame index (they're unsorted because of the combine and toList())
		for(int iFrameIndex : frameList)
		{
			sSrc += "case " + QString::number(iFrameIndex) + ":\n\t\t\t\t";

			// CALL IN THIS ORDER:
			// 1: Standard Properties
			if(propertiesMapByFrame.contains(iFrameIndex))
			{
				for(QMap<EntityTreeItemData *, QJsonObject>::const_iterator iter = propertiesMapByFrame[iFrameIndex].begin(); iter != propertiesMapByFrame[iFrameIndex].end(); ++iter)
					sSrc += GenerateSrc_SetProperties(false, bVertListDeclared, iter.key(), iter.value(), "\n\t\t\t\t");
			}

			// 2: Callbacks
			if(callbacksFrameIndexList.contains(iFrameIndex))
			{
				QList<QString *> sCallbacks = callbacksMap[iFrameIndex];
				for(const QString *pCallback : sCallbacks)
					sSrc += *pCallback + "();\n\t\t\t\t";
			}

			// 3: Root Entity Timeline Events - Needs to be invoked in this order: Pause, SetState, SetFrame
			if(propertiesMapByFrame.contains(iFrameIndex) && propertiesMapByFrame[iFrameIndex].contains(m_TreeModel.GetRootTreeItemData()))
			{
				QJsonObject rootPropsObj = propertiesMapByFrame[iFrameIndex][m_TreeModel.GetRootTreeItemData()];
				for(QString sCategoryName : rootPropsObj.keys())
				{
					if(sCategoryName == "Timeline")
					{
						QJsonObject timelineObj = rootPropsObj["Timeline"].toObject();

						if(timelineObj.contains("Pause"))
							sSrc += "SetTimelinePause(" + QString(timelineObj["Pause"].toBool() ? "true" : "false") + ");" + "\n\t\t\t\t";

						if(timelineObj.contains("State"))
							sSrc += "SetState(" + QString::number(timelineObj["State"].toInt()) + ");" + "\n\t\t\t\t";

						if(timelineObj.contains("Frame"))
							sSrc += "SetTimelineFrame(" + QString::number(timelineObj["Frame"].toInt()) + ");" + "\n\t\t\t\t";
					}
				}
			}

			sSrc += "break;\n\n\t\t\t";
		}

		sSrc += "}\n\t\t"; // End switch(m_uiTimelineFrame)

		sSrc += "};\n\t\t"; // End m_fpTimelineUpdate
		sSrc += "break;\n"; // End case m_uiState
	}
	sSrc += "\t}"; // End switch(m_uiState)

	return sSrc;
}

// NOTE: The listed 5 functions below share logic that process all item properties. Any updates should reflect to all of them
//       Specifically any Category/Property naming changes, node API changes, etc. TODO: Create data structure of unique IDs + name pairs
//             - EntityTreeItemData::InitalizePropertyModel
//             - EntityModel::GenerateSrc_SetStateImpl
//             - EntityModel::GenerateSrc_SetProperties
//             - EntityDrawItem::ExtractPropertyData
//             - ExtrapolateProperties
QString EntityModel::GenerateSrc_SetProperties(bool bIsCtor, bool &bVertListDeclaredRef, EntityTreeItemData *pItemData, QJsonObject propObj, QString sNewLine) const
{
	QString sSrc;

	QString sCodeName;
	if(pItemData->GetEntType() != ENTTYPE_Root)
	{
		int iArrayIndex = -1;
		if(pItemData->GetEntType() == ENTTYPE_ArrayItem)
			iArrayIndex = pItemData->GetArrayIndex();
		else if(pItemData->GetType() == ITEM_PrimLayer)
		{
			EntityTreeItemData *pPrimNode = GetTreeModel().FindPrimNode(pItemData);
			if(pPrimNode->GetEntType() == ENTTYPE_ArrayItem)
				iArrayIndex = pPrimNode->GetArrayIndex();
		}
		
		if(pItemData->GetDeclarationType() == ENTDECLTYPE_Referenced)
		{
			// First find the sub-entity that contains pItemData
			EntityTreeItemData *pSubEntity = pItemData;
			do
			{
				EntityItemDeclarationType eDeclType = ENTDECLTYPE_Unknown;
				QJsonObject itemDescObj;
				pSubEntity->InsertJsonInfo_Desc(itemDescObj);
				TreeModelItemData *pFoundItemData = GetItem().GetProject().FindItemData(QUuid(itemDescObj["itemUUID"].toString()));
				int iArrayIndex = -1;
				if(pFoundItemData)
				{
					eDeclType = static_cast<EntityTreeItemData *>(pFoundItemData)->GetDeclarationType();
					iArrayIndex = static_cast<EntityTreeItemData *>(pFoundItemData)->GetArrayIndex();
				}

				QString sSyntaxCodeName = pSubEntity->GetCodeName();
				if(sSyntaxCodeName.startsWith("m_"))
					sSyntaxCodeName.remove(0, 2);

				if(iArrayIndex >= 0)
				{
					if(eDeclType == ENTDECLTYPE_Static)
						sCodeName.prepend("Get" + sSyntaxCodeName + "(" + QString::number(iArrayIndex) + ").");
					else
						sCodeName.prepend("Get" + sSyntaxCodeName + "(" + QString::number(iArrayIndex) + ")->");
				}
				else
				{
					if(eDeclType == ENTDECLTYPE_Static)
						sCodeName.prepend("Get" + sSyntaxCodeName + "().");
					else
						sCodeName.prepend("Get" + sSyntaxCodeName + "()->");
				}

				QModelIndex index = GetTreeModel().FindIndex<EntityTreeItemData *>(pSubEntity, 0);
				pSubEntity = GetTreeModel().data(index.parent(), Qt::UserRole).value<EntityTreeItemData *>();
				if(pSubEntity == nullptr)
					HyGuiLog("EntityModel::GenerateSrc_SetProperties() - Could not find parent of referenced item: " % pItemData->GetCodeName(), LOGTYPE_Error);
			}
			while(pSubEntity && pSubEntity->GetDeclarationType() == ENTDECLTYPE_Referenced);
			if(pSubEntity == nullptr)
				return sSrc;

			if(pSubEntity->GetDeclarationType() == ENTDECLTYPE_Static)
				sCodeName.prepend(pSubEntity->GetCodeName() + ".");
			else
				sCodeName.prepend(pSubEntity->GetCodeName() + "->");
		}
		else
		{
			if(iArrayIndex >= 0)
				sCodeName = pItemData->GetCodeName() % "[" % QString::number(iArrayIndex) % "]";
			else
				sCodeName = pItemData->GetCodeName();
		}

		if(pItemData->GetType() == ITEM_PointFixture)
			sCodeName += " = ";
		else
		{
			if(pItemData->GetDeclarationType() == ENTDECLTYPE_Static || pItemData->GetDeclarationType() == ENTDECLTYPE_Referenced)
				sCodeName += ".";
			else
				sCodeName += "->";
		}
	}


	// Handle "Timeline" properties first before other properties. NOTE: Any root entity "Timeline" properties are handled last
	if(propObj.contains("Timeline") && pItemData->GetEntType() != ENTTYPE_Root)
	{
		QJsonObject timelineObj = propObj["Timeline"].toObject();
		// NOTE: Invoke in this order: Pause, SetState, SetFrame
		if(timelineObj.contains("Pause"))
			sSrc += sCodeName + "SetTimelinePause(" + (timelineObj["Pause"].toBool() ? "true" : "false") + ");" + sNewLine;
		if(bIsCtor == false && timelineObj.contains("State"))
			sSrc += sCodeName + "SetState(" + QString::number(timelineObj["State"].toInt()) + ");" + sNewLine;
		if(timelineObj.contains("Frame"))
			sSrc += sCodeName + "SetTimelineFrame(" + QString::number(timelineObj["Frame"].toInt()) + ");" + sNewLine;
	}

	for(QString sCategoryName : propObj.keys())
	{
		if(sCategoryName == "Common")
		{
			QJsonObject commonObj = propObj["Common"].toObject();

			if(commonObj.contains("Update During Paused"))
				sSrc += sCodeName + "SetPauseUpdate(" + (commonObj["Update During Paused"].toBool() ? "true" : "false") + ");" + sNewLine;

			if(commonObj.contains("User Tag"))
			{
				sSrc += "#ifdef HY_ENABLE_USER_TAGS" + sNewLine;
				sSrc += sCodeName + "SetTag(" + QString::number(commonObj["User Tag"].toInt()) + ");" + sNewLine;
				sSrc += "#endif" + sNewLine;
			}
		}
		else if(sCategoryName == "Transformation")
		{
			QJsonObject transformObj = propObj["Transformation"].toObject();
			if(transformObj.contains("Position"))
			{
				QJsonArray posArray = transformObj["Position"].toArray();
				sSrc += sCodeName + "pos.Set(" + QString::number(posArray[0].toDouble(), 'f') + "f, " + QString::number(posArray[1].toDouble(), 'f') + "f);" + sNewLine;
			}
			if(transformObj.contains("Scale"))
			{
				QJsonArray scaleArray = transformObj["Scale"].toArray();
				sSrc += sCodeName + "scale.Set(" + QString::number(scaleArray[0].toDouble(), 'f') + "f, " + QString::number(scaleArray[1].toDouble(), 'f') + "f);" + sNewLine;
			}
			if(transformObj.contains("Rotation"))
				sSrc += sCodeName + "rot.Set(" + QString::number(transformObj["Rotation"].toDouble(), 'f') + "f);" + sNewLine;
		}
		else if(sCategoryName == "Body")
		{
			QJsonObject bodyObj = propObj["Body"].toObject();
			if(bodyObj.contains("Visible"))
				sSrc += sCodeName + "SetVisible(" + (bodyObj["Visible"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(bodyObj.contains("Color Tint"))
			{
				QJsonArray colorArray = bodyObj["Color Tint"].toArray();
				sSrc += sCodeName + "SetTint(HyColor(" + QString::number(colorArray[0].toInt()) + ", " + QString::number(colorArray[1].toInt()) + ", " + QString::number(colorArray[2].toInt()) + "));" + sNewLine;
			}
			if(bodyObj.contains("Alpha"))
				sSrc += sCodeName + "alpha.Set(" + QString::number(bodyObj["Alpha"].toDouble(), 'f') + "f);" + sNewLine;
			if(bodyObj.contains("Override Display Order"))
				sSrc += sCodeName + "SetDisplayOrder(" + QString::number(bodyObj["Override Display Order"].toInt()) + ");" + sNewLine;
		}
		else if(sCategoryName == "Physics")
		{
			QJsonObject physicsObj = propObj["Physics"].toObject();
			if(physicsObj.contains("Type"))
			{
				sSrc += sCodeName + "physics.SetType(";
				switch(physicsObj["Type"].toInt())
				{
				case HYBODY_Static:		sSrc += "HYBODY_Static";	break;
				case HYBODY_Kinematic:	sSrc += "HYBODY_Kinematic";	break;
				case HYBODY_Dynamic:	sSrc += "HYBODY_Dynamic";	break;
				}
				sSrc += ");" + sNewLine;
			}
			if(physicsObj.contains("Fixed Rotation"))
				sSrc += sCodeName + "physics.SetFixedRotation(" + (physicsObj["Fixed Rotation"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(physicsObj.contains("Initially Awake"))
				sSrc += sCodeName + "physics.SetAwake(" + (physicsObj["Initially Awake"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(physicsObj.contains("Allow Sleep"))
				sSrc += sCodeName + "physics.SetSleepingAllowed(" + (physicsObj["Allow Sleep"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(physicsObj.contains("Gravity Scale"))
				sSrc += sCodeName + "physics.SetGravityScale(" + QString::number(physicsObj["Gravity Scale"].toDouble(), 'f') + "f);" + sNewLine;
			if(physicsObj.contains("Dynamic CCD"))
				sSrc += sCodeName + "physics.SetCcd(" + (physicsObj["Dynamic CCD"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(physicsObj.contains("Linear Damping"))
				sSrc += sCodeName + "physics.SetLinearDamping(" + QString::number(physicsObj["Linear Damping"].toDouble(), 'f') + "f);" + sNewLine;
			if(physicsObj.contains("Angular Damping"))
				sSrc += sCodeName + "physics.SetAngularDamping(" + QString::number(physicsObj["Angular Damping"].toDouble(), 'f') + "f);" + sNewLine;
			if(physicsObj.contains("Linear Velocity"))
			{
				QJsonArray velArray = physicsObj["Linear Velocity"].toArray();
				sSrc += sCodeName + "physics.SetVel(" + QString::number(velArray[0].toDouble(), 'f') + "f, " + QString::number(velArray[1].toDouble(), 'f') + "f);" + sNewLine;
			}
			if(physicsObj.contains("Angular Velocity"))
				sSrc += sCodeName + "physics.SetAngVel(" + QString::number(physicsObj["Angular Velocity"].toDouble(), 'f') + "f);" + sNewLine;
			if(physicsObj.contains("Activate/Deactivate"))
			{
				if(physicsObj["Activate/Deactivate"].toBool())
					sSrc += sCodeName + "physics.Activate();" + sNewLine;
				else
					sSrc += sCodeName + "physics.Deactivate();" + sNewLine;
			}
		}
		else if(sCategoryName == "Entity")
		{
			QJsonObject entityObj = propObj["Entity"].toObject();
			if(entityObj.contains("Mouse Input"))
			{
				if(entityObj["Mouse Input"].toBool())
					sSrc += sCodeName + "EnableMouseInput();" + sNewLine;
				else
					sSrc += sCodeName + "DisableMouseInput();" + sNewLine;
			}
		}
		else if(sCategoryName == ENTITYBASECLASSCATEGORY_STRINGS[ENTBASECLASS_HyActor2d])
		{
			QJsonObject actorObj = propObj[ENTITYBASECLASSCATEGORY_STRINGS[ENTBASECLASS_HyActor2d]].toObject();
			if(actorObj.contains("Jump") && actorObj["Jump"].toBool() == true)
				sSrc += sCodeName + "Jump();" + sNewLine;
			
			if(actorObj.contains("Size"))
			{
				QJsonArray sizeArray = actorObj["Size"].toArray();
				sSrc += sCodeName + "SetSize(" + QString::number(sizeArray[0].toDouble(), 'f') + "f, " + QString::number(sizeArray[1].toDouble(), 'f') + "f);" + sNewLine;
			}
		}
		else if(sCategoryName == "Primitive Layer")
		{
			QJsonObject primitiveObj = propObj["Primitive Layer"].toObject();
			if(primitiveObj.contains("Data"))
				sSrc += DeserializeShapeDataAsRuntimeCode(bVertListDeclaredRef, pItemData, sCodeName, primitiveObj["Data"].toObject(), sNewLine);
			if(primitiveObj.contains("Offset"))
			{
				QJsonArray offsetArray = primitiveObj["Offset"].toArray();
				EntityTreeItemData *pPrimNode = nullptr;
				int iLayerIndex = m_TreeModel.GetPrimLayerIndex(pItemData, pPrimNode);
				sSrc += sCodeName + "SetLayerOffset(" + QString::number(iLayerIndex) + ", " + QString::number(offsetArray[0].toDouble(), 'f') + "f, " + QString::number(offsetArray[1].toDouble(), 'f') + "f);" + sNewLine;
			}
			if(primitiveObj.contains("Visible"))
			{
				EntityTreeItemData *pPrimNode = nullptr;
				int iLayerIndex = m_TreeModel.GetPrimLayerIndex(pItemData, pPrimNode);
				QString sVisibleParam = primitiveObj["Visible"].toBool() ? "true" : "false";
				sSrc += sCodeName + "SetLayerVisible(" + QString::number(iLayerIndex) + ", " + sVisibleParam + ");" + sNewLine;
			}
			if(primitiveObj.contains("Color"))
			{
				QJsonArray colorArray = primitiveObj["Color"].toArray();
				EntityTreeItemData *pPrimNode = nullptr;
				int iLayerIndex = m_TreeModel.GetPrimLayerIndex(pItemData, pPrimNode);
				sSrc += sCodeName + "SetLayerColor(" + QString::number(iLayerIndex) + ", HyColor(" + QString::number(colorArray[0].toInt()) + ", " + QString::number(colorArray[1].toInt()) + ", " + QString::number(colorArray[2].toInt()) + "));" + sNewLine;
			}
			if(primitiveObj.contains("Alpha"))
			{
				EntityTreeItemData *pPrimNode = nullptr;
				int iLayerIndex = m_TreeModel.GetPrimLayerIndex(pItemData, pPrimNode);
				sSrc += sCodeName + "SetLayerAlpha(" + QString::number(iLayerIndex) + ", " + QString::number(primitiveObj["Alpha"].toDouble(), 'f') + "f);" + sNewLine;
			}
		}
		else if(sCategoryName == "Shape")
		{
			QJsonObject shapeObj = propObj["Shape"].toObject();
			if(shapeObj.contains("Data"))
				sSrc += DeserializeShapeDataAsRuntimeCode(bVertListDeclaredRef, pItemData, sCodeName, shapeObj["Data"].toObject(), sNewLine);
		}
		else if(sCategoryName == "Chain")
		{
			QJsonObject chainObj = propObj["Chain"].toObject();
			if(chainObj.contains("Data"))
				sSrc += DeserializeShapeDataAsRuntimeCode(bVertListDeclaredRef, pItemData, sCodeName, chainObj["Data"].toObject(), sNewLine);
		}
		else if(sCategoryName == "Point")
		{
			QJsonObject pointObj = propObj["Point"].toObject();
			if(pointObj.contains("Data"))
			{
				QJsonObject dataObj = pointObj["Data"].toObject();

				QJsonArray floatArray = dataObj["data"].toArray();
				QStringList sFloatList;
				for(int i = 0; i < floatArray.size(); ++i)
					sFloatList.push_back(QString::number(floatArray[i].toDouble(), 'f'));

				if(sFloatList.size() == 2)
					sSrc += sCodeName + "{ " + sFloatList[0] + "f, " + sFloatList[1] + "f };" + sNewLine;
			}
		}
		else if(sCategoryName == "Fixture")
		{
			QJsonObject fixtureObj = propObj["Fixture"].toObject();
			if(fixtureObj.contains("Density"))
				sSrc += sCodeName + "SetDensity(" + QString::number(fixtureObj["Density"].toDouble(), 'f') + "f);" + sNewLine;
			if(fixtureObj.contains("Friction"))
				sSrc += sCodeName + "SetFriction(" + QString::number(fixtureObj["Friction"].toDouble(), 'f') + "f);" + sNewLine;
			if(fixtureObj.contains("Restitution"))
				sSrc += sCodeName + "SetRestitution(" + QString::number(fixtureObj["Restitution"].toDouble(), 'f') + "f);" + sNewLine;
			if(fixtureObj.contains("Restitution Threshold"))
				sSrc += sCodeName + "SetRestitutionThreshold(" + QString::number(fixtureObj["Restitution Threshold"].toDouble(), 'f') + "f);" + sNewLine;
			if(fixtureObj.contains("Sensor"))
				sSrc += sCodeName + "SetSensor(" + (fixtureObj["Sensor"].toBool() ? "true" : "false") + ");" + sNewLine;

			// TODO: filter
			//m_pPropertiesModel->AppendProperty("Fixture", "Filter: Category Mask", PROPERTIESTYPE_int, 0x0001, "The collision category bits for this shape. Normally you would just set one bit", PROPERTIESACCESS_ToggleOff, 0, 0xFFFF, 1, QString(), QString(), QVariant());
			//m_pPropertiesModel->AppendProperty("Fixture", "Filter: Collision Mask", PROPERTIESTYPE_int, 0xFFFF, "The collision mask bits. This states the categories that this shape would accept for collision", PROPERTIESACCESS_ToggleOff, 0, 0xFFFF, 1, QString(), QString(), QVariant());
			//m_pPropertiesModel->AppendProperty("Fixture", "Filter: Group Override", PROPERTIESTYPE_int, 0, "Collision overrides allow a certain group of objects to never collide (negative) or always collide (positive). Zero means no collision override", PROPERTIESACCESS_ToggleOff, std::numeric_limits<int16>::min(), std::numeric_limits<int16>::max(), 1, QString(), QString(), QVariant());
		}
		else if(sCategoryName == "Sprite")
		{
			QJsonObject spriteObj = propObj["Sprite"].toObject();

			if(spriteObj.contains("State"))
				sSrc += sCodeName + "SetState(" + QString::number(spriteObj["State"].toInt()) + ");" + sNewLine;
			if(spriteObj.contains("Frame"))
				sSrc += sCodeName + "SetFrame(" + QString::number(spriteObj["Frame"].toInt()) + ");" + sNewLine;
			if(spriteObj.contains("Anim Pause"))
				sSrc += sCodeName + "SetAnimPause(" + (spriteObj["Anim Pause"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(spriteObj.contains("Anim Rate"))
				sSrc += sCodeName + "SetAnimRate(" + QString::number(spriteObj["Anim Rate"].toDouble(), 'f') + "f);" + sNewLine;
			if(spriteObj.contains("Anim Loop"))
				sSrc += sCodeName + "SetAnimCtrl(" + (spriteObj["Anim Loop"].toBool() ? "HYANIMCTRL_Loop" : "HYANIMCTRL_DontLoop") + ");" + sNewLine;
			if(spriteObj.contains("Anim Reverse"))
				sSrc += sCodeName + "SetAnimCtrl(" + (spriteObj["Anim Reverse"].toBool() ? "HYANIMCTRL_Reverse" : "HYANIMCTRL_DontReverse") + ");" + sNewLine;
			if(spriteObj.contains("Anim Bounce"))
				sSrc += sCodeName + "SetAnimCtrl(" + (spriteObj["Anim Bounce"].toBool() ? "HYANIMCTRL_Bounce" : "HYANIMCTRL_DontBounce") + ");" + sNewLine;
			if(spriteObj.contains("Texture Tiling"))
			{
				QJsonArray textureTilingArray = spriteObj["Texture Tiling"].toArray();
				sSrc += sCodeName + "SetTextureTiling(glm::vec2(" + QString::number(textureTilingArray[0].toDouble(), 'f') + "f, " + QString::number(textureTilingArray[1].toDouble(), 'f') + "f));" + sNewLine;
			}
		}
		else if(sCategoryName == "Text")
		{
			QJsonObject textObj = propObj["Text"].toObject();

			if(textObj.contains("State"))
				sSrc += sCodeName + "SetState(" + QString::number(textObj["State"].toInt()) + ");" + sNewLine;
			if(textObj.contains("Text"))
				sSrc += sCodeName + "SetText(\"" + textObj["Text"].toString() + "\");" + sNewLine;
			if(textObj.contains("Style"))
			{
				HyTextType eTextStyle = HyGlobal::GetTextTypeFromString(textObj["Style"].toString());
				switch(eTextStyle)
				{
				case HYTEXT_Line:
					sSrc += sCodeName + "SetAsLine();" + sNewLine;
					break;
				case HYTEXT_Column:
					if(textObj.contains("Style Dimensions"))
						sSrc += sCodeName + "SetAsColumn(" + QString::number(textObj["Style Dimensions"].toArray()[0].toDouble(), 'f') + "f);" + sNewLine;
					else
						HyGuiLog("Missing Style Dimensions for Text Style: " + textObj["Style"].toString(), LOGTYPE_Error);
					break;
				case HYTEXT_Box:
					if(textObj.contains("Style Dimensions"))
						sSrc += sCodeName + "SetAsBox(" + QString::number(textObj["Style Dimensions"].toArray()[0].toDouble(), 'f') + "f, " + QString::number(textObj["Style Dimensions"].toArray()[1].toDouble(), 'f') + "f, false);" + sNewLine;
					else
						HyGuiLog("Missing Style Dimensions for Text Style: " + textObj["Style"].toString(), LOGTYPE_Error);
					break;
				case HYTEXT_ScaleBox:
					if(textObj.contains("Style Dimensions"))
						sSrc += sCodeName + "SetAsScaleBox(" + QString::number(textObj["Style Dimensions"].toArray()[0].toDouble(), 'f') + "f, " + QString::number(textObj["Style Dimensions"].toArray()[1].toDouble(), 'f') + "f, true);" + sNewLine;
					else
						HyGuiLog("Missing Style Dimensions for Text Style: " + textObj["Style"].toString(), LOGTYPE_Error);
					break;
				case HYTEXT_Vertical:
					sSrc += sCodeName + "SetAsVertical();" + sNewLine;
					break;
				}
			}
			if(textObj.contains("Alignment"))
			{
				HyAlignment eAlignment = HyGlobal::GetAlignmentFromString(textObj["Alignment"].toString());
				switch(eAlignment)
				{
				case HYALIGN_Left:		sSrc += sCodeName + "SetAlignment(HYALIGN_Left);" + sNewLine;	break;
				case HYALIGN_Center:	sSrc += sCodeName + "SetAlignment(HYALIGN_Center);" + sNewLine;	break;
				case HYALIGN_Right:		sSrc += sCodeName + "SetAlignment(HYALIGN_Right);" + sNewLine;	break;
				case HYALIGN_Justify:	sSrc += sCodeName + "SetAlignment(HYALIGN_Justify);" + sNewLine;break;
				default:
					HyGuiLog("EntityModel::GenerateSrc_SetProperties() - Unhandled text alignment: " + textObj["Alignment"].toString(), LOGTYPE_Error);
					break;
				}
			}
			if(textObj.contains("Monospaced Digits"))
				sSrc += sCodeName + "SetMonospacedDigits(" + (textObj["Monospaced Digits"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(textObj.contains("Text Indent"))
				sSrc += sCodeName + "SetTextIndent(" + QString::number(textObj["Text Indent"].toInt()) + ");" + sNewLine;
		}
		else if(sCategoryName == "Textured Quad")
		{
			QJsonObject texturedQuadObj = propObj["Textured Quad"].toObject();
			if(texturedQuadObj.contains("Texture Tiling"))
			{
				QJsonArray textureTilingArray = texturedQuadObj["Texture Tiling"].toArray();
				sSrc += sCodeName + "SetTextureTiling(glm::vec2(" + QString::number(textureTilingArray[0].toDouble(), 'f') + "f, " + QString::number(textureTilingArray[1].toDouble(), 'f') + "f);" + sNewLine;
			}
		}
		else if(sCategoryName == "Spine")
		{
			QJsonObject spineObj = propObj["Spine"].toObject();

			if(spineObj.contains("State"))
				sSrc += sCodeName + "SetState(" + QString::number(spineObj["State"].toInt()) + ");" + sNewLine;
		}
		else if(sCategoryName == "Widget")
		{
			QJsonObject widgetObj = propObj["Widget"].toObject();
			
			if(widgetObj.contains("Enabled"))
				sSrc += sCodeName + "SetEnabled(" + (widgetObj["Enabled"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(widgetObj.contains("KB Focus Allowed"))
				sSrc += sCodeName + "SetKeyboardFocusAllowed(" + (widgetObj["KB Focus Allowed"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(widgetObj.contains("Highlighted"))
				sSrc += sCodeName + "SetHighlighted(" + (widgetObj["Highlighted"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(widgetObj.contains("Hide Disabled"))
				sSrc += sCodeName + "SetHideDisabled(" + (widgetObj["Hide Disabled"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(widgetObj.contains("Hide Hover State"))
				sSrc += sCodeName + "SetHideHoverState(" + (widgetObj["Hide Hover State"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(widgetObj.contains("Hide Down State"))
				sSrc += sCodeName + "SetHideDownState(" + (widgetObj["Hide Down State"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(widgetObj.contains("Hide Highlighted"))
				sSrc += sCodeName + "SetHideHighlighted(" + (widgetObj["Hide Highlighted"].toBool() ? "true" : "false") + ");" + sNewLine;

			if(widgetObj.contains("Size Policy"))
			{
				QJsonObject sizePolicyObj = widgetObj["Size Policy"].toObject();

				QString sHorzSizePolicy;
				switch(HyGlobal::GetSizePolicyFromString(sizePolicyObj["horzPolicy"].toString()))
				{
				case HYSIZEPOLICY_Fixed:			sHorzSizePolicy = "HYSIZEPOLICY_Fixed"; break;
				case HYSIZEPOLICY_Expand:			sHorzSizePolicy = "HYSIZEPOLICY_Expanding"; break;
				case HYSIZEPOLICY_Shrink:			sHorzSizePolicy = "HYSIZEPOLICY_Shrinkable"; break;
				case HYSIZEPOLICY_Flexible:			sHorzSizePolicy = "HYSIZEPOLICY_Flexible"; break;
				case HYSIZEPOLICY_PriorityExpand:	sHorzSizePolicy = "HYSIZEPOLICY_PriorityExpand"; break;
				case HYSIZEPOLICY_PriorityShrink:	sHorzSizePolicy = "HYSIZEPOLICY_PriorityShrink"; break;
				case HYSIZEPOLICY_PriorityFlexible:	sHorzSizePolicy = "HYSIZEPOLICY_PriorityFlexible"; break;
				default:
					HyGuiLog("EntityModel::GenerateSrc_SetProperties() - Unhandled horizontal size policy: " + sizePolicyObj["horzPolicy"].toString(), LOGTYPE_Error);
					break;
				}

				QString sVertSizePolicy;
				switch(HyGlobal::GetSizePolicyFromString(sizePolicyObj["vertPolicy"].toString()))
				{
				case HYSIZEPOLICY_Fixed:			sVertSizePolicy = "HYSIZEPOLICY_Fixed"; break;
				case HYSIZEPOLICY_Expand:			sVertSizePolicy = "HYSIZEPOLICY_Expanding"; break;
				case HYSIZEPOLICY_Shrink:			sVertSizePolicy = "HYSIZEPOLICY_Shrinkable"; break;
				case HYSIZEPOLICY_Flexible:			sVertSizePolicy = "HYSIZEPOLICY_Flexible"; break;
				case HYSIZEPOLICY_PriorityExpand:	sVertSizePolicy = "HYSIZEPOLICY_PriorityExpand"; break;
				case HYSIZEPOLICY_PriorityShrink:	sVertSizePolicy = "HYSIZEPOLICY_PriorityShrink"; break;
				case HYSIZEPOLICY_PriorityFlexible:	sVertSizePolicy = "HYSIZEPOLICY_PriorityFlexible"; break;
				default:
					HyGuiLog("EntityModel::GenerateSrc_SetProperties() - Unhandled vertical size policy: " + sizePolicyObj["vertPolicy"].toString(), LOGTYPE_Error);
					break;
				}
				
				QString sLockProportions = sizePolicyObj["lockProportions"].toBool() ? "true" : "false";
				sSrc += sCodeName + "SetSizePolicy(" + sHorzSizePolicy + ", " + sVertSizePolicy + ", " + sLockProportions + ");" + sNewLine;
			}

			if(widgetObj.contains("Min Size"))
			{
				QJsonArray minSizeArray = widgetObj["Min Size"].toArray();
				sSrc += sCodeName + "SetMinSize(" + QString::number(minSizeArray[0].toInt()) + ", " + QString::number(minSizeArray[1].toInt()) + ");" + sNewLine;
			}
			if(widgetObj.contains("Max Size"))
			{
				QJsonArray maxSizeArray = widgetObj["Max Size"].toArray();
				sSrc += sCodeName + "SetMaxSize(" + QString::number(maxSizeArray[0].toInt()) + ", " + QString::number(maxSizeArray[1].toInt()) + ");" + sNewLine;
			}
		}
		else if(sCategoryName == "Panel")
		{
			QJsonObject panelObj = propObj["Panel"].toObject();

			if(panelObj.contains("Setup"))
				sSrc += sCodeName + "Setup(" + DeserializePanelInitAsRuntimeCode(panelObj["Setup"].toObject()) + ");" + sNewLine;
			if(panelObj.contains("Visible"))
				sSrc += sCodeName + "panel.SetVisible(" + (panelObj["Visible"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(panelObj.contains("Alpha"))
				sSrc += sCodeName + "panel.Alpha(" + QString::number(panelObj["Alpha"].toDouble(), 'f') + "f);" + sNewLine;

			// HyBarMeter
			if(panelObj.contains("Bar Setup"))
				sSrc += sCodeName + "SetupBar(" + DeserializePanelInitAsRuntimeCode(panelObj["Bar Setup"].toObject()) + ");" + sNewLine;
			if(panelObj.contains("Bar Offset"))
				sSrc += sCodeName + "SetBarOffset(" + QString::number(panelObj["Bar Offset"].toArray()[0].toInt()) + ", " + QString::number(panelObj["Bar Offset"].toArray()[1].toInt()) + ");" + sNewLine;
			if(panelObj.contains("Bar Vertical"))
				sSrc += sCodeName + "SetVertical(" + (panelObj["Bar Vertical"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(panelObj.contains("Bar Inverted"))
				sSrc += sCodeName + "SetInverted(" + (panelObj["Bar Inverted"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(panelObj.contains("Bar Stretched"))
				sSrc += sCodeName + "SetBarStreteched(" + (panelObj["Bar Stretched"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(panelObj.contains("Bar Under Panel"))
				sSrc += sCodeName + "SetBarUnderPanel(" + (panelObj["Bar Under Panel"].toBool() ? "true" : "false") + ");" + sNewLine;
		}
		else if(sCategoryName == "Label")
		{
			QJsonObject labelObj = propObj["Label"].toObject();

			if(labelObj.contains("Text"))
				sSrc += sCodeName + "SetText(\"" + labelObj["Text"].toString() + "\");" + sNewLine;
			if(labelObj.contains("Input Validator"))
				sSrc += sCodeName + "SetInputValidator(\"" + labelObj["Input Validator"].toString() + "\", true);" + sNewLine; // true for case-sensitive
			
			QUuid fontUuid;
			if(labelObj.contains("Text Item"))
				fontUuid = QUuid(labelObj["Text Item"].toString());
			HyMargins<float> margins;
			bool bHasMargins = false;
			if(labelObj.contains("Margins"))
			{
				QJsonArray marginsArray = labelObj["Margins"].toArray();
				margins.left = marginsArray[0].toDouble();
				margins.bottom = marginsArray[1].toDouble();
				margins.right = marginsArray[2].toDouble();
				margins.top = marginsArray[3].toDouble();

				bHasMargins = true;
			}
			if(fontUuid.isNull() == false)
				sSrc += sCodeName + "Setup(" + DeserializeTextInitAsRuntimeCode(fontUuid, margins) + ");" + sNewLine;
			else if(bHasMargins)
			{
				sSrc += sCodeName + ".SetTextMargins(";
				sSrc += QString::number(margins.left) + "f, " + QString::number(margins.bottom) + "f, " + QString::number(margins.right) + "f, " + QString::number(margins.top) + "f);" + sNewLine;
			}

			// TODO: m_pPropertiesModel->AppendProperty("Label", "Style", PROPERTIESTYPE_ComboBoxString, HyGlobal::GetTextTypeNameList()[HYTEXT_Line], "The style of how the text is shown", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), "", "", HyGlobal::GetTextTypeNameList());
			// TODO: m_pPropertiesModel->AppendProperty("Label", "Text State", PROPERTIESTYPE_StatesComboBox, 0, "The text's state to be displayed", PROPERTIESACCESS_ToggleUnchecked, QVariant(), QVariant(), QVariant(), QString(), QString(), GetReferencedItemUuid());
			// TODO: virtual void SetTextLayerColor(uint32 uiStateIndex, uint32 uiLayerIndex, HyColor topColor, HyColor botColor);
			// TODO: void SetAsSideBySide(bool bPanelBeforeText = true, int32 iPadding = 5, HyOrientation eOrientation = HYORIENT_Horizontal);	// Show the panel and text side by side specified accordingly to the arguments passed

			if(labelObj.contains("Text Visible"))
				sSrc += sCodeName + "SetTextVisible(" + (labelObj["Text Visible"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(labelObj.contains("Alignment"))
			{
				HyAlignment eAlignment = HyGlobal::GetAlignmentFromString(labelObj["Alignment"].toString());
				switch(eAlignment)
				{
				case HYALIGN_Left:		sSrc += sCodeName + "SetAlignment(HYALIGN_Left);" + sNewLine;	break;
				case HYALIGN_Center:	sSrc += sCodeName + "SetAlignment(HYALIGN_Center);" + sNewLine;	break;
				case HYALIGN_Right:		sSrc += sCodeName + "SetAlignment(HYALIGN_Right);" + sNewLine;	break;
				case HYALIGN_Justify:	sSrc += sCodeName + "SetAlignment(HYALIGN_Justify);" + sNewLine;break;
				default:
					HyGuiLog("EntityModel::GenerateSrc_SetProperties() - Unhandled label text alignment: " + labelObj["Alignment"].toString(), LOGTYPE_Error);
					break;
				}
			}
			if(labelObj.contains("Monospaced Digits"))
				sSrc += sCodeName + "SetMonospacedDigits(" + (labelObj["Monospaced Digits"].toBool() ? "true" : "false") + ");" + sNewLine;
			// TODO: SetNumFormat(HyNumberFormat format);
			// TODO: SetDenomination(uint32 uiDenom);

		}
		else if(sCategoryName == "Button")
		{
			QJsonObject buttonObj = propObj["Button"].toObject();
			if(buttonObj.contains("Checked"))
				sSrc += sCodeName + "SetChecked(" + (buttonObj["Checked"].toBool() ? "true" : "false") + ");" + sNewLine;
		}
		else if(sCategoryName == "Rack Meter")
		{
			QJsonObject rackMeterObj = propObj["Rack Meter"].toObject();

			if(rackMeterObj.contains("Set Value"))
				sSrc += sCodeName + "SetValue(" + QString::number(rackMeterObj["Set Value"].toInt()) + ", 0.0f);" + sNewLine;
			if(rackMeterObj.contains("Show As Cash"))
				sSrc += sCodeName + "ShowAsCash(" + (rackMeterObj["Show As Cash"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(rackMeterObj.contains("Spinning Digits"))
				sSrc += sCodeName + "SetAsSpinningMeter(" + (rackMeterObj["Spinning Digits"].toBool() ? "true" : "false") + ");" + sNewLine;
			if(rackMeterObj.contains("Number Formatting"))
				sSrc += sCodeName + "SetNumFormat(HyNumberFormat(" + QString::number(rackMeterObj["Number Formatting"].toInteger()) + "));" + sNewLine;
		}
		else if(sCategoryName == "Bar Meter")
		{
			QJsonObject barMeterObj = propObj["Bar Meter"].toObject();
			if(barMeterObj.contains("Min Value"))
				sSrc += sCodeName + "SetMinimum(" + QString::number(barMeterObj["Min Value"].toInt()) + ");" + sNewLine;
			if(barMeterObj.contains("Max Value"))
				sSrc += sCodeName + "SetMaximum(" + QString::number(barMeterObj["Max Value"].toInt()) + ");" + sNewLine;
			if(barMeterObj.contains("Value"))
				sSrc += sCodeName + "SetValue(" + QString::number(barMeterObj["Value"].toInt()) + ");" + sNewLine;
			if(barMeterObj.contains("Number Formatting"))
				sSrc += sCodeName + "SetNumFormat(HyNumberFormat(" + QString::number(barMeterObj["Number Formatting"].toInteger()) + "));" + sNewLine;
		}
		else if(sCategoryName == "Slider")
		{
			QJsonObject sliderObj = propObj["Slider"].toObject();
			// TODO: m_pPropertiesModel->AppendProperty("Slider", "Set Range", PROPERTIESTYPE_UiSliderRange, 0, "Set the value range, or specify each value step along the slider", PROPERTIESACCESS_ToggleUnchecked);
			// TODO: m_pPropertiesModel->AppendProperty("Slider", "Value", PROPERTIESTYPE_int, 0, "The current slider value, clamped or corrected to a value appropriate from 'Set Range'", PROPERTIESACCESS_ToggleUnchecked, -iRANGE, iRANGE, 1);
			// TODO: m_pPropertiesModel->AppendProperty("Slider", "Vertical", PROPERTIESTYPE_bool, Qt::Unchecked, "When set the slider will be vertical instead of horizontal", PROPERTIESACCESS_ToggleUnchecked);
			// TODO: SetBarColors(HyColor posColor, HyColor negColor, HyColor strokeColor);	
		}
		else if(sCategoryName == "Audio")
		{
			QJsonObject audioObj = propObj["Audio"].toObject();

			if(audioObj.contains("State"))
				sSrc += sCodeName + "SetState(" + QString::number(audioObj["State"].toInt()) + ");" + sNewLine;
		}
		else if(sCategoryName == "Tween Position")
		{
			QJsonObject tweenObj = propObj["Tween Position"].toObject();
			QJsonArray destArray = tweenObj["Destination"].toArray();
			QString sTweenType = "HyTween::" + tweenObj["Tween Type"].toString();
			
			sSrc += sCodeName + "pos.Tween(" + QString::number(destArray[0].toDouble(), 'f') + "f, " + QString::number(destArray[1].toDouble(), 'f') + "f, " + QString::number(tweenObj["Duration"].toDouble(), 'f') + "f, " + sTweenType + ");" + sNewLine;
		}
		else if(sCategoryName == "Tween Rotation")
		{
			QJsonObject tweenObj = propObj["Tween Rotation"].toObject();
			QString sTweenType = "HyTween::" + tweenObj["Tween Type"].toString();

			sSrc += sCodeName + "rot.Tween(" + QString::number(tweenObj["Destination"].toDouble(), 'f') + "f, " + QString::number(tweenObj["Duration"].toDouble(), 'f') + "f, " + sTweenType + ");" + sNewLine;
		}
		else if(sCategoryName == "Tween Scale")
		{
			QJsonObject tweenObj = propObj["Tween Scale"].toObject();
			QJsonArray destArray = tweenObj["Destination"].toArray();
			QString sTweenType = "HyTween::" + tweenObj["Tween Type"].toString();

			sSrc += sCodeName + "scale.Tween(" + QString::number(destArray[0].toDouble(), 'f') + "f, " + QString::number(destArray[1].toDouble(), 'f') + "f, " + QString::number(tweenObj["Duration"].toDouble(), 'f') + "f, " + sTweenType + ");" + sNewLine;
		}
		else if(sCategoryName == "Tween Alpha")
		{
			QJsonObject tweenObj = propObj["Tween Alpha"].toObject();
			QString sTweenType = "HyTween::" + tweenObj["Tween Type"].toString();

			sSrc += sCodeName + "alpha.Tween(" + QString::number(tweenObj["Destination"].toDouble(), 'f') + "f, " + QString::number(tweenObj["Duration"].toDouble(), 'f') + "f, " + sTweenType + ");" + sNewLine;
		}
	} // for loop through propObj.keys()

	return sSrc;
}

// Advance runtime by 1 frame on the timeline
QString EntityModel::GenerateSrc_TimelineAdvance() const
{
	QString sSrc;

	QList<EntityTreeItemData *> itemList, shapeList, layoutList;
	m_TreeModel.GetTreeItemData(itemList, shapeList, layoutList);
	itemList.append(shapeList);
	EntityTreeItemData *pCurArray = nullptr;
	for(EntityTreeItemData *pItem : itemList)
	{
		if(pCurArray)
		{
			if(pCurArray->GetCodeName() == pItem->GetCodeName())
				continue;
			pCurArray = nullptr;
		}

		QString sAccessOperator;
		if(pItem->GetDeclarationType() == ENTDECLTYPE_Static)
			sAccessOperator = ".";
		else
			sAccessOperator = "->";

		if(pItem->GetEntType() != ENTTYPE_ArrayItem)
		{
			if(pItem->GetType() == ITEM_Sprite)
				sSrc += "\t\t" + pItem->GetCodeName() + sAccessOperator + "AdvanceAnim(m_fTIMELINE_FRAME_DURATION);\n";
		}
		else // ENTTYPE_ArrayItem
		{
			if(pItem->GetType() == ITEM_Sprite)
			{
				for(int i = 0; i < m_TreeModel.GetArrayFolderTreeItem(pItem)->GetNumChildren(); ++i)
					sSrc += "\t\t" + pItem->GetCodeName() + "[" + QString::number(i) + "]" + sAccessOperator + "AdvanceAnim(m_fTIMELINE_FRAME_DURATION);\n";
			}
			pCurArray = pItem;
		}
	}

	return sSrc;
}

QString EntityModel::DeserializeTextInitAsRuntimeCode(QUuid textItemUuid, HyMargins<float> margins) const
{
	QString sSrc = "HyTextInit(";

	TreeModelItemData *pItemData = m_ItemRef.GetProject().FindItemData(textItemUuid);
	if(pItemData && pItemData->IsProjectItemData() && pItemData->GetType() == ITEM_Text)
	{
		sSrc += "HyNodePath(\"" + static_cast<ProjectItemData *>(pItemData)->GetName(true) + "\"), ";
		sSrc += "HyMargins<float>(" + QString::number(margins.left, 'f') + "f, " + QString::number(margins.bottom, 'f') + "f, " + QString::number(margins.right, 'f') + "f, " + QString::number(margins.top, 'f') + "f)";
	}

	sSrc += ")";
	return sSrc;
}

QString EntityModel::DeserializePanelInitAsRuntimeCode(QJsonObject panelInitObj) const
{
	if(panelInitObj.isEmpty())
		return "HyPanelInit()";
	
	QString sSrc = "HyPanelInit(";

	ItemType eType = HyGlobal::GetTypeFromString(panelInitObj["nodeType"].toString());
	if(eType == ITEM_Entity)
		sSrc += QString::number(panelInitObj["width"].toDouble(), 'f') + "f, " + QString::number(panelInitObj["height"].toDouble(), 'f') + "f";
	else if(eType == ITEM_PrimNode)
		sSrc += QString::number(panelInitObj["width"].toDouble(), 'f') + "f, " + QString::number(panelInitObj["height"].toDouble(), 'f') + "f, " + QString::number(panelInitObj["strokeSize"].toDouble(), 'f') + "f, HyColor(" + QString::number(panelInitObj["panelColor"].toInt()) + "), HyColor(" + QString::number(panelInitObj["strokeColor"].toInt()) + "), HyColor(" + QString::number(panelInitObj["tertiaryColor"].toInt()) + ")";
	else
	{
		QUuid panelUuid(panelInitObj["nodeUuid"].toString());
		TreeModelItemData *pItemData = m_ItemRef.GetProject().FindItemData(panelUuid);
		if(pItemData && pItemData->IsProjectItemData())
		{
			switch(eType)
			{
			case ITEM_Sprite:	sSrc += "HYTYPE_Sprite, HyNodePath(\"" + static_cast<ProjectItemData *>(pItemData)->GetName(true) + "\")"; break;
			case ITEM_Spine:	sSrc += "HYTYPE_Spine, HyNodePath(\"" + static_cast<ProjectItemData *>(pItemData)->GetName(true) + "\")"; break;

			default:
				HyGuiLog("EntityModel::DeserializePanelInitAsRuntimeCode() - Unhandled panel node type", LOGTYPE_Error);
				break;
			}
		}
	}

	sSrc += ")";
	return sSrc;
}

QString EntityModel::DeserializeShapeDataAsRuntimeCode(bool &bVertListDeclaredRef, EntityTreeItemData *pItemData, QString sCodeName, QJsonObject serializedObj, QString sNewLine) const
{
	QString sSrc;

	QJsonArray floatArray = serializedObj["data"].toArray();
	QStringList sFloatList;
	for(int i = 0; i < floatArray.size(); ++i)
		sFloatList.push_back(QString::number(floatArray[i].toDouble(), 'f')); // Ensure we have a decimal point

	if(sFloatList.isEmpty() || (serializedObj["type"].toString() != HYLINECHAIN_Name && HyGlobal::GetShapeFromString(serializedObj["type"].toString()) == SHAPE_None))
	{
		switch(pItemData->GetType())
		{
		case ITEM_PrimLayer: {
			EntityTreeItemData *pPrimNode = nullptr;
			int iLayerIndex = m_TreeModel.GetPrimLayerIndex(pItemData, pPrimNode);
			sSrc += sCodeName + "SetAsNothing(" + QString::number(iLayerIndex) + ");" + sNewLine;
			break; }

		case ITEM_ShapeFixture:
			sSrc += sCodeName + "SetAsNothing();" + sNewLine;
			break;

		case ITEM_ChainFixture:
			sSrc += sCodeName + "ClearData();" + sNewLine;
			break;
		}
	}
	else // Not 'Nothing' and has vert data
	{
		if(bVertListDeclaredRef == false)
		{
			sSrc += "std::vector<glm::vec2> vertList;\n\t";
			bVertListDeclaredRef = true;
		}

		switch(pItemData->GetType())
		{
		case ITEM_PrimLayer:
			if(serializedObj["type"].toString() == HYLINECHAIN_Name)
			{
				if((sFloatList.size() & 1) == 0)
					HyGuiLog("GfxShapeModel::DeserializeShapeDataAsRuntimeCode for prim layer had an even number of floats (final, odd float indcates loop)", LOGTYPE_Error);
				sSrc += "vertList.clear();" + sNewLine;
				for(int i = 0; (i+1) < sFloatList.size(); i += 2)
					sSrc += "vertList.push_back(glm::vec2(" + sFloatList[i] + "f, " + sFloatList[i + 1] + "f));" + sNewLine;

				EntityTreeItemData *pPrimNode = nullptr;
				int iLayerIndex = m_TreeModel.GetPrimLayerIndex(pItemData, pPrimNode);

				bool bIsLooped = floatArray[sFloatList.size() - 1].toDouble() != 0.0;
				sSrc += sCodeName + "SetAsLineChain(" + QString::number(iLayerIndex) + ", vertList, " + (bIsLooped ? "true, " : "false, ") + QString::number(serializedObj["outline"].toDouble(), 'f') + ");" + sNewLine;
				break;
			}
			[[fallthrough]];
		case ITEM_ShapeFixture:
			switch(HyGlobal::GetShapeFromString(serializedObj["type"].toString()))
			{
			case SHAPE_None:
				HyGuiLog("Already did SetAsNothing, shouldn't get here", LOGTYPE_Error);
				break;

			case SHAPE_Polygon:
				if((sFloatList.size() & 1) == 0)
					HyGuiLog("GfxShapeModel::DeserializeShapeDataAsRuntimeCode for polygon had an even number of floats (final, odd float indcates loop)", LOGTYPE_Error);
				sSrc += "vertList.clear();" + sNewLine;
				for(int i = 0; i < sFloatList.size(); i += 2)
					sSrc += "vertList.push_back(glm::vec2(" + sFloatList[i] + "f, " + sFloatList[i + 1] + "f));" + sNewLine;
			
				if(pItemData->GetType() == ITEM_PrimLayer)
				{
					EntityTreeItemData *pPrimNode = nullptr;
					int iLayerIndex = m_TreeModel.GetPrimLayerIndex(pItemData, pPrimNode);
					sSrc += sCodeName + "SetAsPolygon(" + QString::number(iLayerIndex) + ", vertList, " + QString::number(serializedObj["outline"].toDouble(), 'f') + ");" + sNewLine;
					break;
				}
				else
					sSrc += sCodeName + "SetAsPolygon(vertList);" + sNewLine;
				break;

			case SHAPE_Box:
				if((floatArray.size() & 1))
					HyGuiLog("GfxShapeModel::DeserializeShapeDataAsRuntimeCode for box had an odd number of floats (should NOT have final loop float)", LOGTYPE_Error);
				sSrc += "vertList.clear();" + sNewLine;
				for(int i = 0; i < sFloatList.size(); i += 2)
					sSrc += "vertList.push_back(glm::vec2(" + sFloatList[i] + "f, " + sFloatList[i + 1] + "f));" + sNewLine;

				if(pItemData->GetType() == ITEM_PrimLayer)
				{
					EntityTreeItemData *pPrimNode = nullptr;
					int iLayerIndex = m_TreeModel.GetPrimLayerIndex(pItemData, pPrimNode);
					sSrc += sCodeName + "SetAsPolygon(" + QString::number(iLayerIndex) + ", vertList, " + QString::number(serializedObj["outline"].toDouble(), 'f') + ");" + sNewLine;
					break;
				}
				else
					sSrc += sCodeName + "SetAsPolygon(vertList);" + sNewLine;
				break;

			case SHAPE_Circle:
				if(pItemData->GetType() == ITEM_PrimLayer)
				{
					EntityTreeItemData *pPrimNode = nullptr;
					int iLayerIndex = m_TreeModel.GetPrimLayerIndex(pItemData, pPrimNode);
					sSrc += sCodeName + "SetAsCircle(" + QString::number(iLayerIndex) + ", glm::vec2(" + sFloatList[0] + "f, " + sFloatList[1] + "f), " + sFloatList[2] + "f, " + QString::number(serializedObj["outline"].toDouble(), 'f') + ");" + sNewLine;
					break;
				}
				else
					sSrc += sCodeName + "SetAsCircle(glm::vec2(" + sFloatList[0] + "f, " + sFloatList[1] + "f), " + sFloatList[2] + "f);" + sNewLine;
				break;

			case SHAPE_LineSegment:
				if(pItemData->GetType() == ITEM_PrimLayer)
				{
					EntityTreeItemData *pPrimNode = nullptr;
					int iLayerIndex = m_TreeModel.GetPrimLayerIndex(pItemData, pPrimNode);
					sSrc += sCodeName + "SetAsLineSegment(" + QString::number(iLayerIndex) + ", glm::vec2(" + sFloatList[0] + "f, " + sFloatList[1] + "f), glm::vec2(" + sFloatList[2] + "f, " + sFloatList[3] + "f), " + QString::number(serializedObj["outline"].toDouble(), 'f') + ");" + sNewLine;
					break;
				}
				else
					sSrc += sCodeName + "SetAsLineSegment(glm::vec2(" + sFloatList[0] + "f, " + sFloatList[1] + "f), glm::vec2(" + sFloatList[2] + "f, " + sFloatList[3] + "f));" + sNewLine;
				break;

			case SHAPE_Capsule:
				if(pItemData->GetType() == ITEM_PrimLayer)
				{
					EntityTreeItemData *pPrimNode = nullptr;
					int iLayerIndex = m_TreeModel.GetPrimLayerIndex(pItemData, pPrimNode);
					sSrc += sCodeName + "SetAsCapsule(" + QString::number(iLayerIndex) + ", glm::vec2(" + sFloatList[0] + "f, " + sFloatList[1] + "f), glm::vec2(" + sFloatList[2] + "f, " + sFloatList[3] + "f), " + sFloatList[2] + "f, " + QString::number(serializedObj["outline"].toDouble(), 'f') + ");" + sNewLine;
					break;
				}
				else
					sSrc += sCodeName + "SetAsCapsule(glm::vec2(" + sFloatList[0] + "f, " + sFloatList[1] + "f), glm::vec2(" + sFloatList[2] + "f, " + sFloatList[3] + "f), " + sFloatList[2] + "f);" + sNewLine;
				break;

			default:
				HyGuiLog("EntityModel::DeserializeShapeDataAsRuntimeCode() - Unhandled shape type", LOGTYPE_Error);
				break;
			}
			break;

		case ITEM_ChainFixture: {
			QJsonArray floatArray = serializedObj["data"].toArray();
			QStringList sFloatList;
			if((floatArray.size() & 1) == 0)
				HyGuiLog("GfxShapeModel::DeserializeShapeDataAsRuntimeCode for chain had an even number of floats (final, odd float indcates loop)", LOGTYPE_Error);
			sFloatList.resize(floatArray.size());
			for(int i = 0; i < floatArray.size(); ++i)
				sFloatList[i] = QString::number(floatArray[i].toDouble(), 'f'); // Ensure we have a decimal point
			sSrc += "vertList.clear();" + sNewLine;
			if(sFloatList.size() > 1)
			{
				bool bIsLooped = floatArray[sFloatList.size() - 1].toDouble() != 0.0;
				for(int i = 0; i < sFloatList.size(); i += 2)
				{
					if(i + 1 >= sFloatList.size())
						break;
					sSrc += "vertList.push_back(glm::vec2(" + sFloatList[i] + "f, " + sFloatList[i + 1] + "f));" + sNewLine;
				}

				sSrc += sCodeName + "SetData(vertList, " + (bIsLooped ? "true" : "false") + ");" + sNewLine;
			}
			break; }
		}
	}

	return sSrc;
}

/*virtual*/ void EntityModel::OnPopState(int iPoppedStateIndex) /*override*/
{
}

/*virtual*/ bool EntityModel::OnPrepSave() /*override*/
{
	// Save generated C++ class in a .h
	SourceManager &sourceModelRef = m_ItemRef.GetProject().GetSourceModel();
	return sourceModelRef.GenerateEntitySrcFiles(*this);
}

/*virtual*/ void EntityModel::InsertItemSpecificData(FileDataPair &itemSpecificFileDataOut) /*override*/
{
	itemSpecificFileDataOut.m_Meta.insert("isAnimStates", m_bEnableAnimStates);
	itemSpecificFileDataOut.m_Meta.insert("baseClass", HyGlobal::GetEntityBaseClassName(m_eBaseClass));
	itemSpecificFileDataOut.m_Meta.insert("customBaseClass", GetCustomBaseClass());
	itemSpecificFileDataOut.m_Meta.insert("codeName", m_TreeModel.GetRootTreeItemData()->GetCodeName());
	itemSpecificFileDataOut.m_Meta.insert("ctor", m_CtorKeyFramesMap[m_TreeModel.GetRootTreeItemData()]);

	QList<EntityTreeItemData *> fusedItemList = m_TreeModel.GetAllFusedItemData();
	QJsonArray fusedItemArray;
	for(EntityTreeItemData *pFusedItem : fusedItemList)
	{
		QJsonObject fusedObj;
		if(pFusedItem)
			pFusedItem->InsertJsonInfo_Desc(fusedObj);
		fusedItemArray.append(fusedObj);
	}
	itemSpecificFileDataOut.m_Meta.insert("fusedItemList", fusedItemArray);

	itemSpecificFileDataOut.m_Meta.insert("guiLayout", m_TreeModel.SerializeGuiLayout());
	
	QList<EntityTreeItemData *> childList, shapeList, layoutList;
	m_TreeModel.GetTreeItemData(childList, shapeList, layoutList);

	QJsonArray childArray;
	QString sCurrentArrayCodeName = "";

	std::function<void(QJsonObject &, QString, int &)> fpAddPrimLayers =
		[&](QJsonObject &primNodeObjRef, QString sCurrentPrimCodeName, int &i)
		{
			if(primNodeObjRef["itemType"].toString().compare(HyGlobal::ItemName(ITEM_PrimNode, false)) != 0)
				HyGuiLog("EntityModel::InsertItemSpecificData() - Previously added item was not a PrimNode it was: " % primNodeObjRef["itemType"].toString(), LOGTYPE_Error);

			++i;

			QJsonArray packedPrimLayersArray;
			while(i < childList.size() &&
				    childList[i]->GetType() == ITEM_PrimLayer &&
				    sCurrentPrimCodeName.compare(childList[i]->GetCodeName()) == 0)
			{
				QJsonObject arrayItemObj;
				childList[i]->InsertJsonInfo_Desc(arrayItemObj);

				packedPrimLayersArray.append(arrayItemObj);
				++i;
			}

			// Insert packedPrimLayersArray into the previously added PrimNode's object as "primLayers"
			primNodeObjRef.insert("primLayers", packedPrimLayersArray);
		};

	for(int i = 0; i < childList.size(); ) // NOTE: 'i' is incremented inside the loop
	{
		if(childList[i]->GetEntType() == ENTTYPE_FusedItem)
		{
			// Skip fused items, they are serialized separately
			++i;
			continue;
		}

		// ARRAY ITEMS
		if(childList[i]->GetEntType() == ENTTYPE_ArrayItem &&
			sCurrentArrayCodeName.compare(childList[i]->GetCodeName()) != 0) // sCurrentArrayCodeName not equal to this array item's code name means new array to pack
		{
			if(childList[i]->GetType() == ITEM_PrimLayer)
				HyGuiLog("EntityModel::InsertItemSpecificData() - An ITEM_PrimLayer was an ENTTYPE_ArrayItem (it should be ENTTYPE_SubItem)", LOGTYPE_Error);

			sCurrentArrayCodeName = childList[i]->GetCodeName();
			QJsonArray packedArray;
			do // Array items are sorted together in `childList`
			{
				QJsonObject arrayItemObj;
				childList[i]->InsertJsonInfo_Desc(arrayItemObj);

				if(childList[i]->GetType() == ITEM_PrimNode)
					fpAddPrimLayers(arrayItemObj, childList[i]->GetCodeName(), i);
				else
					++i;
				
				packedArray.append(arrayItemObj);

			} while(i < childList.size() &&
				    childList[i]->GetEntType() == ENTTYPE_ArrayItem &&
				    sCurrentArrayCodeName.compare(childList[i]->GetCodeName()) == 0);
			
			childArray.append(packedArray);
		}
		else
		{
			QJsonObject childObj;
			childList[i]->InsertJsonInfo_Desc(childObj);

			if(childList[i]->GetType() == ITEM_PrimNode)
				fpAddPrimLayers(childObj, childList[i]->GetCodeName(), i);
			else
				++i;
			
			childArray.append(childObj);
		}
	}
	itemSpecificFileDataOut.m_Meta.insert("descChildList", childArray);

	QJsonArray shapeArray;
	sCurrentArrayCodeName = "";
	for(int i = 0; i < shapeList.size(); ) // NOTE: 'i' is incremented inside the loop
	{
		if(shapeList[i]->GetEntType() == ENTTYPE_FusedItem)
		{
			++i;
			continue;
		}

		if(shapeList[i]->GetEntType() == ENTTYPE_ArrayItem && sCurrentArrayCodeName.compare(shapeList[i]->GetCodeName()) != 0)
		{
			sCurrentArrayCodeName = shapeList[i]->GetCodeName();
			QJsonArray packedArray;
			do
			{
				QJsonObject arrayItemObj;
				shapeList[i]->InsertJsonInfo_Desc(arrayItemObj);
				
				packedArray.append(arrayItemObj);
				++i;

			} while(i < shapeList.size() && shapeList[i]->GetEntType() == ENTTYPE_ArrayItem && sCurrentArrayCodeName.compare(shapeList[i]->GetCodeName()) == 0);

			shapeArray.append(packedArray);
		}
		else
		{
			QJsonObject shapeObj;
			shapeList[i]->InsertJsonInfo_Desc(shapeObj);
			
			shapeArray.append(shapeObj);
			++i;
		}
	}
	itemSpecificFileDataOut.m_Meta.insert("descShapeList", shapeArray);

	QJsonArray layoutArray;
	for(EntityTreeItemData *pLayout : layoutList)
	{
		QJsonObject layoutObj;
		pLayout->InsertJsonInfo_Desc(layoutObj);
		layoutArray.append(layoutObj);
	}
	itemSpecificFileDataOut.m_Meta.insert("descLayoutList", layoutArray);

	//QJsonObject tiledMapObj;
	//tiledMapObj.insert("orientation", Tiled::orientationToString(m_TiledMapParameters.orientation));
	//tiledMapObj.insert("renderorder", Tiled::renderOrderToString(m_TiledMapParameters.renderOrder));
	//tiledMapObj.insert("width", m_TiledMapParameters.width);
	//tiledMapObj.insert("height", m_TiledMapParameters.height);
	//tiledMapObj.insert("tilewidth", m_TiledMapParameters.tileWidth);
	//tiledMapObj.insert("tileheight", m_TiledMapParameters.tileHeight);
	//tiledMapObj.insert("infinite", m_TiledMapParameters.infinite);
	//tiledMapObj.insert("hexsidelength", m_TiledMapParameters.hexSideLength);
	//tiledMapObj.insert("staggeraxis", Tiled::staggerAxisToString(m_TiledMapParameters.staggerAxis));
	//tiledMapObj.insert("staggerindex", Tiled::staggerIndexToString(m_TiledMapParameters.staggerIndex));
	//tiledMapObj.insert("skewx", m_TiledMapParameters.skewX);
	//tiledMapObj.insert("skewy", m_TiledMapParameters.skewY);
	//tiledMapObj.insert("parallaxoriginx", m_TiledMapParameters.parallaxOrigin.x());
	//tiledMapObj.insert("parallaxoriginy", m_TiledMapParameters.parallaxOrigin.y());
	//tiledMapObj.insert("backgroundcolor", Tiled::colorToString(m_TiledMapParameters.backgroundColor));

	//tiledMapObj.insert("compressionlevel", m_TiledMapEditorSettings.compressionLevel);
	//QJsonObject chunkSizeObj;
	//chunkSizeObj.insert("width", m_TiledMapEditorSettings.chunkSize.width());
	//chunkSizeObj.insert("height", m_TiledMapEditorSettings.chunkSize.height());
	//tiledMapObj.insert("chunksize", chunkSizeObj);

	//switch(m_TiledMapEditorSettings.layerDataFormat)
	//{
	//case Tiled::Map::XML:
	//case Tiled::Map::CSV:
	//	tiledMapObj.insert("encoding", "");
	//	break;
	//case Tiled::Map::Base64:
	//case Tiled::Map::Base64Zlib:
	//case Tiled::Map::Base64Gzip:
	//case Tiled::Map::Base64Zstandard:
	//	tiledMapObj.insert("encoding", QLatin1String("base64"));
	//	tiledMapObj.insert("compression", Tiled::compressionToString(m_TiledMapEditorSettings.layerDataFormat));
	//	break;
	//}
	//itemSpecificFileDataOut.m_Meta.insert("tiledParams", tiledMapObj);

	

	QJsonArray referencedTileSetsArray;
	QJsonArray tileMapsArray;
	// TILETODO: finish this


	// Write itemSpecificFileDataOut.m_Data
	// Save every tile map data this entity has as an array (which will be selected at runtime by HyTileMapLayer::SetTileMapDataIndex())
	// For each tile map data:
	// 
	//		REFERENCED TILESETS:
	//		- An index assigned to each contributing tileset
	// 
	//		RENDER BUCKETS:
	//		- Each tile map data has render buckets which organizes what tiles get drawn per render pass and in what order
	//		- A Y-Sort Disabled Tile Map sorts its render buckets based on:
	//			Refernced tilesets
	//		- A Y-Sort Enabled Tile Map sorts its render buckets is based on:
	//			"Y-Sort value" (tile's center Y position + Y-Sort Origin)
	//			Contributing tilesets within the "Y-Sort value"
	

}

/*virtual*/ void EntityModel::InsertStateSpecificData(uint32 uiIndex, FileDataPair &stateFileDataOut) const /*override*/
{
	EntityStateData *pStateData = static_cast<EntityStateData *>(m_StateList[uiIndex]);

	// Combine all items (root, children, and shapes) into a single list 'itemList'
	QList<EntityTreeItemData *> itemList, shapeList, layoutList;
	m_TreeModel.GetTreeItemData(itemList, shapeList, layoutList);
	itemList.append(shapeList);
	itemList.append(layoutList);
	itemList.prepend(m_TreeModel.GetRootTreeItemData());

	// Serialize all key frames for each item that has them
	QJsonObject stateKeyFramesObj;
	for(EntityTreeItemData *pItem : itemList)
	{
		QJsonArray keyFramesArray = pStateData->GetDopeSheetScene().SerializeAllKeyFrames(pItem);
		if(keyFramesArray.empty())
			continue;
		
		QString sUuid = pItem->GetThisUuid().toString(QUuid::StringFormat::WithoutBraces);
		stateKeyFramesObj.insert(sUuid, keyFramesArray);
	}
	stateFileDataOut.m_Meta.insert("keyFrames", stateKeyFramesObj);

	// Serialize all callbacks for this state
	QJsonArray callbacksArray = pStateData->GetDopeSheetScene().SerializeCallbacks();
	stateFileDataOut.m_Meta.insert("callbacks", callbacksArray);
}

/*virtual*/ void EntityModel::OnItemDeleted() /*override*/
{
	SourceManager &sourceModelRef = m_ItemRef.GetProject().GetSourceModel();
	sourceModelRef.DeleteEntitySrcFiles(*this);
}
