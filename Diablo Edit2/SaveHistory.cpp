#include "stdafx.h"
#include "SaveHistory.h"
#include <algorithm>

namespace {

BOOL IsDigitSuffix(LPCTSTR suffix) {
	if (!suffix || !*suffix)
		return FALSE;
	const int len = (int)_tcslen(suffix);
	if (len != 12 && len != 14)
		return FALSE;
	for (int i = 0; i < len; ++i) {
		if (!_istdigit(suffix[i]))
			return FALSE;
	}
	return TRUE;
}

BOOL ParseSuffixToFileTime(LPCTSTR suffix, FILETIME& ft) {
	if (!IsDigitSuffix(suffix))
		return FALSE;
	SYSTEMTIME stLocal = {};
	stLocal.wYear = (WORD)_ttoi(CString(suffix, 4));
	stLocal.wMonth = (WORD)_ttoi(CString(suffix + 4, 2));
	stLocal.wDay = (WORD)_ttoi(CString(suffix + 6, 2));
	stLocal.wHour = (WORD)_ttoi(CString(suffix + 8, 2));
	stLocal.wMinute = (WORD)_ttoi(CString(suffix + 10, 2));
	if (_tcslen(suffix) >= 14)
		stLocal.wSecond = (WORD)_ttoi(CString(suffix + 12, 2));
	SYSTEMTIME stUtc = {};
	if (!TzSpecificLocalTimeToSystemTime(NULL, &stLocal, &stUtc))
		return FALSE;
	return SystemTimeToFileTime(&stUtc, &ft);
}

CString FormatSuffixStamp(LPCTSTR suffix) {
	if (!IsDigitSuffix(suffix))
		return CString();
	CString text;
	if (_tcslen(suffix) >= 14) {
		text.Format(_T("%04u-%02u-%02u %02u:%02u:%02u"),
			(UINT)_ttoi(CString(suffix, 4)),
			(UINT)_ttoi(CString(suffix + 4, 2)),
			(UINT)_ttoi(CString(suffix + 6, 2)),
			(UINT)_ttoi(CString(suffix + 8, 2)),
			(UINT)_ttoi(CString(suffix + 10, 2)),
			(UINT)_ttoi(CString(suffix + 12, 2)));
	} else {
		text.Format(_T("%04u-%02u-%02u %02u:%02u:00"),
			(UINT)_ttoi(CString(suffix, 4)),
			(UINT)_ttoi(CString(suffix + 4, 2)),
			(UINT)_ttoi(CString(suffix + 6, 2)),
			(UINT)_ttoi(CString(suffix + 8, 2)),
			(UINT)_ttoi(CString(suffix + 10, 2)));
	}
	return text;
}

int CompareSuffixDesc(LPCTSTR a, LPCTSTR b) {
	return _tcscmp(a, b);
}

} // namespace

CString SaveHistory::FormatFileTime(const FILETIME& ft) {
	if (ft.dwLowDateTime == 0 && ft.dwHighDateTime == 0)
		return CString();
	const CTime time(ft);
	return time.Format(_T("%Y-%m-%d %H:%M:%S"));
}

CString SaveHistory::ResolveBaseSavePath(const CString& savePath) {
	if (savePath.IsEmpty())
		return savePath;
	const int slash = savePath.ReverseFind(_T('\\'));
	const CString fileName = slash >= 0 ? savePath.Mid(slash + 1) : savePath;
	const int dot = fileName.ReverseFind(_T('.'));
	if (dot <= 0)
		return savePath;
	const CString suffix = fileName.Mid(dot + 1);
	if (!IsDigitSuffix(suffix))
		return savePath;
	const CString beforeSuffix = fileName.Left(dot);
	const int prevDot = beforeSuffix.ReverseFind(_T('.'));
	if (prevDot < 0)
		return savePath;
	if (beforeSuffix.Mid(prevDot + 1).CompareNoCase(_T("d2s")) != 0)
		return savePath;
	const CString baseName = beforeSuffix;
	return slash >= 0 ? savePath.Left(slash + 1) + baseName : baseName;
}

BOOL SaveHistory::BackupBeforeSave(const CString& savePath) {
	if (savePath.IsEmpty())
		return TRUE;
	DWORD attr = GetFileAttributes(savePath);
	if (attr == INVALID_FILE_ATTRIBUTES)
		return TRUE;

	const CTime now = CTime::GetCurrentTime();
	CString stamp;
	stamp.Format(_T("%04d%02d%02d%02d%02d%02d"),
		now.GetYear(), now.GetMonth(), now.GetDay(),
		now.GetHour(), now.GetMinute(), now.GetSecond());

	const CString backupPath = savePath + _T(".") + stamp;
	if (GetFileAttributes(backupPath) != INVALID_FILE_ATTRIBUTES) {
		if (!DeleteFile(backupPath))
			return FALSE;
	}
	return CopyFile(savePath, backupPath, FALSE);
}

void SaveHistory::CollectEntries(const CString& savePath, std::vector<CSaveHistoryEntry>& out) {
	out.clear();
	if (savePath.IsEmpty())
		return;

	CSaveHistoryEntry current;
	current.path = savePath;
	current.isCurrent = TRUE;
	WIN32_FILE_ATTRIBUTE_DATA info = {};
	if (GetFileAttributesEx(savePath, GetFileExInfoStandard, &info)) {
		current.modified = info.ftLastWriteTime;
		current.label = FormatFileTime(info.ftLastWriteTime);
	} else {
		current.label.Empty();
	}
	out.push_back(current);

	const int slash = savePath.ReverseFind(_T('\\'));
	const CString dir = slash >= 0 ? savePath.Left(slash + 1) : CString();
	const CString fileName = slash >= 0 ? savePath.Mid(slash + 1) : savePath;
	const CString prefix = fileName + _T(".");
	const CString pattern = dir + fileName + _T(".*");

	std::vector<CSaveHistoryEntry> backups;
	CFileFind finder;
	for (BOOL ok = finder.FindFile(pattern); ok; ok = finder.FindNextFile()) {
		if (finder.IsDots() || finder.IsDirectory())
			continue;
		const CString foundName = finder.GetFileName();
		if (foundName.GetLength() <= prefix.GetLength())
			continue;
		if (foundName.Left(prefix.GetLength()).CompareNoCase(prefix) != 0)
			continue;
		const CString suffix = foundName.Mid(prefix.GetLength());
		if (!IsDigitSuffix(suffix))
			continue;

		CSaveHistoryEntry entry;
		entry.path = finder.GetFilePath();
		entry.isCurrent = FALSE;
		ParseSuffixToFileTime(suffix, entry.modified);
		entry.label = FormatSuffixStamp(suffix);
		backups.push_back(entry);
	}
	finder.Close();

	std::sort(backups.begin(), backups.end(), [](const CSaveHistoryEntry& a, const CSaveHistoryEntry& b) {
		const int slashA = a.path.ReverseFind(_T('\\'));
		const int slashB = b.path.ReverseFind(_T('\\'));
		const CString suffixA = slashA >= 0 ? a.path.Mid(slashA + 1) : a.path;
		const CString suffixB = slashB >= 0 ? b.path.Mid(slashB + 1) : b.path;
		const int dotA = suffixA.ReverseFind(_T('.'));
		const int dotB = suffixB.ReverseFind(_T('.'));
		return CompareSuffixDesc(
			dotA >= 0 ? (LPCTSTR)suffixA + dotA + 1 : (LPCTSTR)suffixA,
			dotB >= 0 ? (LPCTSTR)suffixB + dotB + 1 : (LPCTSTR)suffixB) > 0;
	});

	for (const auto& entry : backups)
		out.push_back(entry);
}
