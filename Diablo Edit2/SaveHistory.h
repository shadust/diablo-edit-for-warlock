#pragma once

#include <vector>

struct CSaveHistoryEntry {
	CString label;
	CString path;
	FILETIME modified = {};
	BOOL isCurrent = FALSE;
};

namespace SaveHistory {
	// Backup suffix: YYYYMMDDHHmmss (same-second saves replace the previous backup).
	BOOL BackupBeforeSave(const CString& savePath);
	// Map *.d2s.YYYYMMDDHHMMSS back to the base *.d2s path.
	CString ResolveBaseSavePath(const CString& savePath);
	void CollectEntries(const CString& savePath, std::vector<CSaveHistoryEntry>& out);
	CString FormatFileTime(const FILETIME& ft);
}
