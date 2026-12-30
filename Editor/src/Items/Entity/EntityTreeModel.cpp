/**************************************************************************
*	EntityTreeModel.cpp
*
*	Harmony Engine - HyEditor
*	Copyright (c) 2023 Jason Knobler
*
*	GPL/LGPL License:
*	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
*************************************************************************/
#include "Global.h"
#include "EntityTreeModel.h"
#include "EntityModel.h"
#include "EntityDraw.h"
#include "Project.h"
#include "EntityWidget.h"
#include "VectorModel.h"

#include <QVariant>
#include <QStack>

EntityTreeModel::EntityTreeModel(EntityModel &modelRef, QString sEntityCodeName, QJsonObject fileMetaObj, QObject *pParent /*= nullptr*/) :
	ITreeModel(NUMCOLUMNS, QStringList(), pParent),
	m_ModelRef(modelRef),
	m_GuiLayout(fileMetaObj["guiLayout"].toObject())
{
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Insert self as root node
	if(insertRow(0, QModelIndex()) == false)
	{
		HyGuiLog("EntityTreeModel::EntityTreeModel() - insertRow failed", LOGTYPE_Error);
		return;
	}
	m_pRootTreeItemData = new EntityTreeItemData(m_ModelRef, ENTDECLTYPE_Static, sEntityCodeName, ITEM_Entity, ENTTYPE_Root, QUuid(fileMetaObj["UUID"].toString()), QUuid(fileMetaObj["UUID"].toString()));
	QVariant rootData;
	rootData.setValue(m_pRootTreeItemData);
	QModelIndex entRootIndex = index(0, 0, QModelIndex());
	if(setData(entRootIndex, rootData, Qt::UserRole) == false)
	{
		HyGuiLog("EntityTreeModel::EntityTreeModel() - setData on root failed", LOGTYPE_Error);
		return;
	}

	m_ModelRef.GetCtorKeyFramesMap()[m_pRootTreeItemData] = fileMetaObj["ctor"].toObject();

	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Insert 'Fixture Folder' to hold physics/collision bounding volumes (shapes)
	if(insertRow(1, QModelIndex()) == false)
	{
		HyGuiLog("EntityTreeModel::EntityTreeModel() - insertRow failed", LOGTYPE_Error);
		return;
	}
	EntityTreeItemData *pFixtureFolderItem = new EntityTreeItemData(m_ModelRef, ENTDECLTYPE_Static, "Fixtures", ITEM_None, ENTTYPE_FixtureFolder, QUuid(), QUuid());
	QVariant fixtureData;
	fixtureData.setValue(pFixtureFolderItem);
	if(setData(index(1, 0, QModelIndex()), fixtureData, Qt::UserRole) == false)
		HyGuiLog("EntityTreeModel::EntityTreeModel() - setData failed", LOGTYPE_Error);

	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Then use "fusedItemList" to init each base class's fused tree item data
	QJsonArray fusedItemArray = fileMetaObj["fusedItemList"].toArray();
	int iNumFusedItemsInArray = fusedItemArray.size();
	for(int i = 0; i < NUM_ENTBASECLASSTYPES; ++i)
	{
		switch(i)
		{
		case ENTBASECLASS_HyEntity2d:
		case ENTBASECLASS_Custom:
			m_FusedTreeItemData[i] = nullptr;
			break;
	
		case ENTBASECLASS_HyActor2d:
			if(fusedItemArray.empty() || i >= fusedItemArray.size())
				m_FusedTreeItemData[i] = new EntityTreeItemData(m_ModelRef, ENTDECLTYPE_Static, "m_ActorMover", ITEM_ActorMover, ENTTYPE_FusedItem, QUuid(), QUuid::createUuid());
			else
				m_FusedTreeItemData[i] = m_ModelRef.Cmd_AddExistingItem(fusedItemArray[i].toObject(), ENTTYPE_FusedItem, 0); //new EntityTreeItemData(m_ModelRef, fusedItemArray[i].toObject(), false, true);
			m_FusedTreeItemData[i]->SetLocked(true);
			break;

		case ENTBASECLASS_HyGui:
			if(fusedItemArray.empty() || i >= fusedItemArray.size())
				m_FusedTreeItemData[i] = new EntityTreeItemData(m_ModelRef, ENTDECLTYPE_Static, "m_RootLayout", ITEM_UiLayout, ENTTYPE_FusedItem, QUuid(), QUuid::createUuid());
			else
				m_FusedTreeItemData[i] = m_ModelRef.Cmd_AddExistingItem(fusedItemArray[i].toObject(), ENTTYPE_FusedItem, 0); //new EntityTreeItemData(m_ModelRef, fusedItemArray[i].toObject(), false, true);
			break;
		}
	}

	if(m_GuiLayout.IsValid() == false)
		m_GuiLayout.m_Uuid = m_FusedTreeItemData[ENTBASECLASS_HyGui]->GetThisUuid();

	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Insert all the 'children' and 'shape' items. All GUI Widgets will be added to Entity Root for now.
	// GUI Layout items will be allocated to m_GuiLayoutItemList and not inserted into the tree
	std::function<void(const QJsonArray &)> fpPopulateNodeTreeItems = [&](const QJsonArray &itemListArray)
	{
		for(int i = 0; i < itemListArray.size(); ++i)
		{
			if(itemListArray[i].isObject())
			{
				EntityTreeItemData *pNewlyAddedItemData = m_ModelRef.Cmd_AddExistingItem(itemListArray[i].toObject(), ENTTYPE_Item, i);
				if(pNewlyAddedItemData->GetType() == ITEM_PrimNode)
				{
					QJsonArray primLayerArray = itemListArray[i].toObject()["primLayers"].toArray();
					for(int j = 0; j < primLayerArray.size(); ++j)
						m_ModelRef.Cmd_AddExistingItem(primLayerArray[j].toObject(), ENTTYPE_SubItem, j);
				}
			}
			else if(itemListArray[i].isArray())
			{
				EntityItemType eEntType = ENTTYPE_ArrayItem;
				QJsonArray subItemArray = itemListArray[i].toArray();
				if(subItemArray.empty())
					continue;

				for(int j = 0; j < subItemArray.size(); ++j)
				{
					EntityTreeItemData *pNewlyAddedItemData = m_ModelRef.Cmd_AddExistingItem(subItemArray[j].toObject(), eEntType, j == 0 ? i : j);
					if(pNewlyAddedItemData->GetType() == ITEM_PrimNode)
					{
						QJsonArray primLayerArray = subItemArray[j].toObject()["primLayers"].toArray();
						for(int k = 0; k < primLayerArray.size(); ++k)
							m_ModelRef.Cmd_AddExistingItem(primLayerArray[k].toObject(), ENTTYPE_SubItem, k);
					}
				}
			}
			else
				HyGuiLog("EntityTreeModel::EntityTreeModel invalid JSON type", LOGTYPE_Error);
		}
	};
	// Insert all the 'child' items into the nodeTree
	fpPopulateNodeTreeItems(fileMetaObj["descLayoutList"].toArray());
	fpPopulateNodeTreeItems(fileMetaObj["descChildList"].toArray());
	fpPopulateNodeTreeItems(fileMetaObj["descShapeList"].toArray());
}

/*virtual*/ EntityTreeModel::~EntityTreeModel()
{
}

TreeModelItem *EntityTreeModel::GetRootTreeItem() const
{
	if(m_pRootItem->GetNumChildren() == 0)
		return nullptr;

	return m_pRootItem->GetChild(0);
}

EntityTreeItemData *EntityTreeModel::GetRootTreeItemData() const
{
	if(m_pRootItem->GetNumChildren() == 0)
	{
		HyGuiLog("EntityTreeModel::GetRootTreeItemData - root data not created", LOGTYPE_Error);
		return nullptr;
	}

	return m_pRootTreeItemData;
}

TreeModelItem *EntityTreeModel::GetFixtureFolderTreeItem() const
{
	if(m_pRootItem->GetNumChildren() < 2)
		return nullptr;

	return m_pRootItem->GetChild(1);
}

EntityTreeItemData *EntityTreeModel::GetFixtureFolderTreeItemData() const
{
	if(m_pRootItem->GetNumChildren() < 2)
		return nullptr;

	return m_pRootItem->GetChild(1)->data(0).value<EntityTreeItemData *>();
}

QList<EntityTreeItemData *> EntityTreeModel::GetAllFusedItemData() const
{
	QList<EntityTreeItemData *> fusedItemList;
	for(int i = 0; i < NUM_ENTBASECLASSTYPES; ++i)
		fusedItemList.push_back(m_FusedTreeItemData[i]);
	
	return fusedItemList;
}

TreeModelItem *EntityTreeModel::GetArrayFolderTreeItem(EntityTreeItemData *pArrayItem) const
{
	if(pArrayItem->GetEntType() != ENTTYPE_ArrayItem)
	{
		HyGuiLog("EntityTreeModel::GetArrayFolderTreeItem was passed a non-array item", LOGTYPE_Error);
		return nullptr;
	}

	TreeModelItem *pParentFolderItem = pArrayItem->IsFixtureItem() ? GetFixtureFolderTreeItem() : GetRootTreeItem();
	for(int i = 0; i < pParentFolderItem->GetNumChildren(); ++i)
	{
		EntityTreeItemData *pSubItem = pParentFolderItem->GetChild(i)->data(0).value<EntityTreeItemData *>();
		if(pArrayItem->GetCodeName() == pSubItem->GetCodeName() && pSubItem->GetEntType() == ENTTYPE_ArrayFolder)
			return pParentFolderItem->GetChild(i);
	}

	HyGuiLog("EntityTreeModel::GetArrayFolderTreeItem array folder was not found", LOGTYPE_Error);
	return nullptr;
}

EntityTreeItemData *EntityTreeModel::GetArrayFolderTreeItemData(EntityTreeItemData *pArrayItem) const
{
	if(pArrayItem->GetEntType() != ENTTYPE_ArrayItem)
	{
		HyGuiLog("EntityTreeModel::GetArrayFolderTreeItemData was passed a non-array item", LOGTYPE_Error);
		return nullptr;
	}

	TreeModelItem *pParentFolderItem = pArrayItem->IsFixtureItem() ? GetFixtureFolderTreeItem() : GetRootTreeItem();
	for(int i = 0; i < pParentFolderItem->GetNumChildren(); ++i)
	{
		EntityTreeItemData *pSubItem = pParentFolderItem->GetChild(i)->data(0).value<EntityTreeItemData *>();
		if(pArrayItem->GetCodeName() == pSubItem->GetCodeName() && pSubItem->GetEntType() == ENTTYPE_ArrayFolder)
			return pSubItem;
	}

	HyGuiLog("EntityTreeModel::GetArrayFolderTreeItemData array folder was not found", LOGTYPE_Error);
	return nullptr;
}

QList<EntityTreeItemData *> EntityTreeModel::GetGuiLayoutItemDataList() const
{
	return m_GuiLayoutItemList;
}

void EntityTreeModel::InsertGuiItem(QUuid uuidParent, QJsonObject guiItemObj)
{
	if(uuidParent.isNull())
	{
		HyGuiLog("EntityModel::InsertGuiItem - Attempting to insert a widget/layout item into the GUI heirarchy with a null parent", LOGTYPE_Error);
		return;
	}

	// Find the parent item in the GUI heirarchy (m_GuiLayout), and insert this item as a child to the appropriate GuiItem within m_GuiLayout.
	std::function<void(EntityTreeModel::GuiItem &)> fpInsertFunc =
		[&](EntityTreeModel::GuiItem &curItem)
		{
			if(curItem.m_Uuid == uuidParent)
			{
				curItem.m_ChildList.removeOne(QUuid(guiItemObj["uuid"].toString()));
				curItem.m_ChildList.push_back(EntityTreeModel::GuiItem(guiItemObj));
				return;
			}
			for(GuiItem &child : curItem.m_ChildList)
				fpInsertFunc(child);
		};
	fpInsertFunc(m_GuiLayout);
}

bool EntityTreeModel::PopGuiItem(EntityTreeItemData *pItem)
{
	if(m_GuiLayout.m_Uuid == pItem->GetThisUuid())
	{
		//HyGuiLog("EntityModel::PopGuiItem - Attempting to pop the root GUI item, which is not allowed", LOGTYPE_Error);
		return false;
	}

	QUuid parentUuid;
	QJsonObject poppedObj;
	bool bFound = false;
	std::function<void(EntityTreeModel::GuiItem &)> fpPopFunc =
		[&](EntityTreeModel::GuiItem &curItem)
		{
			for(int i = 0; i < curItem.m_ChildList.size() && bFound == false; ++i)
			{
				if(curItem.m_ChildList[i].m_Uuid == pItem->GetThisUuid())
				{
					parentUuid = curItem.m_Uuid;
					poppedObj = curItem.m_ChildList[i].Serialize();
					curItem.m_ChildList.removeAt(i);
					bFound = true;
					return;
				}
				fpPopFunc(curItem.m_ChildList[i]);
			}
		};
	fpPopFunc(m_GuiLayout);
	if(bFound)
	{
		m_PoppedGuiItemsMap.insert(pItem, std::pair<QUuid, QJsonObject>(parentUuid, poppedObj));
		while(m_GuiLayoutItemList.contains(pItem))
			m_GuiLayoutItemList.removeAt(m_GuiLayoutItemList.indexOf(pItem));

		return true;
	}
	
	return false;
}

EntityTreeModel::GuiItem *EntityTreeModel::FindGuiItem(EntityTreeItemData *pItem) // Find the GuiItem that corresponds to 'pItem'
{
	QUuid itemUuid = pItem->GetThisUuid();
	
	QStack<GuiItem *> guiItemStack;
	guiItemStack.push(&m_GuiLayout);

	GuiItem *pCurGuiItem = nullptr;
	while(guiItemStack.empty() == false)
	{
		pCurGuiItem = guiItemStack.pop();
		if(pCurGuiItem->m_Uuid == itemUuid)
			return pCurGuiItem;

		for(GuiItem &guiItem : pCurGuiItem->m_ChildList)
			guiItemStack.push(&guiItem);
	}

	return nullptr;
}

QUuid EntityTreeModel::FindGuiLayoutUuid(EntityTreeItemData *pItem, bool bReturnSelfIfLayout) const
{
	if(bReturnSelfIfLayout && pItem->GetType() == ITEM_UiLayout)
		return pItem->GetThisUuid();

	// Search through m_GuiLayout (the root) for the GuiItem that equals 'itemUuid' and set its parent to `pParentItem`
	QUuid itemUuid = pItem->GetThisUuid();
	const GuiItem *pParentItem = nullptr;
	std::function<void(const EntityTreeModel::GuiItem &)> fpFindParentFunc =
		[&](const EntityTreeModel::GuiItem &curItem)
		{
			for(const GuiItem &child : curItem.m_ChildList)
			{
				if(child == itemUuid)
				{
					pParentItem = &curItem;
					return;
				}
				fpFindParentFunc(child);
			}
		};
	fpFindParentFunc(m_GuiLayout);
	if(pParentItem)
		return pParentItem->m_Uuid;

	return QUuid();
}

void EntityTreeModel::RefreshGuiLayout()
{
	if(m_ModelRef.GetBaseClassType() != ENTBASECLASS_HyGui)
		return;

	m_GuiLayout.m_Uuid = m_FusedTreeItemData[ENTBASECLASS_HyGui]->GetThisUuid();
	m_GuiLayout.m_ChildList.clear();

	TreeModelItem *pLayoutRootItem = GetItem(FindIndex<EntityTreeItemData *>(m_FusedTreeItemData[ENTBASECLASS_HyGui], 0));
	if(pLayoutRootItem == nullptr)
	{
		HyGuiLog("EntityTreeModel::RefreshGuiLayout - Failed to find the root layout item in the tree", LOGTYPE_Error);
		return;
	}

	std::function<void(TreeModelItem *, EntityTreeModel::GuiItem &)> fpSerializeFunc =
		[&](TreeModelItem *pCurTreeItem, EntityTreeModel::GuiItem &curGuiItem)
		{
			for(int i = 0; i < pCurTreeItem->GetNumChildren(); ++i)
			{
				curGuiItem.m_ChildList.push_back(GuiItem(pCurTreeItem->GetChild(i)->data(0).value<EntityTreeItemData *>()->GetThisUuid()));
				fpSerializeFunc(pCurTreeItem->GetChild(i), curGuiItem.m_ChildList.last());
			}
		};
	fpSerializeFunc(pLayoutRootItem, m_GuiLayout);
}

EntityTreeModel::GuiItem &EntityTreeModel::GetGuiRootLayout()
{
	return m_GuiLayout;
}

HyLayoutHandle EntityTreeModel::GetGuiHandle(QUuid uuid)
{
	QStack<GuiItem *> guiItemStack;
	guiItemStack.push(&m_GuiLayout);

	GuiItem *pCurGuiItem = nullptr;
	while(guiItemStack.empty() == false)
	{
		pCurGuiItem = guiItemStack.pop();
		if(pCurGuiItem->m_Uuid == uuid)
			return pCurGuiItem->m_hHandle;

		for(GuiItem &guiItem : pCurGuiItem->m_ChildList)
			guiItemStack.push(&guiItem);
	}

	return HY_HANDLE_INVALID;
}

QJsonObject EntityTreeModel::SerializeGuiLayout() const
{
	return m_GuiLayout.Serialize();
}

//void EntityTreeModel::GuiDisassemble()
//{
//	// Disassemble the GUI layout heirarchy if it exists. Move any widget items to be in the regular list of children
//	QModelIndex layoutRootIndex = FindIndex<EntityTreeItemData *>(m_FusedTreeItemData[ENTBASECLASS_HyGui], 0);
//	if(layoutRootIndex.isValid())
//	{
//		std::function<void(const QModelIndex &)> fpDestructGuiLayoutHeirarchy = 
//			[&](const QModelIndex &parentIndex)
//			{
//				TreeModelItem *pParentItem = GetItem(parentIndex);
//				for(int i = 0; i < pParentItem->GetNumChildren(); ++i)
//				{
//					QModelIndex childIndex = index(i, 0, parentIndex);
//					EntityTreeItemData *pGuiItemData = pParentItem->GetChild(i)->data(0).value<EntityTreeItemData *>();
//					if(pGuiItemData == nullptr)
//						continue;
//					if(pGuiItemData->IsWidgetItem())
//						MoveTreeItem(pGuiItemData, GetRootTreeItemData(), 0);
//					else // Is ITEM_UiLayout or ITEM_UiSpacer, recursively disassemble its heirarchy
//					{
//						fpDestructGuiLayoutHeirarchy(childIndex);
//						RemoveTreeItem(pGuiItemData);
//						m_GuiLayoutItemList.removeOne(pGuiItemData);
//						m_GuiLayoutItemList.append(pGuiItemData);
//					}
//				}
//			};
//		fpDestructGuiLayoutHeirarchy(layoutRootIndex);
//	}
//}

void EntityTreeModel::GetTreeItemData(QList<EntityTreeItemData *> &childListOut, QList<EntityTreeItemData *> &fixtureListOut, QList<EntityTreeItemData *> &layoutListOut) const
{
	TreeModelItem *pThisEntity = GetRootTreeItem();
	for(int i = 0; i < pThisEntity->GetNumChildren(); ++i)
	{
		EntityTreeItemData *pCurItem = pThisEntity->GetChild(i)->data(0).value<EntityTreeItemData *>();
		if(pCurItem == nullptr)
			continue;

		if(pCurItem->GetEntType() == ENTTYPE_ArrayFolder)
		{
			TreeModelItem *pArrayFolder = pThisEntity->GetChild(i);
			for(int j = 0; j < pArrayFolder->GetNumChildren(); ++j)
			{
				TreeModelItem *pArrayItem = pArrayFolder->GetChild(j);

				EntityTreeItemData *pArrayItemData = pArrayItem->data(0).value<EntityTreeItemData *>();
				childListOut.push_back(pArrayItemData);

				if(pArrayItemData->GetType() == ITEM_PrimNode)
				{
					// Insert all the prim node's subitems (PrimLayers) into the child list
					for(int k = 0; k < pArrayItem->GetNumChildren(); ++k)
					{
						TreeModelItem *pPrimLayerItem = pArrayItem->GetChild(k);
						EntityTreeItemData *pPrimLayerItemData = pPrimLayerItem->data(0).value<EntityTreeItemData *>();
						childListOut.push_back(pPrimLayerItemData);
					}
				}
			}
		}
		else if(pCurItem->GetEntType() == ENTTYPE_FusedItem && pCurItem->GetType() == ITEM_UiLayout)
		{
			// If this is the fused item for the GUI layout, also search through the GUI layout heirarchy for any widget items to add to the child list
			TreeModelItem *pCurLayoutFolder = pThisEntity->GetChild(i);
			QStack<TreeModelItem *> layoutStack;
			layoutStack.push(pCurLayoutFolder);
			while(layoutStack.empty() == false)
			{
				TreeModelItem *pCurLayoutItem = layoutStack.pop();
				EntityTreeItemData *pCurLayoutItemData = pCurLayoutItem->data(0).value<EntityTreeItemData *>();
				if(pCurLayoutItemData == nullptr)
					continue;
				if(pCurLayoutItemData->IsWidgetItem())
					childListOut.push_back(pCurLayoutItemData);
				for(int j = 0; j < pCurLayoutItem->GetNumChildren(); ++j)
					layoutStack.push(pCurLayoutItem->GetChild(j));
			}
		}
		else if(pCurItem->GetType() == ITEM_PrimNode)
		{
			childListOut.push_back(pCurItem); // The root prim node

			// Insert all the prim node's subitems (PrimLayers) into the child list
			TreeModelItem *pPrimNodeItem = pThisEntity->GetChild(i);
			for(int j = 0; j < pPrimNodeItem->GetNumChildren(); ++j)
			{
				EntityTreeItemData *pSubItem = pPrimNodeItem->GetChild(j)->data(0).value<EntityTreeItemData *>();
				childListOut.push_back(pSubItem);
			}
		}
		else
			childListOut.push_back(pCurItem);
	}

	layoutListOut = m_GuiLayoutItemList;

	TreeModelItem *pThisFixturesFolder = GetFixtureFolderTreeItem();
	for(int i = 0; i < pThisFixturesFolder->GetNumChildren(); ++i)
	{
		EntityTreeItemData *pCurFixture = pThisFixturesFolder->GetChild(i)->data(0).value<EntityTreeItemData *>();
		if(pCurFixture == nullptr)
			continue;

		if(pCurFixture->GetEntType() == ENTTYPE_ArrayFolder)
		{
			TreeModelItem *pArrayFolder = pThisFixturesFolder->GetChild(i);
			for(int j = 0; j < pArrayFolder->GetNumChildren(); ++j)
			{
				EntityTreeItemData *pArrayItem = pArrayFolder->GetChild(j)->data(0).value<EntityTreeItemData *>();
				fixtureListOut.push_back(pArrayItem);
			}
		}
		else
			fixtureListOut.push_back(pCurFixture);
	}
}

void EntityTreeModel::GetSelectedTreeItemData(QList<EntityTreeItemData *> &childListOut, QList<EntityTreeItemData *> &fixtureListOut) const
{
	QList<EntityTreeItemData *> childList;
	QList<EntityTreeItemData *> fixtureList;
	QList<EntityTreeItemData *> layoutList;
	GetTreeItemData(childList, fixtureList, layoutList);
	for(EntityTreeItemData *pChildItem : childList)
	{
		if(pChildItem->IsSelected())
			childListOut.push_back(pChildItem);
	}
	for(EntityTreeItemData *pFixtureItem : fixtureList)
	{
		if(pFixtureItem->IsSelected())
			fixtureListOut.push_back(pFixtureItem);
	}
	for(EntityTreeItemData *pLayoutItem : layoutList)
	{
		if(pLayoutItem->IsSelected())
			childListOut.push_back(pLayoutItem);
	}
}

EntityTreeItemData *EntityTreeModel::FindTreeItemData(QUuid uuid) const
{
	EntityTreeItemData *pRootItemData = GetRootTreeItemData();
	if(pRootItemData && pRootItemData->GetUuid() == uuid)
		return pRootItemData;

	for(int i = 0; i < NUM_ENTBASECLASSTYPES; ++i)
	{
		if(m_FusedTreeItemData[i] && m_FusedTreeItemData[i]->GetUuid() == uuid)
			return m_FusedTreeItemData[i];
	}

	TreeModelItem *pThisEntity = GetRootTreeItem();
	for(int i = 0; i < pThisEntity->GetNumChildren(); ++i)
	{
		EntityTreeItemData *pCurItem = pThisEntity->GetChild(i)->data(0).value<EntityTreeItemData *>();
		if(pCurItem == nullptr)
			continue;


		if(pCurItem->GetType() == ITEM_SubEntity)
		{
			// Dig recursively
			QStack<TreeModelItem *> itemStack;
			itemStack.push(pThisEntity->GetChild(i));
			
			while(itemStack.empty() == false)
			{
				TreeModelItem *pCurTreeItem = itemStack.pop();
				EntityTreeItemData *pCurTreeItemData = pCurTreeItem->data(0).value<EntityTreeItemData *>();
				if(pCurTreeItemData == nullptr)
					continue;
				if(pCurTreeItemData->GetThisUuid() == uuid)
					return pCurTreeItemData;
				for(int j = 0; j < pCurTreeItem->GetNumChildren(); ++j)
					itemStack.push(pCurTreeItem->GetChild(j));
			}
		}

		if(pCurItem->GetEntType() == ENTTYPE_ArrayFolder || pCurItem->GetType() == ITEM_PrimNode)
		{
			TreeModelItem *pArrayFolder = pThisEntity->GetChild(i);
			for(int j = 0; j < pArrayFolder->GetNumChildren(); ++j)
			{
				EntityTreeItemData *pArrayItem = pArrayFolder->GetChild(j)->data(0).value<EntityTreeItemData *>();
				if(pArrayItem->GetThisUuid() == uuid)
					return pArrayItem;

				if(pArrayItem->GetType() == ITEM_PrimNode) // Might be array of PrimNodes
				{
					TreeModelItem *pPrimNodeTreeItem = pArrayFolder->GetChild(j);
					for(int k = 0; k < pPrimNodeTreeItem->GetNumChildren(); ++k)
					{
						EntityTreeItemData *pPrimLayerItem = pPrimNodeTreeItem->GetChild(k)->data(0).value<EntityTreeItemData *>();
						if(pPrimLayerItem->GetThisUuid() == uuid)
							return pPrimLayerItem;
					}
				}
			}
		}

		if(pCurItem->GetEntType() == ENTTYPE_FusedItem && pCurItem->GetType() == ITEM_UiLayout)
		{
			// If this is the fused item for the GUI layout, also search through the GUI layout heirarchy for the item with this uuid
			TreeModelItem *pCurLayoutFolder = pThisEntity->GetChild(i);
			QStack<TreeModelItem *> layoutStack;
			layoutStack.push(pCurLayoutFolder);

			while(layoutStack.empty() == false)
			{
				TreeModelItem *pCurLayoutItem = layoutStack.pop();
				EntityTreeItemData *pCurLayoutItemData = pCurLayoutItem->data(0).value<EntityTreeItemData *>();
				if(pCurLayoutItemData == nullptr)
					continue;
				if(pCurLayoutItemData->GetThisUuid() == uuid)
					return pCurLayoutItemData;
				for(int j = 0; j < pCurLayoutItem->GetNumChildren(); ++j)
					layoutStack.push(pCurLayoutItem->GetChild(j));
			}
		}

		if(pCurItem->GetThisUuid() == uuid)
			return pCurItem;
	}

	for(int i = 0; i < m_GuiLayoutItemList.size(); ++i)
	{
		if(m_GuiLayoutItemList[i]->GetThisUuid() == uuid)
			return m_GuiLayoutItemList[i];
	}

	TreeModelItem *pThisFixtureFolder = GetFixtureFolderTreeItem();
	for(int i = 0; i < pThisFixtureFolder->GetNumChildren(); ++i)
	{
		EntityTreeItemData *pCurShape = pThisFixtureFolder->GetChild(i)->data(0).value<EntityTreeItemData *>();
		if(pCurShape == nullptr)
			continue;

		if(pCurShape->GetEntType() == ENTTYPE_ArrayFolder)
		{
			TreeModelItem *pArrayFolder = pThisFixtureFolder->GetChild(i);
			for(int i = 0; i < pArrayFolder->GetNumChildren(); ++i)
			{
				EntityTreeItemData *pArrayItem = pArrayFolder->GetChild(i)->data(0).value<EntityTreeItemData *>();
				if(pArrayItem->GetThisUuid() == uuid)
					return pArrayItem;
			}
		}

		if(pCurShape->GetThisUuid() == uuid)
			return pCurShape;
	}

	return nullptr;
}

int EntityTreeModel::GetPrimLayerIndex(EntityTreeItemData *pPrimLayer, EntityTreeItemData *&pPrimNodeOut) const
{
	if(pPrimLayer == nullptr || pPrimLayer->GetType() != ITEM_PrimLayer || pPrimLayer->GetReferencedItemUuid().isNull())
	{
		HyGuiLog("EntityTreeModel::GetPrimLayerIndex was passed an invalid PrimLayer item", LOGTYPE_Error);
		return -1;
	}

	// Find the PrimNode that is the parent of the passed in pPrimLayer
	pPrimNodeOut = nullptr;
	std::function<void(TreeModelItem *)> fpFindLayerInPrimNode = 
		[&](TreeModelItem *pCurPrimNodeItem)
		{
			for(int j = 0; j < pCurPrimNodeItem->GetNumChildren(); ++j)
			{
				EntityTreeItemData *pTestPrimLayer = pCurPrimNodeItem->GetChild(j)->data(0).value<EntityTreeItemData *>();
				if(pTestPrimLayer == pPrimLayer)
				{
					pPrimNodeOut = pCurPrimNodeItem->data(0).value<EntityTreeItemData *>();
					break;
				}
			}
		};

	TreeModelItem *pThisEntity = GetRootTreeItem();
	for(int i = 0; i < pThisEntity->GetNumChildren(); ++i)
	{
		EntityTreeItemData *pCurItemData = pThisEntity->GetChild(i)->data(0).value<EntityTreeItemData *>();
		if(pCurItemData == nullptr)
			continue;

		if(pCurItemData->GetType() == ITEM_PrimNode)
		{
			TreeModelItem *pCurPrimNodeItem = pThisEntity->GetChild(i);

			if(pCurItemData->GetEntType() != ENTTYPE_ArrayFolder)
				fpFindLayerInPrimNode(pCurPrimNodeItem);
			else
			{
				TreeModelItem *pCurPrimNodeArrayFolder = pCurPrimNodeItem;
				for(int j = 0; j < pCurPrimNodeArrayFolder->GetNumChildren(); ++j)
				{
					pCurPrimNodeItem = pCurPrimNodeArrayFolder->GetChild(j);
					fpFindLayerInPrimNode(pCurPrimNodeItem);
					if(pPrimNodeOut)
						break;
				}
			}
		}

		if(pPrimNodeOut)
			break;
	}

	if(pPrimNodeOut == nullptr)
	{
		HyGuiLog("EntityTreeModel::GetPrimLayerIndex could not find parent PrimNode for the passed in PrimLayer", LOGTYPE_Error);
		return -1;
	}

	// Look through the PrimNode's children to find the index of the passed in PrimLayer
	TreeModelItem *pPrimNodeTreeItem = GetItem(FindIndex<EntityTreeItemData *>(pPrimNodeOut, 0));
	for(int i = 0; i < pPrimNodeTreeItem->GetNumChildren(); ++i)
	{
		EntityTreeItemData *pCurItem = pPrimNodeTreeItem->GetChild(i)->data(0).value<EntityTreeItemData *>();
		if(pCurItem == nullptr)
			continue;
		if(pCurItem == pPrimLayer)
			return i;
	}

	HyGuiLog("EntityTreeModel::GetPrimLayerIndex could not find the passed in PrimLayer in its parent PrimNode", LOGTYPE_Error);
	return -1;
}

std::vector<EntityTreeItemData *> EntityTreeModel::FindPrimLayers(EntityTreeItemData *pPrimNode) const
{
	if(pPrimNode == nullptr || pPrimNode->GetType() != ITEM_PrimNode)
	{
		HyGuiLog("EntityTreeModel::FindPrimLayers was passed an invalid PrimNode item", LOGTYPE_Error);
		return std::vector<EntityTreeItemData *>();
	}

	// Find children of this PrimNode that are PrimLayers and return them in a vector
	std::vector<EntityTreeItemData *> primLayerList;
	QModelIndex primNodeIndex = FindIndex<EntityTreeItemData *>(pPrimNode, 0);
	if(primNodeIndex.isValid())
	{
		TreeModelItem *pPrimNodeTreeItem = GetItem(primNodeIndex);
		for(int i = 0; i < pPrimNodeTreeItem->GetNumChildren(); ++i)
		{
			EntityTreeItemData *pCurItem = pPrimNodeTreeItem->GetChild(i)->data(0).value<EntityTreeItemData *>();
			if(pCurItem && pCurItem->GetType() == ITEM_PrimLayer)
				primLayerList.push_back(pCurItem);
		}
	}
	else
		HyGuiLog("EntityTreeModel::FindPrimLayers could not find the passed in PrimNode in the tree", LOGTYPE_Error);

	return primLayerList;
}

EntityTreeItemData *EntityTreeModel::FindPrimNode(EntityTreeItemData *pPrimLayer) const
{
	if(pPrimLayer == nullptr || pPrimLayer->GetType() != ITEM_PrimLayer)
	{
		HyGuiLog("EntityTreeModel::FindPrimNode was passed an invalid PrimLayer item", LOGTYPE_Error);
		return nullptr;
	}

	// Find the direct parent of pPrimLayer and return it as EntityTreeItemData *
	QModelIndex primLayerIndex = FindIndex<EntityTreeItemData *>(pPrimLayer, 0);
	QModelIndex primNodeIndex = parent(primLayerIndex);

	EntityTreeItemData *pPrimNodeItemData = data(primNodeIndex, Qt::UserRole).value<EntityTreeItemData *>();
	return pPrimNodeItemData;
}

bool EntityTreeModel::IsItemValid(TreeModelItemData *pItem, bool bShowDialogsOnFail) const
{
	if(pItem == nullptr)
	{
		if(bShowDialogsOnFail)
			HyGuiLog("Entity tried to add a null item", LOGTYPE_Error);
		return false;
	}

	if(HyGlobal::IsItemType_Project(pItem->GetType()) == false && HyGlobal::IsItemType_Asset(pItem->GetType()) == false)
	{
		if(bShowDialogsOnFail)
			HyGuiLog(pItem->GetText() % " is not a valid child type: " % QString::number(pItem->GetType()), LOGTYPE_Warning);
		return false;
	}

	// Make sure the Project of 'pItem' is the same as this project
	if(m_ModelRef.GetItem().GetProject().FindItemData(pItem->GetUuid()) == nullptr)
	{
		if(bShowDialogsOnFail)
			HyGuiLog(pItem->GetText() % " is not a apart of this project", LOGTYPE_Warning);
		return false;
	}

	// Make sure pItem isn't or does not contain itself
	if(pItem->GetType() == ITEM_Entity)
	{
		ProjectItemData *pProjItem = static_cast<ProjectItemData *>(pItem);

		FileDataPair entFileDataPair;
		pProjItem->GetLatestFileData(entFileDataPair);

		const QUuid &thisUuid = m_ModelRef.GetItem().GetUuid();
		if(thisUuid == QUuid(entFileDataPair.m_Meta["UUID"].toString()))
		{
			if(bShowDialogsOnFail)
				HyGuiLog(pItem->GetText() % " cannot insert a child node of itself", LOGTYPE_Warning);
			return false;
		}

		// Exhaustively look through all children (and children's children) to make sure this entity isn't a child of itself
		QJsonArray descChildList = entFileDataPair.m_Meta["descChildList"].toArray();
		QStack<QJsonObject> childObjStack;
		for(int i = 0; i < descChildList.size(); ++i)
		{
			if(descChildList[i].isObject())
				childObjStack.push_back(descChildList[i].toObject());
			else // QJsonArray
			{
				QJsonArray childArray = descChildList[i].toArray();
				for(int j = 0; j < childArray.size(); ++j)
					childObjStack.push_back(childArray[j].toObject());
			}

			while(childObjStack.empty() == false)
			{
				QJsonObject childObj = childObjStack.pop();
				QUuid childUuid(childObj["itemUUID"].toString());
				if(thisUuid == childUuid)
				{
					if(bShowDialogsOnFail)
						HyGuiLog(pItem->GetText() % " cannot insert an entity that cointains a child node of this", LOGTYPE_Warning);
					return false;
				}

				if(childObj["itemType"].toString() == HyGlobal::ItemName(ITEM_Entity, false) ||
				   childObj["itemType"].toString() == HyGlobal::ItemName(ITEM_SubEntity, false))
				{
					ProjectItemData *pEntTreeItem = static_cast<ProjectItemData *>(m_ModelRef.GetItem().GetProject().FindItemData(childUuid));
					pEntTreeItem->GetLatestFileData(entFileDataPair);
					QJsonArray nestedChildList = entFileDataPair.m_Meta["descChildList"].toArray();
					for(int j = 0; j < nestedChildList.size(); ++j)
					{
						childObjStack.push_back(nestedChildList[j].toObject());
					}
				}
			}
		}
	}

	return true;
}

// (Re)inserts fuse items into the item tree model. It will also disassemble/assemble the GUI layout heirarchy
void EntityTreeModel::Cmd_ResetFusedItems()
{
	// Disassemble the GUI layout heirarchy if it exists
	QModelIndex layoutRootIndex = FindIndex<EntityTreeItemData *>(m_FusedTreeItemData[ENTBASECLASS_HyGui], 0);
	if(layoutRootIndex.isValid())
	{
		// Move and preserve any GUI Widget items to be children of the Entity Root. Layout items will remain and are preserved in 'm_GuiLayoutItemList'
		QList<TreeModelItemData *> treeItemDataList = GetItemsRecursively(layoutRootIndex);
		for(TreeModelItemData *pTreeItem : treeItemDataList)
		{
			if(pTreeItem->IsWidgetItem())
				MoveTreeItem(pTreeItem, GetRootTreeItemData(), 0);
			else if(pTreeItem->IsLayoutItem() && static_cast<EntityTreeItemData *>(pTreeItem)->GetEntType() != ENTTYPE_FusedItem)
			{
				m_GuiLayoutItemList.removeOne(pTreeItem);
				m_GuiLayoutItemList.append(static_cast<EntityTreeItemData *>(pTreeItem));
			}
		}
	}

	// Remove/replace any fused items
	for(int i = 0; i < NUM_ENTBASECLASSTYPES; ++i)
	{
		if(FindIndex<EntityTreeItemData *>(m_FusedTreeItemData[i], 0).isValid())
		{
			// Actually present, also pop all Dopesheet keyframes associated with this fused item
			m_ModelRef.Cmd_RemoveTreeItem(m_FusedTreeItemData[i]);
		}
	}

	if(m_FusedTreeItemData[m_ModelRef.GetBaseClassType()])
	{
		m_ModelRef.Cmd_ReaddChild(m_FusedTreeItemData[m_ModelRef.GetBaseClassType()], 0);

		if(m_ModelRef.GetBaseClassType() == ENTBASECLASS_HyGui)
		{
			// Reassemble the GUI layout heirarchy. Move any widget items that are children of the GetRootTreeItem() to be children of the appropriate layout item based on 'm_GuiLayout'
			QModelIndex rootLayoutIndex = FindIndex<EntityTreeItemData *>(m_FusedTreeItemData[ENTBASECLASS_HyGui], 0);
			if(rootLayoutIndex.isValid() == false)
				HyGuiLog("EntityTreeModel::Cmd_ResetFusedItems - could not find root layout item after reinserting fused items", LOGTYPE_Error);

			// Insert all layouts and spacers first to construct the proper heirarchy, then insert all widgets
			std::function<void(const GuiItem &, const QModelIndex &)> fpConstructGuiLayoutHeirarchy =
				[&](const GuiItem &curGuiItem, const QModelIndex &parentIndex)
				{
					for(const GuiItem &child : curGuiItem.m_ChildList)
					{
						EntityTreeItemData *pEntTreeItemData = FindTreeItemData(child.m_Uuid);
						if(pEntTreeItemData == nullptr)
						{
							HyGuiLog("EntityTreeModel::Cmd_ResetFusedItems - could not find tree item data for a GUI item in the layout heirarchy", LOGTYPE_Error);
							continue;
						}

						if(pEntTreeItemData->IsLayoutItem()) // Insert this layout/spacer item as a child of pParentTreeItem
							InsertTreeItem(m_ModelRef.GetItem().GetProject(), pEntTreeItemData, GetItem(parentIndex), -1);
						else // Move the widget item to the layout heirarchy based on 'm_GuiLayout'
						{
							EntityTreeItemData *pGuiLayoutParent = FindTreeItemData(FindGuiLayoutUuid(pEntTreeItemData, false));
							MoveTreeItem(pEntTreeItemData, pGuiLayoutParent, -1);
						}

						if(pEntTreeItemData->GetType() == ITEM_UiLayout)
							fpConstructGuiLayoutHeirarchy(child, FindIndex<EntityTreeItemData *>(pEntTreeItemData, 0));
					}
				};
			fpConstructGuiLayoutHeirarchy(m_GuiLayout, rootLayoutIndex);

			if(m_ModelRef.GetItem().GetWidget())
				static_cast<EntityWidget *>(m_ModelRef.GetItem().GetWidget())->ExpandAllGuiLayouts();
		}
	}
}

EntityTreeItemData *EntityTreeModel::Cmd_AllocChildTreeItem(ProjectItemData *pProjItem, QString sCodeNamePrefix, int iRow /*= -1*/)
{
	// Generate a unique code name for this new item
	QString sCodeName = GenerateCodeName(sCodeNamePrefix + pProjItem->GetName(false));

	ItemType eItemType = pProjItem->GetType();
	if(eItemType == ITEM_Entity)
		eItemType = ITEM_SubEntity;

	EntityTreeItemData *pNewItem = new EntityTreeItemData(m_ModelRef, ENTDECLTYPE_Static, sCodeName, eItemType, ENTTYPE_Item, pProjItem->GetUuid(), QUuid::createUuid());
	InsertTreeItem(m_ModelRef.GetItem().GetProject(), pNewItem, GetRootTreeItem(), iRow);

	if(eItemType == ITEM_SubEntity)
		AllocateSubEntityChildTreeItems(pNewItem, QJsonObject());

	return pNewItem;
}

EntityTreeItemData *EntityTreeModel::Cmd_AllocAssetTreeItem(IAssetItemData *pAssetItem, QString sCodeNamePrefix, int iRow /*= -1*/)
{
	// Generate a unique code name for this new item
	QString sCodeName = GenerateCodeName(sCodeNamePrefix + pAssetItem->GetName());

	ItemType eItemType = ITEM_Unknown;
	switch(pAssetItem->GetAssetManagerType())
	{
	case ASSETMAN_Atlases: eItemType = ITEM_AtlasFrame; break;
	case ASSETMAN_Audio: eItemType = ITEM_SoundClip; break;
	default:
		HyGuiLog("EntityTreeModel::Cmd_InsertNewAsset - tried to add an unhandled asset manager type: " % QString::number(pAssetItem->GetAssetManagerType()), LOGTYPE_Error);
		break;
	}
	QUuid assetUuid = pAssetItem->GetUuid();
	EntityTreeItemData *pNewItem = new EntityTreeItemData(m_ModelRef, ENTDECLTYPE_Static, sCodeName, eItemType, ENTTYPE_Item, assetUuid, QUuid::createUuid());
	InsertTreeItem(m_ModelRef.GetItem().GetProject(), pNewItem, GetRootTreeItem(), iRow);

	return pNewItem;
}

EntityTreeItemData *EntityTreeModel::Cmd_AllocTileMapTreeItem(QString sCodeNamePrefix, int iRow /*= -1*/)
{
	// Generate a unique code name for this new item
	QString sCodeName = GenerateCodeName(sCodeNamePrefix + "TileMapLayer");

	EntityTreeItemData *pNewItem = new EntityTreeItemData(m_ModelRef, ENTDECLTYPE_Static, sCodeName, ITEM_TileMap, ENTTYPE_Item, m_ModelRef.GetUuid(), QUuid::createUuid());
	InsertTreeItem(m_ModelRef.GetItem().GetProject(), pNewItem, GetRootTreeItem(), iRow);

	return pNewItem;
}

EntityTreeItemData *EntityTreeModel::Cmd_AllocExistingTreeItem(QJsonObject descObj, EntityItemType eEntType, int iRow)
{
	ItemType eItemType = HyGlobal::GetTypeFromString(descObj["itemType"].toString());
	QString sCodeName = descObj["codeName"].toString();
	if(eEntType != ENTTYPE_ArrayItem && eEntType != ENTTYPE_SubItem)
		sCodeName = GenerateCodeName(sCodeName);

	EntityTreeItemData *pPrimNode = nullptr;

	TreeModelItem *pParentTreeItem = nullptr;
	if(HyGlobal::IsItemType_Fixture(eItemType) == false)
	{
		if(eItemType == ITEM_PrimLayer)
		{
			QList<EntityTreeItemData *> childListOut, fixtureListOut, layoutListOut;
			GetTreeItemData(childListOut, fixtureListOut, layoutListOut);
			for(EntityTreeItemData *pChildItem : childListOut)
			{
				if(pChildItem->GetType() == ITEM_PrimNode && pChildItem->GetUuid() == QUuid(descObj["itemUUID"].toString()))
				{
					pPrimNode = pChildItem;
					break;
				}
			}
			if(pPrimNode == nullptr)
			{
				HyGuiLog("EntityTreeModel::Cmd_AllocExistingTreeItem - Could not find parent PrimNode for PrimLayer item being added: " % sCodeName, LOGTYPE_Error);
				return nullptr;
			}

			descObj.insert("codeName", pPrimNode->GetCodeName()); // Update codeName incase it has changed
			pParentTreeItem = GetItem(FindIndex<EntityTreeItemData *>(pPrimNode, 0));
		}
		else
			pParentTreeItem = GetRootTreeItem();
	}
	else
		pParentTreeItem = GetFixtureFolderTreeItem();

	EntityTreeItemData *pNewItem = new EntityTreeItemData(m_ModelRef, descObj, eEntType);
	if(pNewItem->IsLayoutItem() && eEntType != ENTTYPE_FusedItem)
		m_GuiLayoutItemList.append(pNewItem);
	else
	{
		if(eEntType == ENTTYPE_ArrayItem)
		{
			if(FindOrCreateArrayFolder(pParentTreeItem, sCodeName, eItemType, iRow) == false)
				iRow = pParentTreeItem->GetNumChildren(); // Array folder was created at 'iRow' - now update iRow to be used for first array item (AKA iRow = 0)
		}

		if(iRow < 0)
			iRow = pParentTreeItem->GetNumChildren();

		if(eItemType == ITEM_PrimLayer && pPrimNode)
			static_cast<VectorModel *>(pNewItem->GetEditModel())->InitPrimTreeItemData(pPrimNode, iRow);
		else if(HyGlobal::IsItemType_Fixture(eItemType))
			static_cast<VectorModel *>(pNewItem->GetEditModel())->InitPrimTreeItemData(pNewItem, 0);

		InsertTreeItem(m_ModelRef.GetItem().GetProject(), pNewItem, pParentTreeItem, iRow);

		if(eItemType == ITEM_SubEntity)
		{
			AllocateSubEntityChildTreeItems(pNewItem, descObj["subEntChildUuidMap"].toObject());
		}
	}

	return pNewItem;
}

EntityTreeItemData *EntityTreeModel::Cmd_AllocGuiItemTreeItem(ItemType eGuiItemType, QString sCodeNamePrefix, QUuid guiLayoutParentUuid, int iRow /*= -1*/)
{
	if(HyGlobal::IsItemType_GuiLayout(eGuiItemType) && guiLayoutParentUuid.isNull())
		HyGuiLog("EntityTreeModel::Cmd_AllocGuiItemTreeItem - Attempting to create a layout item in the GUI heirarchy without a valid layout parent", LOGTYPE_Error);

	// Generate a unique code name for this new widget
	QString sCodeName = GenerateCodeName(sCodeNamePrefix + HyGlobal::ItemName(eGuiItemType, false));

	EntityTreeItemData *pNewItem = new EntityTreeItemData(m_ModelRef, ENTDECLTYPE_Static, sCodeName, eGuiItemType, ENTTYPE_Item, QUuid(), QUuid::createUuid());
	if(pNewItem->IsLayoutItem())
		m_GuiLayoutItemList.append(pNewItem);

	TreeModelItem *pParentTreeItem = nullptr;
	if(guiLayoutParentUuid.isNull() == false)
	{
		InsertGuiItem(guiLayoutParentUuid, GuiItem(pNewItem->GetThisUuid()).Serialize());
		pParentTreeItem = GetItem(FindIndex<EntityTreeItemData *>(FindTreeItemData(guiLayoutParentUuid), 0));
	}
	else
		pParentTreeItem = GetRootTreeItem();

	InsertTreeItem(m_ModelRef.GetItem().GetProject(), pNewItem, pParentTreeItem, iRow);

	return pNewItem;
}

EntityTreeItemData *EntityTreeModel::Cmd_AllocPrimNodeTreeItem(QString sCodeNamePrefix, int iRow /*= -1*/)
{
	QString sCodeName = GenerateCodeName(sCodeNamePrefix + "Primitive");

	EntityTreeItemData *pNewItem = new EntityTreeItemData(m_ModelRef, ENTDECLTYPE_Static, sCodeName, ITEM_PrimNode, ENTTYPE_Item, QUuid(), QUuid::createUuid());
	InsertTreeItem(m_ModelRef.GetItem().GetProject(), pNewItem, GetRootTreeItem(), iRow);

	return pNewItem;
}

EntityTreeItemData *EntityTreeModel::Cmd_AllocPrimLayerTreeItem(EntityTreeItemData *pPrimNode, int iRow /*= -1*/)
{
	if(pPrimNode->GetType() != ITEM_PrimNode)
	{
		HyGuiLog("EntityTreeModel::Cmd_AllocPrimLayerTreeItem was passed a non-prim node item", LOGTYPE_Error);
		return nullptr;
	}

	EntityTreeItemData *pNewItem = new EntityTreeItemData(m_ModelRef, ENTDECLTYPE_Static, pPrimNode->GetCodeName(), ITEM_PrimLayer, ENTTYPE_SubItem, pPrimNode->GetThisUuid(), QUuid::createUuid());
	TreeModelItem *pParentTreeItem = GetItem(FindIndex<EntityTreeItemData *>(pPrimNode, 0));
	InsertTreeItem(m_ModelRef.GetItem().GetProject(), pNewItem, pParentTreeItem, iRow);

	QModelIndex index = FindIndex<EntityTreeItemData *>(pNewItem, 0);
	static_cast<VectorModel *>(pNewItem->GetEditModel())->InitPrimTreeItemData(pPrimNode, index.row());
	return pNewItem;
}

EntityTreeItemData *EntityTreeModel::Cmd_AllocFixtureTreeItem(EditModeType eEditModeType, QString sCodeNamePrefix, int iRow /*= -1*/)
{
	// Generate a unique code name for this new item
	QString sCodeName;
	ItemType eItemType = ITEM_Unknown;
	switch(eEditModeType)
	{
	case EDITMODETYPE_FixtureShape:
		sCodeName = GenerateCodeName(sCodeNamePrefix + "Shape");
		eItemType = ITEM_ShapeFixture;
		break;
	case EDITMODETYPE_FixtureChain:
		sCodeName = GenerateCodeName(sCodeNamePrefix + "Chain");
		eItemType = ITEM_ChainFixture;
		break;
	case EDITMODETYPE_FixturePoint:
		sCodeName = GenerateCodeName(sCodeNamePrefix + "Point");
		eItemType = ITEM_PointFixture;
		break;
	}

	EntityTreeItemData *pNewItem = new EntityTreeItemData(m_ModelRef, ENTDECLTYPE_Static, sCodeName, eItemType, ENTTYPE_Item, QUuid(), QUuid::createUuid());
	InsertTreeItem(m_ModelRef.GetItem().GetProject(), pNewItem, GetFixtureFolderTreeItem(), iRow);

	if(pNewItem->GetEditModel()->IsVectorModel() == false)
		HyGuiLog("EntityTreeModel::Cmd_AllocFixtureTreeItem - did not create an edit mode vector model", LOGTYPE_Error);
	
	static_cast<VectorModel *>(pNewItem->GetEditModel())->InitPrimTreeItemData(pNewItem, 0);
	return pNewItem;
}

bool EntityTreeModel::Cmd_ReaddChild(EntityTreeItemData *pItem, int iRow)
{
	TreeModelItem *pParentTreeItem = nullptr;
	if(pItem->IsFixtureItem())
		pParentTreeItem = GetFixtureFolderTreeItem();
	else if(pItem->GetType() == ITEM_PrimLayer)
	{
		EntityTreeItemData *pPrimNode = nullptr;
		int primLayerIndex = GetPrimLayerIndex(pItem, pPrimNode);
		if(primLayerIndex < 0 || pPrimNode == nullptr)
		{
			HyGuiLog("EntityTreeModel::Cmd_ReaddChild could not find parent PrimNode for PrimLayer item being readded", LOGTYPE_Error);
			return false;
		}
		pParentTreeItem = GetItem(FindIndex<EntityTreeItemData *>(pPrimNode, 0));
	}
	else
	{
		pParentTreeItem = GetRootTreeItem();

		// If apart of GUI layout, determine its layout parent
		if(m_PoppedGuiItemsMap.contains(pItem))
		{
			InsertGuiItem(m_PoppedGuiItemsMap[pItem].first, m_PoppedGuiItemsMap[pItem].second);

			if(m_ModelRef.GetBaseClassType() == ENTBASECLASS_HyGui)
				pParentTreeItem = GetItem(FindIndex<EntityTreeItemData *>(FindTreeItemData(m_PoppedGuiItemsMap[pItem].first), 0));
		}
	}

	bool bFoundArrayFolder = false;
	if(pItem->GetEntType() == ENTTYPE_ArrayItem)
		bFoundArrayFolder = FindOrCreateArrayFolder(pParentTreeItem, pItem->GetCodeName(), pItem->GetType(), iRow);

	bool bAppendItem = (iRow < 0 || (pItem->GetEntType() == ENTTYPE_ArrayItem && bFoundArrayFolder == false));
	iRow = bAppendItem ? pParentTreeItem->GetNumChildren() : iRow;
	return InsertTreeItem(m_ModelRef.GetItem().GetProject(), pItem, pParentTreeItem, iRow);
}

int32 EntityTreeModel::Cmd_PopChild(EntityTreeItemData *pItem)
{
	QModelIndex itemIndex = FindIndex<EntityTreeItemData *>(pItem, 0);
	if(itemIndex.isValid() == false)
	{
		HyGuiLog("EntityTreeModel::Cmd_PopChild could not find index for pItem", LOGTYPE_Error);
		return -1;
	}

	TreeModelItem *pTreeItem = GetItem(itemIndex);
	TreeModelItem *pParentTreeItem = pTreeItem->GetParent();

	int32 iRow = pTreeItem->GetIndex();
	QModelIndex parentIndex = createIndex(pParentTreeItem->GetIndex(), 0, pParentTreeItem);
	if(removeRow(iRow, parentIndex) == false)
	{
		HyGuiLog("ExplorerModel::PopChild() - removeRow failed", LOGTYPE_Error);
		return -1;
	}

	// If item removed was apart of an array, check if its array folder is now empty. If so, remove the array folder too
	EntityTreeItemData *pParentTreeItemData = pParentTreeItem->data(0).value<EntityTreeItemData *>();
	if(pParentTreeItemData->GetEntType() == ENTTYPE_ArrayFolder && pParentTreeItem->GetNumChildren() == 0)
	{
		TreeModelItem *pArrayFolderParent = pParentTreeItem->GetParent();
		
		int iArrayFolderRow = pParentTreeItem->GetIndex();
		if(removeRow(iArrayFolderRow, createIndex(pArrayFolderParent->GetIndex(), 0, pArrayFolderParent)) == false)
			HyGuiLog("ExplorerModel::PopChild() - removeRow failed for array folder", LOGTYPE_Error);

		iRow = iArrayFolderRow; // Return the ArrayFolder row so if the item gets readded, it'll recreate the ArrayFolder on the same row
	}

	// If apart of GUI layout, remove it
	PopGuiItem(pItem);

	return iRow;
}

QVariant EntityTreeModel::data(const QModelIndex &indexRef, int iRole /*= Qt::DisplayRole*/) const
{
	TreeModelItem *pTreeItem = GetItem(indexRef);
	if(pTreeItem == m_pRootItem)
		return QVariant();

	if(iRole == Qt::UserRole)
		return ITreeModel::data(indexRef, iRole);

	EntityTreeItemData *pItem = pTreeItem->data(0).value<EntityTreeItemData *>();
	TreeModelItemData *pReferencedItemData = m_ModelRef.GetItem().GetProject().FindItemData(pItem->GetReferencedItemUuid());

	switch(iRole)
	{
	case Qt::DisplayRole:		// The key data to be rendered in the form of text. (QString)
	case Qt::EditRole:			// The data in a form suitable for editing in an editor. (QString)
	case Qt::StatusTipRole:		// The data displayed in the status bar. (QString)
		if(indexRef.column() == COLUMN_CodeName)
		{
			if(pItem->GetEntType() == ENTTYPE_ArrayFolder)
				return QVariant(pItem->GetCodeName() % "[" % QString::number(pTreeItem->GetNumChildren()) % "]");
			else if(pItem->GetEntType() == ENTTYPE_ArrayItem || pItem->GetEntType() == ENTTYPE_SubItem)
				return QVariant("[" % QString::number(pTreeItem->GetIndex()) % "] - " % pItem->GetThisUuid().toString(QUuid::StringFormat::WithoutBraces).split('-')[0]);
			else
				return QVariant(pItem->GetCodeName());
		}
		else if(indexRef.column() == COLUMN_ItemPath)
		{
			if(pReferencedItemData)
			{
				if(pReferencedItemData->IsProjectItemData())
					return static_cast<ProjectItemData *>(pReferencedItemData)->GetName(true);
				else if(pReferencedItemData->IsAssetItem())
					return static_cast<IAssetItemData *>(pReferencedItemData)->GetPropertyInfo();
			}
			
			return QVariant();
		}
		else // COLUMN_EditModeBtn
			return QVariant();

	case Qt::DecorationRole:	// The data to be rendered as a decoration in the form of an icon. (QColor, QIcon or QPixmap)
		if(indexRef.column() == COLUMN_EditMode)
		{
			if(pItem->GetEditModel())
			{
				EntityDraw *pEntityDraw = static_cast<EntityDraw *>(m_ModelRef.GetItem().GetDraw());
				if(pEntityDraw && pEntityDraw->GetCurEditItem() && pEntityDraw->GetCurEditItem()->GetEntityTreeItemData() == pItem)
					return QVariant(QIcon(":/icons16x16/generic-editMode.png"));
				else
					return QVariant(QIcon(":/icons16x16/generic-editMode-disabled.png"));
			}

			return QVariant();
		}
		if(indexRef.column() != COLUMN_CodeName)
			return QVariant();

		if(pItem->GetType() == ITEM_ActorMover)
			return QIcon(":/icons16x16/shapes/shapes_capsule.png");
		else if(pItem->GetType() == ITEM_UiLayout)
		{
			int iStateIndex = 0;
			if(m_ModelRef.GetItem().GetWidget())
				iStateIndex = m_ModelRef.GetItem().GetWidget()->GetCurStateIndex();
			const EntityDopeSheetScene &dopeSheetSceneRef = static_cast<EntityStateData *>(m_ModelRef.GetStateData(iStateIndex))->GetDopeSheetScene();

			
			QString sIconUrl = ":/icons16x16/layout-";
		
			QJsonValue dataVal = dopeSheetSceneRef.BasicExtrapolateKeyFrameProperty(pItem, dopeSheetSceneRef.GetCurrentFrame(), "Layout", "Orientation");
			if(dataVal.isNull() == false)
			{
				if(dataVal.isString() == false)
					HyGuiLog("EntityTreeModel::data() - Layout 'Orientation' property is not a JSON string", LOGTYPE_Error);
				
				for(int iOrientIndex = 0; iOrientIndex < HYNUM_ORIENTATIONS; ++iOrientIndex)
				{
					if(dataVal.toString().compare(HyGlobal::OrientationName(static_cast<HyOrientation>(iOrientIndex))) == 0)
					{
						switch(static_cast<HyOrientation>(iOrientIndex))
						{
						case HYORIENT_Horizontal:	sIconUrl += "horizontal"; break;
						case HYORIENT_Vertical:		sIconUrl += "vertical"; break;
						default:
							HyGuiLog("EntityTreeModel::data() - Layout unhandled orientation", LOGTYPE_Error);
							break;
						}
						break; // for loop
					}
				}

				QJsonValue dataVal = dopeSheetSceneRef.BasicExtrapolateKeyFrameProperty(pItem, dopeSheetSceneRef.GetCurrentFrame(), "Layout", "Reverse");
				if(dataVal.isUndefined() == false && dataVal.isNull() == false)
				{
					if(dataVal.isBool() == false)
						HyGuiLog("EntityTreeModel::data() - Layout 'Reverse' property is not a JSON bool", LOGTYPE_Error);

					if(dataVal.toBool())
						sIconUrl += "-reverse";
				}

				sIconUrl += ".png";
			}
			else
				sIconUrl += "horizontal.png"; // Default

			return QVariant(QIcon(sIconUrl));
		}
		else if(pItem->GetType() == ITEM_PrimLayer || pItem->GetType() == ITEM_ShapeFixture)
		{
			int iStateIndex = 0;
			if(m_ModelRef.GetItem().GetWidget())
				iStateIndex = m_ModelRef.GetItem().GetWidget()->GetCurStateIndex();
			const EntityDopeSheetScene &dopeSheetSceneRef = static_cast<EntityStateData *>(m_ModelRef.GetStateData(iStateIndex))->GetDopeSheetScene();

			QString sIconUrl = ":/icons16x16/shapes/" % QString(pItem->GetType() == ITEM_PrimLayer ? "primitive_" : "shapes_");

			QJsonValue dataVal = dopeSheetSceneRef.BasicExtrapolateKeyFrameProperty(pItem, dopeSheetSceneRef.GetCurrentFrame(), pItem->GetType() == ITEM_PrimLayer ? "Primitive Layer" : "Shape", "Data");
			if(dataVal.isUndefined() == false && dataVal.isNull() == false)
			{
				if(dataVal.isObject() == false)
				{
					//HyGuiLog("EntityTreeModel::data() - PrimLayer/Fixture 'Data' property is not a JSON object", LOGTYPE_Error);
					QJsonValue::Type eType = dataVal.type();
					sIconUrl += "icon.png";
					return QVariant(QIcon(sIconUrl));
				}

				QJsonObject shapeDataObj = dataVal.toObject();
				
				QString sType = shapeDataObj["type"].toString();
				if(sType.compare(HYLINECHAIN_Name) == 0)
					sIconUrl += "lineChain.png";
				else if(sType.compare(HYPOINT_Name) == 0)
					sIconUrl += "point.png";
				else
				{
					EditorShape eShapeType = HyGlobal::GetShapeFromString(shapeDataObj["type"].toString());
					switch(eShapeType)
					{
					case SHAPE_Box:			sIconUrl += "box.png"; break;
					case SHAPE_Circle:		sIconUrl += "circle.png"; break;
					case SHAPE_LineSegment:	sIconUrl += "lineSeg.png"; break;
					case SHAPE_Polygon:		sIconUrl += "polygon.png"; break;
					case SHAPE_Capsule:		sIconUrl += "capsule.png"; break;
					case SHAPE_None:
					default:
						sIconUrl += "icon.png";
						break;
					}
				}
			}
			else
				sIconUrl += "icon.png";

			return QVariant(QIcon(sIconUrl));
		}

		if(pReferencedItemData)
		{
			if(pReferencedItemData->IsProjectItemData())
			{
				ProjectItemData *pProjItem = static_cast<ProjectItemData *>(pReferencedItemData);
				if(pProjItem->IsExistencePendingSave())
					return QVariant(pItem->GetIcon(SUBICON_New));
				else if(pProjItem->IsSaveClean() == false)
					return QVariant(pItem->GetIcon(SUBICON_Dirty));
			}
			else
				return QVariant(pReferencedItemData->GetIcon(SUBICON_None));
		}

		if(pItem->GetEntType() == ENTTYPE_FixtureFolder)
			return QIcon(":/icons16x16/fixture-folder.png");
		else if(pItem->GetEntType() == ENTTYPE_ArrayFolder)
			return HyGlobal::ItemIcon(pItem->GetType(), SUBICON_Open);
			
		return QVariant(pItem->GetIcon(SUBICON_None));

	case Qt::ToolTipRole:		// The data displayed in the item's tooltip. (QString)
		return QVariant();// QVariant(pItem->GetThisUuid().toString());

	default:
		return QVariant();
	}

	return QVariant();
}

/*virtual*/ Qt::ItemFlags EntityTreeModel::flags(const QModelIndex &indexRef) const /*override*/
{
	EntityTreeItemData *pItem = GetItem(indexRef)->data(0).value<EntityTreeItemData *>();
	Qt::ItemFlags returnFlags = Qt::NoItemFlags;

	if(indexRef.column() == COLUMN_EditMode)
	{
		returnFlags |= Qt::ItemIsEnabled;
	}
	else
	{
		if(pItem->IsSelectable())
			returnFlags |= Qt::ItemIsSelectable | Qt::ItemIsEnabled;
	}
	
	return returnFlags;
}

/*virtual*/ void EntityTreeModel::OnTreeModelItemRemoved(TreeModelItem *pTreeItem) /*override*/
{
}

QString EntityTreeModel::GenerateCodeName(QString sDesiredName) const
{
	// Use 'HyGlobal::CodeNameValidator()' (QRegExpValidator) to make sure 'sDesiredName' is valid
	int pos = 0;
	if(HyGlobal::CodeNameValidator()->validate(sDesiredName, pos) != QValidator::Acceptable)
		sDesiredName.remove(QRegularExpression("[^a-zA-Z0-9_]"));

	if(sDesiredName.isEmpty())
		sDesiredName = "unnamed";

	QList<EntityTreeItemData *> childList, fixtureList, layoutList;
	GetTreeItemData(childList, fixtureList, layoutList);
	childList += fixtureList; // Only combine children and fixtures since they all need to be unique

	uint uiConflictCount = 0;
	bool bIsUnique = false;
	do
	{
		QString sFullCodeName = sDesiredName;
		if(uiConflictCount > 0)
			sFullCodeName += QString::number(uiConflictCount + 1);

		int i = 0;
		for(; i < childList.size(); ++i)
		{
			if(childList[i] == nullptr)
				continue;

			if(sFullCodeName.compare(childList[i]->GetCodeName()) == 0)
			{
				uiConflictCount++;
				break;
			}
		}
		if(i == childList.size())
		{
			sDesiredName = sFullCodeName;
			bIsUnique = true;
		}

	} while(!bIsUnique);

	return sDesiredName;
}

void EntityTreeModel::AllocateSubEntityChildTreeItems(EntityTreeItemData *pSubEntityTreeItemData, QJsonObject subEntChildUuidMapObj)
{
	QUuid sourceEntUuid = pSubEntityTreeItemData->GetReferencedItemUuid();
	TreeModelItemData *pFoundItem = m_ModelRef.GetItem().GetProject().FindItemData(sourceEntUuid);
	if(pFoundItem == nullptr || pFoundItem->IsProjectItemData() == false)
	{
		HyGuiLog("EntityTreeModel::AllocateSubEntityChildTreeItems - could not find source entity for sub-entity tree item", LOGTYPE_Error);
		return;
	}
	ProjectItemData *pSourceSubEntityItemData = static_cast<ProjectItemData *>(pFoundItem);
	EntityModel *pSourceSubEntModel = static_cast<EntityModel *>(pSourceSubEntityItemData->GetModel());
	if(pSourceSubEntModel == nullptr)
	{
		HyGuiLog("EntityTreeModel::AllocateSubEntityChildTreeItems - Model was not loaded for sub-entity tree item", LOGTYPE_Error);
		return;
	}

	QModelIndex subEntIndex = FindIndex<EntityTreeItemData *>(pSubEntityTreeItemData, 0);
	QList<TreeModelItemData *> subEntTreeItemDataList = GetItemsRecursively(subEntIndex);
	subEntTreeItemDataList.removeIf([&](TreeModelItemData *pItemData)
		{
			return (pItemData == pSubEntityTreeItemData);
		});

	// Now (re)allocate all the children recursively using `pSourceSubEntModel`
	std::function<void(TreeModelItem *, TreeModelItem *)> fpAllocSubEntChildren =
		[&](TreeModelItem *pSourceParentItem, TreeModelItem *pInsertParentItem)
		{
			for(int i = 0; i < pSourceParentItem->GetNumChildren(); ++i)
			{
				EntityTreeItemData *pSourceChildItemData = pSourceParentItem->GetChild(i)->data(0).value<EntityTreeItemData *>();
				if(pSourceChildItemData == nullptr)
					continue;

				QJsonObject subEntChildObj;
				pSourceChildItemData->InsertJsonInfo_Desc(subEntChildObj);
				subEntChildObj["declarationType"] = ENTITYITEMDECLARATIONTYPE_STRINGS[ENTDECLTYPE_Referenced];
				subEntChildObj["itemUUID"] = pSourceChildItemData->GetThisUuid().toString(QUuid::WithoutBraces);
				for(QString sKey : subEntChildUuidMapObj.keys())
				{
					QJsonObject subEntChildDescObj = subEntChildUuidMapObj[sKey].toObject();
					if(QUuid(subEntChildDescObj["itemUUID"].toString()) == pSourceChildItemData->GetThisUuid())
					{
						subEntChildObj["UUID"] = sKey;
						break;
					}
				}
				if(subEntChildObj.contains("UUID") == false)
					subEntChildObj["UUID"] = QUuid::createUuid().toString(QUuid::WithoutBraces);

				EntityTreeItemData *pChildItemData = FindTreeItemData(QUuid(subEntChildObj["UUID"].toString()));
				if(pChildItemData == nullptr)
				{
					// Create a new EntityTreeItemData for this child and insert it into the sub-entity tree
					pChildItemData = new EntityTreeItemData(m_ModelRef, subEntChildObj, pSourceChildItemData->GetEntType());
					InsertTreeItem(m_ModelRef.GetItem().GetProject(), pChildItemData, pInsertParentItem, -1);
				}
				else
				{
					subEntTreeItemDataList.removeOne(pChildItemData); // Remove this child from the list of items to be deleted
				}

				for(QString sKey : subEntChildUuidMapObj.keys())
				{
					if(QUuid(sKey) == QUuid(subEntChildObj["UUID"].toString()))
					{
						QJsonObject ctorObj = subEntChildUuidMapObj[sKey].toObject()["ctor"].toObject();
						m_ModelRef.GetCtorKeyFramesMap()[pChildItemData] = ctorObj;
					}
				}
				
				// Recursively allocate children of this child
				fpAllocSubEntChildren(pSourceParentItem->GetChild(i), GetItem(FindIndex<EntityTreeItemData *>(pChildItemData, 0)));
			}
		};
	fpAllocSubEntChildren(pSourceSubEntModel->GetTreeModel().GetRootTreeItem(), GetItem(subEntIndex));

	// Remove any remaining items in subEntTreeItemDataList that were not reallocated
	for(TreeModelItemData *pItemDataToRemove : subEntTreeItemDataList)
	{
		// TODO: Check for children and remove stale descendants in a safe postorder so Cmd_RemoveTreeItem is called on all of them
		QList<EntityTreeItemData *> removeList;
		
		TreeModelItem *pTreeItem = GetItem(FindIndex<EntityTreeItemData *>(static_cast<EntityTreeItemData *>(pItemDataToRemove), 0));

		EntityTreeItemData *pEntTreeItemData = static_cast<EntityTreeItemData *>(pItemDataToRemove);
		m_ModelRef.Cmd_RemoveTreeItem(pEntTreeItemData);
	}
}

bool EntityTreeModel::FindOrCreateArrayFolder(TreeModelItem *&pParentTreeItemOut, QString sCodeName, ItemType eItemType, int iRowToCreateAt)
{
	bool bFoundArrayFolder = false;

	// Find array tree item parent or create it
	for(int i = 0; i < pParentTreeItemOut->GetNumChildren(); ++i)
	{
		EntityTreeItemData *pSubItem = pParentTreeItemOut->GetChild(i)->data(0).value<EntityTreeItemData *>();
		if(sCodeName == pSubItem->GetCodeName() && pSubItem->GetEntType() == ENTTYPE_ArrayFolder)
		{
			pParentTreeItemOut = pParentTreeItemOut->GetChild(i);
			bFoundArrayFolder = true;
			break;
		}
	}

	if(bFoundArrayFolder == false)
	{
		QModelIndex parentIndex = FindIndex<EntityTreeItemData *>(pParentTreeItemOut->data(0).value<EntityTreeItemData *>(), 0);
		int iArrayFolderRow = (iRowToCreateAt == -1 ? pParentTreeItemOut->GetNumChildren() : iRowToCreateAt);

		//if(pParentTreeItemOut->GetNumChildren() > 0)
		//	iArrayFolderRow = HyMath::Min(iArrayFolderRow, pParentTreeItemOut->GetNumChildren() - 1);

		if(insertRow(iArrayFolderRow, parentIndex) == false)
		{
			HyGuiLog("EntityTreeModel::FindOrCreateArrayFolder - ArrayFolder insertRow failed", LOGTYPE_Error);
			return false;
		}
		// Allocate and store the new array folder item in the tree model
		EntityTreeItemData *pNewItem = new EntityTreeItemData(m_ModelRef, ENTDECLTYPE_Static, sCodeName, eItemType, ENTTYPE_ArrayFolder, QUuid(), QUuid());
		QVariant v;
		v.setValue(pNewItem);
		for(int iCol = 0; iCol < NUMCOLUMNS; ++iCol)
		{
			if(setData(index(iArrayFolderRow, iCol, parentIndex), v, Qt::UserRole) == false)
				HyGuiLog("ExplorerModel::FindOrCreateArrayFolder() - setData failed", LOGTYPE_Error);
		}

		pParentTreeItemOut = pParentTreeItemOut->GetChild(iArrayFolderRow);
	}

	return bFoundArrayFolder;
}
