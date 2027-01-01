/**************************************************************************
 *	SourceManager.h
 *
 *	Harmony Engine - HyEditor
 *	Copyright (c) 2021 Jason Knobler
 *
 *	GPL/LGPL License:
 *	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
 *************************************************************************/
#ifndef SOURCEMANAGER_H
#define SOURCEMANAGER_H

#include "IManagerModel.h"

class WgtCodeEditor;
class SourceFile;
class EntityModel;

class SourceManager : public IManagerModel
{
	Q_OBJECT

	friend class SourceImportThread;
	friend class Project;
	friend class DlgAddClassFiles;

	TreeModelItemData *							m_pEntityFolderItem;

	struct ImportClassInfo
	{
		QString									m_sBaseClass;
		bool									m_bIsEntity;
		bool									m_bIsEntityAnimStates;

		ImportClassInfo() : m_bIsEntity(false), m_bIsEntityAnimStates(false)
		{}
		ImportClassInfo(QString sBaseClass, bool bIsEntity, bool bIsEntityAnimStates) :
			m_sBaseClass(sBaseClass),
			m_bIsEntity(bIsEntity),
			m_bIsEntityAnimStates(bIsEntityAnimStates)
		{}
	};
	QList<ImportClassInfo>						m_ImportClassList; // Passed to SourceImportThread to allocate the SourceFile asset data

public:
	SourceManager(Project &projRef);
	virtual ~SourceManager();

	bool GenerateEntitySrcFiles(EntityModel &entityModelRef);
	void DeleteEntitySrcFiles(EntityModel &entityModelRef);
	QMap<QString, ImportClassInfo> GetEditorEntityMap() const;
	
	virtual QString OnBankInfo(uint uiBankIndex) override;
	virtual bool OnBankSettingsDlg(uint uiBankIndex) override;
	virtual QStringList GetSupportedFileExtList() const override;

	void OnAddClass(TreeModelItemData *pFirstSelected);

protected:
	quint32 ComputeFileChecksum(QString sFilterPath, QString sFileName) const;
	QString GenerateSrcFile(TemplateFileType eTemplate, QModelIndex destIndex, QString sClassName, QString sFileName, QString sBaseClass, EntityModel *pEntityModel);
	void GatherSourceFiles(QStringList &srcFilePathListOut, QList<quint32> &checksumListOut) const;
	QString CleanEmscriptenCcall(QString sUserValue) const;

	virtual void OnInit() override;
	virtual void OnCreateNewBank(QJsonObject &newMetaBankObjRef) override;
	virtual IAssetItemData *OnAllocateAssetData(QJsonObject metaObj) override;

	virtual bool OnRemoveAssets(QStringList sPreviousFilterPaths, QList<IAssetItemData *> assetList) override; // Must call DeleteAsset() on each asset
	virtual bool OnReplaceAssets(QStringList sImportAssetList, QList<IAssetItemData *> assetList) override;
	virtual bool OnUpdateAssets(QList<IAssetItemData *> assetList) override;
	virtual bool OnMoveAssets(QList<IAssetItemData *> assetsList, quint32 uiNewBankId) override; // Must call MoveAsset() on each asset

	virtual void OnFlushRepack() override;

	virtual void OnSaveMeta(QJsonObject &metaObjRef) override;
	virtual void OnSaveData(QJsonObject &dataObjRef) override;
};

#endif // SOURCEMANAGER_H
