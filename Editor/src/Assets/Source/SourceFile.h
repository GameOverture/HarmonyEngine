/**************************************************************************
 *	SourceFile.h
 *
 *	Harmony Engine - HyEditor
 *	Copyright (c) 2016 Jason Knobler
 *
 *	GPL/LGPL License:
 *	https://github.com/GameOverture/HarmonyEngine/blob/main/Editor/LICENSE
 *************************************************************************/
#ifndef SourceFile_H
#define SourceFile_H

#include "IAssetItemData.h"
#include "ProjectItemData.h"

#include <QWidget>
#include <QSet>
#include <QJsonObject>
#include <QDataStream>

class WgtCodeEditor;

class SourceFile : public IAssetItemData
{
	Q_OBJECT

	QString					m_sBaseClass;		// The C++ base class, if applicable
	bool					m_bIsEntity;
	bool					m_bIsEntityAnimStates;
	QSet<WgtCodeEditor *>	m_CodeEditorSet;	// Keeps references to any WgtCodeEditor that opens this

public:
	SourceFile(IManagerModel &modelRef,
			   QUuid uuid,
			   QString sBaseClass,
			   bool bIsEntity,
			   bool bIsEntityAnimStates,
			   quint32 uiChecksum,			// Checksum is the (filter path + filename) string all lowercase with forward slashes ('/'). No filter will not have any forward slashes.
			   QString fileName,			// Includes file extension
			   uint uiErrors);
	~SourceFile();

	virtual QString ConstructMetaFileName() const override;
	virtual QString GetPropertyInfo() override;
	virtual QString OnReplaceAllowed() override;
	virtual void InsertUniqueJson(QJsonObject &frameObj) override;

	QString GetBaseClass() const;
	void SetBaseClass(QString sBaseClass);

	bool IsEntity() const;
	void SetIsEntity(bool bIsEntity);
	bool IsEntityAnimStates() const;
	void SetIsEntityAnimStates(bool bIsEntityAnimStates);

	void AddCodeEditor(WgtCodeEditor *pCodeEditor);
	void RemoveCodeEditor(WgtCodeEditor *pCodeEditor);
	bool TryCloseAllCodeEditors();

	QIcon GetSourceIcon() const;

	void UpdateChecksum(quint32 uiChecksum);

	virtual void SetText(QString sText) override; // NOTE: This is renaming the asset. It also renames the file on disk.
};

#endif // SourceFile_H
