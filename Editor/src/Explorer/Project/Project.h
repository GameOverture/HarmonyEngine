/**************************************************************************
 *	Project.h
 *
 *	Harmony Engine - HyEditor
 *	Copyright (c) 2016 Jason Knobler
 *
 *	GPL/LGPL License:
 *	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
 *************************************************************************/
#ifndef PROJECT_H
#define PROJECT_H

#include "ExplorerWidget.h"
#include "ProjectDraw.h"
#include "ProjectItemData.h"
#include "ExplorerItemData.h"
#include "DlgProjectSettings.h"
#include "SurfaceMaterialsModel.h"
#include "IMimeData.h"

#include "vendor/libtiled/map.h"

#include <QQueue>
#include <QJsonObject>
#include <QStandardItemModel>
#include <QStringListModel>
#include <QFileSystemWatcher>

// Forward declaration
class SourceManager;
class AtlasManager;
class IManagerModel;
class ManagerWidget;
class AudioManager;
class Harmony;
class ExplorerModel;

class ProjectTabBar : public QTabBar
{
	Q_OBJECT

	Project *										m_pProjectOwner;
	QList<ProjectItemData *>						m_CycleOrderList;

public:
	ProjectTabBar(Project *pProjectOwner);
	virtual ~ProjectTabBar();

	Project *GetProjectOwner();
	QList<ProjectItemData *> GetCycleOrder();

	void OnTabBarProjItemDataChanged(ProjectItemData *pItem);
	void OnTabBarProjItemDataRemoved(ProjectItemData *pItem);

protected:
	virtual void dragEnterEvent(QDragEnterEvent *pEvent) override;
	virtual void dropEvent(QDropEvent *pEvent) override;
};

class Project : public ExplorerItemData
{
	Q_OBJECT

	QJsonObject											m_SettingsObj;

	ProjectDraw *										m_pDraw;

	SourceManager *										m_pSourceManager;
	ManagerWidget *										m_pSourceWidget;
	AtlasManager *										m_pAtlasManager;
	ManagerWidget *										m_pAtlasWidget;
	AudioManager *										m_pAudioManager;
	ManagerWidget *										m_pAudioWidget;

	QStandardItemModel									m_FontListModel;

	QStringListModel									m_CollisionFilterModel;
	SurfaceMaterialsModel								m_SurfaceMaterialsModel;

	ProjectTabBar *										m_pTabBar;
	ProjectItemData *									m_pCurOpenItem;

	FileDataPair										m_ProjectFileData;

	uint32												m_uiSnappingSettings;	// Snapping

	Tiled::Map::EditorSettings							m_TileMapSettings;		// Meta-data tile map storage configuration (runtime is optimized differently)

	QMap<QUuid, TreeModelItemData *>					m_ItemDataUuidMap;		// Lookup map to help find tree item data pointers

	QSet<IManagerModel *>								m_DirtyManagerSet;		// Dirty managers that need to SaveMeta() & SaveData() before a ReloadHarmony()
	QSet<ProjectItemData *>								m_DirtyProjItemSet;		// Dirty items that need to be resaved before a ReloadHarmony()

	QFileSystemWatcher									m_OpenFileWatcher;		// Watches for source control pulls, which require reloading the project (otherwise saving in current state would overwrite and lose those changes)
	QFileSystemWatcher									m_FontFileWatcher;		// Detects when changes to the scannable font directories happen

	bool												m_bHasError;
	bool												m_bExplorerModelLoaded;
	
public:
	Project(const QString sProjectFilePath, ExplorerModel &modelRef);
	virtual ~Project();

	QString GetName() const;
	virtual QString GetName(bool bWithPrefix) const override;
	
	void LoadExplorerModel();

	bool HasError() const;
	
	QJsonObject GetSettingsObj() const;
	void SaveSettingsObj(QJsonObject newSettingsObj);

	QString GetDirPath() const;
	QString GetTitle() const;

	int GetEntityUpdatesPerSec() const; // Returns "UpdatesPerSec", unless "UpdatesPerSec" is 0, then returns 60

	QString GetAbsPath() const;
	QString GetAssetsAbsPath() const;
	QString GetAssetsRelPath() const;
	QString GetMetaAbsPath() const;
	QString GetMetaRelPath() const;
	QString GetSourceAbsPath() const;
	QString GetSourceRelPath() const;
	QString GetBuildAbsPath() const;
	QString GetBuildRelPath() const;
	QString GetUserAbsPath() const;

	const Tiled::Map::EditorSettings &GetTileMapSettings() const;

	IManagerModel *GetManagerModel(AssetManagerType eManagerType);

	SourceManager &GetSourceModel();
	ManagerWidget *GetSourceWidget();
	AtlasManager &GetAtlasModel();
	ManagerWidget *GetAtlasWidget();
	AudioManager &GetAudioModel();
	ManagerWidget *GetAudioWidget();

	void AddDirtyItems(IManagerModel *pDirtyManager, QList<ProjectItemData *> dirtyProjItemList);
	void ReloadHarmony();

	bool PasteAssets(QJsonArray &assetArrayRef, AssetManagerType eAssetType, int &iNumImportedAssetsOut);

	//void SetAudioModel(QJsonObject audioObj);

	QStandardItemModel *GetFontListModel();

	void ScanSystemFonts();
	void ScanMetaFontDir();

	QStringListModel *GetCollisionFilterModel();
	void SetCollisionFilter(int iIndex, QString sNewName);

	SurfaceMaterialsModel *GetSurfaceMaterialsModel();
	void GetSurfaceMaterialInfo(QUuid uuid, QString &sNameOut, HyColor &colorOut);

	ProjectTabBar *GetTabBar();
	ProjectItemData *GetCurrentOpenItem();

	void OnCameraUpdated();

	// ProjectDraw functions
	ProjectDraw *GetProjDraw();
	void SetRenderSize(int iWidth, int iHeight);
	float GetGridSize() const;
	
	void ShowGridBackground(bool bShow);
	void ShowGridOrigin(bool bShow);
	void ShowGridOverlay(bool bShow);

	uint32 GetSnappingSettings() const;
	void SetSnappingSettings(uint32 uiSnappingSettings, bool bSaveUserData);

	void SaveItemData(ItemType eType, QString sPath, const FileDataPair &itemFileDataRef, bool bWriteToDisk);
	void DeleteItemData(ItemType eType, QString sPath, bool bWriteToDisk);
	void DeletePrefixAndContents(QString sPrefix, bool bWriteToDisk);

	QString RenameItem(ItemType eType, QString sOldPath, QString sNewPath);
	QString RenamePrefix(QString sOldPath, QString sNewPath);

	bool DoesItemExist(ItemType eType, QString sPath) const;
	const QMap<QUuid, TreeModelItemData *> &GetItemMap() const;

	void SaveUserData() const;

	void AddItemDataLookup(TreeModelItemData *pItemData);
	void RemoveItemDataLookup(const QUuid &uuid);
	TreeModelItemData *FindItemData(const QUuid &uuid);

	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// TreeModelItemData DEPENDENCIES LINK FUNCTIONS
	QList<TreeModelItemData *> IncrementDependencies(TreeModelItemData *pItemDepender, QList<QUuid> dependeeList);
	QList<TreeModelItemData *> IncrementDependencies(TreeModelItemData *pItemDepender, QList<TreeModelItemData *> dependeeItemDataList);
	void DecrementDependencies(TreeModelItemData *pItemDepender, QList<QUuid> dependeeList);
	void DecrementDependencies(TreeModelItemData *pItemDepender, QList<TreeModelItemData *> dependeeItemDataList);
	//////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// These tab functions are only called from MainWindow
	void OpenTab(ProjectItemData *pItem);
	void CloseTab(ProjectItemData *pItem);
	bool CloseAllTabs();

	// This is called in Harmony during a reload project
	void UnloadAllTabs();

	void ApplySaveEnables();
	bool IsUnsavedOpenItems();

	void RunCMakeGui();

	// IHyEngine
	bool HarmonyInitialize();
	bool HarmonyUpdate();
	void HarmonyShutdown();

public Q_SLOTS:
	void OnTabBarCurrentChanged(int iIndex);
	void OnCloseTab(int iIndex);
	void OnFontsChanged(const QString &sPath);

private:
	QJsonObject ReadProjFile();
	void WriteGameData();
	void WriteMetaData();
	bool LoadDataObj(QString sFilePath, QJsonObject &dataObjRef);
	bool LoadPhysicsData();
	void WritePhysicsData();
	void DeleteItemInDataObj(ItemType eType, QString sPath, QJsonObject &dataObjRef);
	void RenameItemInDataObj(ItemType eType, QString sOldPath, QString sNewPath, QJsonObject &dataObjRef);
	void RenamePrefixInDataObj(QString sOldPath, QString sNewPath, QJsonObject &dataObjRef);

	void RefreshNamesOnTabs();
};

#endif // PROJECT_H
