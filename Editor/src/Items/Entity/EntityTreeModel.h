/**************************************************************************
*	EntityTreeModel.h
*
*	Harmony Engine - HyEditor
*	Copyright (c) 2023 Jason Knobler
*
*	GPL/LGPL License:
*	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
*************************************************************************/
#ifndef ENTITYTREEMODEL_H
#define ENTITYTREEMODEL_H

#include "ProjectItemData.h"
#include "EntityTreeItemData.h"
#include "AtlasTileSet.h"
#include "ITreeModel.h"

#include <QObject>
#include <QJsonArray>

class EntityModel;

class EntityTreeModel : public ITreeModel
{
	friend class EntityModel;

	Q_OBJECT

	EntityModel &										m_ModelRef;

	EntityTreeItemData *								m_pRootTreeItemData;						// The root item data itself. It stores all the properties for EVERY available base class to choose from. The properties are shown/hidden and serialized to runtime accordingly.
	EntityTreeItemData *								m_FusedTreeItemData[NUM_ENTBASECLASSTYPES];	// Each base class type can have one "fused" item that is a component of the class declaration

	QList<EntityTreeItemData *>							m_GuiLayoutItemList;						// GUI layouts and spacers may be removed temporarily based on chosen entity base class, and are preserved in this list

public:
	enum ColumnType
	{
		COLUMN_CodeName = 0,
		COLUMN_ItemPath,
		COLUMN_EditMode,

		NUMCOLUMNS
	};

	// Only applicable when entity base class type is HyGui
	struct GuiItem
	{
		QUuid												m_Uuid;						// References a widget, or a layout/spacer
		QList<GuiItem>										m_ChildList;				// Only used when type is ITEM_UiLayout
		HyLayoutHandle										m_hHandle;					// Only used when type is ITEM_UiLayout or ITEM_UiSpacer and gets reset on FlushRootEntity()

		GuiItem(QUuid uuid) : m_Uuid(uuid), m_hHandle(HY_UNUSED_HANDLE)
		{ }
		GuiItem(QJsonObject serializedObj) : m_hHandle(HY_UNUSED_HANDLE)
		{
			if(serializedObj.isEmpty())
				return;

			m_Uuid = QUuid(serializedObj["uuid"].toString());
			if(serializedObj.contains("children"))
			{
				QJsonArray childArray = serializedObj["children"].toArray();
				m_ChildList.reserve(childArray.size());
				for(int i = 0; i < childArray.size(); ++i)
					m_ChildList.emplace_back(childArray[i].toObject());
			}
		}
		bool operator==(const QUuid &other) const { return m_Uuid == other; }
		bool operator!=(const QUuid &other) const { return m_Uuid != other; }
		bool IsValid() const { return m_Uuid.isNull() == false; }

		QJsonObject Serialize() const
		{
			QJsonObject obj;
			obj["uuid"] = m_Uuid.toString(QUuid::WithoutBraces);
			if(m_ChildList.isEmpty() == false)
			{
				QJsonArray childArray;
				for(const GuiItem &child : m_ChildList)
					childArray.append(child.Serialize());
				obj["children"] = childArray;
			}
			return obj;
		}
	};

private:
	GuiItem														m_GuiLayout;				// Serialized as an object "guiLayout" - purpose is to store the GUI layout heirarchy
	QMap<EntityTreeItemData *, std::pair<QUuid, QJsonObject>>	m_PoppedGuiItemsMap;		// Value = <parent UUID, GuiItem JSON obj>

public:
	explicit EntityTreeModel(EntityModel &modelRef, QString sEntityCodeName, QJsonObject fileMetaObj, QObject *pParent = nullptr);
	virtual ~EntityTreeModel();
	
	TreeModelItem *GetRootTreeItem() const;
	EntityTreeItemData *GetRootTreeItemData() const;

	TreeModelItem *GetFixtureFolderTreeItem() const;
	EntityTreeItemData *GetFixtureFolderTreeItemData() const;

	QList<EntityTreeItemData *> GetAllFusedItemData() const;

	TreeModelItem *GetArrayFolderTreeItem(EntityTreeItemData *pArrayItem) const;
	EntityTreeItemData *GetArrayFolderTreeItemData(EntityTreeItemData *pArrayItem) const;

	QList<EntityTreeItemData *> GetGuiLayoutItemDataList() const;
	void InsertGuiItem(QUuid uuidParent, QJsonObject guiItemObj);
	bool PopGuiItem(EntityTreeItemData *pItem);
	GuiItem *FindGuiItem(EntityTreeItemData *pItem); // Find the GuiItem that corresponds to 'pItem'
	QUuid FindGuiLayoutUuid(EntityTreeItemData *pItem, bool bReturnSelfIfLayout) const; // Find the layout that contains 'pItem' and return its UUID
	void RefreshGuiLayout(); // Take the current heirarchy in the model and set it as m_GuiLayout

	GuiItem &GetGuiRootLayout();
	uint32 GetGuiHandle(QUuid uuid); // Returns either a HyLayoutHandle or HySpacerHandle
	QJsonObject SerializeGuiLayout() const;

	// Does not retrieve the root entity data. childListOut contains the fused items
	void GetTreeItemData(QList<EntityTreeItemData *> &childListOut, QList<EntityTreeItemData *> &fixtureListOut, QList<EntityTreeItemData *> &layoutListOut) const;

	void GetSelectedTreeItemData(QList<EntityTreeItemData *> &childListOut, QList<EntityTreeItemData *> &fixtureListOut) const;
	EntityTreeItemData *FindTreeItemData(QUuid uuid) const;

	// PRIMNODES / PRIMLAYERS
	int GetPrimLayerIndex(EntityTreeItemData *pPrimLayer, EntityTreeItemData *&pPrimNodeOut) const;
	std::vector<EntityTreeItemData *> FindPrimLayers(EntityTreeItemData *pPrimNode) const;
	EntityTreeItemData *FindPrimNode(EntityTreeItemData *pPrimLayer) const;

	bool IsItemValid(TreeModelItemData *pItem, bool bShowDialogsOnFail) const;

private: // These functions should only be called by EntityModel's Cmd_ functions
	void Cmd_ResetFusedItems(); // (Re)inserts fuse items into the item tree model. It will also destruct/construct the GUI layout heirarchy
	EntityTreeItemData *Cmd_AllocChildTreeItem(ProjectItemData *pProjItem, QString sCodeNamePrefix, int iRow = -1);
	EntityTreeItemData *Cmd_AllocAssetTreeItem(IAssetItemData *pAssetItem, QString sCodeNamePrefix, int iRow = -1);
	EntityTreeItemData *Cmd_AllocTileMapTreeItem(QString sCodeNamePrefix, int iRow = -1);
	EntityTreeItemData *Cmd_AllocExistingTreeItem(QJsonObject descObj, EntityItemType eEntType, int iRow);
	EntityTreeItemData *Cmd_AllocGuiItemTreeItem(ItemType eGuiItemType, QString sCodeNamePrefix, QUuid guiLayoutParentUuid, int iRow = -1);
	EntityTreeItemData *Cmd_AllocPrimNodeTreeItem(QString sCodeNamePrefix, int iRow = -1);
	EntityTreeItemData *Cmd_AllocPrimLayerTreeItem(EntityTreeItemData *pPrimNode, int iRow = -1);
	EntityTreeItemData *Cmd_AllocFixtureTreeItem(EditModeType eEditModeType, QString sCodeNamePrefix, int iRow = -1);
	bool Cmd_ReaddChild(EntityTreeItemData *pItem, int iRow);
	int32 Cmd_PopChild(EntityTreeItemData *pItem);

public:
	QVariant data(const QModelIndex &index, int iRole = Qt::DisplayRole) const override;
	virtual Qt::ItemFlags flags(const QModelIndex &index) const override;

	virtual void OnTreeModelItemRemoved(TreeModelItem *pTreeItem) override;

	QString GenerateCodeName(QString sDesiredName) const;

protected:
	void AllocateSubEntityChildTreeItems(EntityTreeItemData *pSubEntityTreeItemData, QJsonObject subEntChildUuidMapObj);
	bool FindOrCreateArrayFolder(TreeModelItem *&pParentTreeItemOut, QString sCodeName, ItemType eItemType, int iRowToCreateAt); // 'pParentTreeItemOut' must point to either Root or BvFolder, it will be reassigned to the ArrayFolder that is either found (return true), or newly created (return false)
};

#endif // ENTITYTREEMODEL_H
