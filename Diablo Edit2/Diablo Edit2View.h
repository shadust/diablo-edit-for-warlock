
// Diablo Edit2View.h: CDiabloEdit2View 类的接口
//

#pragma once

#include "afxcmn.h"
#include "CharacterDialogBase.h"
#include "SaveHistory.h"

#include <vector>

class CDiabloEdit2View : public CFormView
{
protected: // 仅从序列化创建
	CDiabloEdit2View() noexcept;
	DECLARE_DYNCREATE(CDiabloEdit2View)

public:
#ifdef AFX_DESIGN_TIME
	enum{ IDD = IDD_DIABLOEDIT2_FORM };
#endif

// 特性
public:
	CDiabloEdit2Doc* GetDocument() const;

// 操作
public:

// 重写
protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持
	virtual void OnInitialUpdate(); // 构造后第一次调用

// 实现
public:
	virtual ~CDiabloEdit2View();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:

// 生成的消息映射函数
protected:
	DECLARE_MESSAGE_MAP()
// 自定义成员
private:
	CString	m_sTitle;
	CString	m_sPathName;
	CCharacterDialogBase	** m_dlgTabPage;
	CTabCtrl m_tcTab;
	CListBox m_lstHistory;
	CStatic m_stHistoryLabel;
	std::vector<CSaveHistoryEntry> m_historyEntries;
	int	m_nTabCurSel,m_nTabPageCount;
	CD2S_Struct	m_Character;
	static const int HISTORY_PANEL_WIDTH = 220;
	static const int HISTORY_PANEL_GAP = 4;
	static const UINT UI_SAVE_HISTORY = 13;
	static const UINT UI_CURRENT_SAVE = 14;
	static const UINT UI_HISTORY_HINT = 15;
	static const UINT MSG_BACKUP_FAILED = 48;
	static const UINT MSG_RELOAD_CURRENT = 49;
	static const UINT MSG_LOAD_BACKUP = 50;
	static const UINT MSG_RESTORE_BACKUP = 51;
	static const UINT MSG_TRY_OPEN_BACKUP = 52;
	static const UINT MSG_LOADED_BACKUP = 53;
	static const UINT MSG_NO_VALID_BACKUP = 54;
	static const UINT SAVE_HISTORY_MENU_LOAD = 0;
	static const UINT SAVE_HISTORY_MENU_RESTORE = 1;
// 自定义函数
	void InitUI(void);
	void RefreshUI(void);
	void RefreshHistoryList(void);
	BOOL GetSelectedHistoryEntry(CSaveHistoryEntry& out) const;
	BOOL LoadHistoryEntry(const CSaveHistoryEntry& entry);
	BOOL RestoreHistoryEntry(const CSaveHistoryEntry& entry);
	BOOL GatherAllData(void);
    void LoadText();
	BOOL TryLoadD2sFile(const CString& path, CString* pError = nullptr);
	BOOL ReadD2sFile(const CString & path);
	BOOL OpenD2sFileWithBackupFallback(const CString& path);
	BOOL WriteD2sFile(const CString & path);
public:
	afx_msg void OnFileNew();
	afx_msg void OnFileOpen();
	afx_msg void OnFileSave();
	afx_msg void OnFileSaveAs();
	afx_msg void OnCloseFile();
	afx_msg void OnTcnSelchangeTab1(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnPaint();
	afx_msg void OnUpdateLanguage1(CCmdUI *pCmdUI);
	afx_msg void OnUpdateLanguage2(CCmdUI *pCmdUI);
	afx_msg void OnUpdateLanguage3(CCmdUI *pCmdUI);
	afx_msg void OnLanguage1();
	afx_msg void OnLanguage2();
	afx_msg void OnLanguage3();
	afx_msg void OnDblclkSaveHistory();
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg void OnSaveHistoryLoad();
	afx_msg void OnSaveHistoryRestore();
};

#ifndef _DEBUG  // Diablo Edit2View.cpp 中的调试版本
inline CDiabloEdit2Doc* CDiabloEdit2View::GetDocument() const
   { return reinterpret_cast<CDiabloEdit2Doc*>(m_pDocument); }
#endif

