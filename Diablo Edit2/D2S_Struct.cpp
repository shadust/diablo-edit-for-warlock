#include "StdAfx.h"

#include <iterator>

#include "Diablo Edit2.h"
#include "D2S_Struct.h"

using namespace std;

static void ThrowSaveError(const CString& msg) {
	throw CString(msg);
}

//d2s文件的CRC算法
static DWORD ComputCRC(const BYTE* source, DWORD len, DWORD init) {
	ASSERT(source && len);
	for (UINT i = 0, add; i < len; ++i, init = (init << 1) + add)
		add = (init & 0x80000000 ? 1 : 0) + source[i];
	return init;
}

//检验数据的CRC，会修改数据内容
static BOOL ValidateCrc(std::vector<BYTE>& data, DWORD dwCrc, DWORD dwOff) {
	ASSERT(dwOff + 4 <= data.size());
	*reinterpret_cast<DWORD*>(&data[dwOff]) = 0;
	return (dwCrc == ::ComputCRC(&data[0], data.size(), 0));
}

//struct CQuestInfoData

void CQuestInfoData::ReadData(CInBitsStream& bs) {
	bs >> wIntroduced1 >> wActI >> wTraval1
		>> wIntroduced2 >> wActII >> wTraval2
		>> wIntroduced3 >> wActIII >> wTraval3
		>> wIntroduced4 >> wActIV >> wTraval4
		>> unknown1 >> wIntroduced5 >> unknown2
		>> wActV >> bResetStats >> unknown3
		>> unknown4;
}

void CQuestInfoData::WriteData(COutBitsStream& bs) const {
	bs << wIntroduced1 << wActI << wTraval1
		<< wIntroduced2 << wActII << wTraval2
		<< wIntroduced3 << wActIII << wTraval3
		<< wIntroduced4 << wActIV << wTraval4
		<< unknown1 << wIntroduced5 << unknown2
		<< wActV << bResetStats << unknown3
		<< unknown4;
}

//struct CQuestInfo

void CQuestInfo::ReadData(CInBitsStream& bs) {
	bs >> dwMajic >> dwActs >> wSize;
	if (dwMajic != 0x216F6F57 || wSize != 0x12A)
		ThrowSaveError(::theApp.MsgBoxInfo(13));
	for (auto& p : QIData)
		p.ReadData(bs);
}

void CQuestInfo::WriteData(COutBitsStream& bs) const {
	bs << DWORD(0x216F6F57) << dwActs << WORD(0x12A);
	for (const auto& p : QIData)
		p.WriteData(bs);
}

//struct CWaypointData

void CWaypointData::ReadData(CInBitsStream& bs) {
	bs >> unkown >> Waypoints >> unkown2;
}

void CWaypointData::WriteData(COutBitsStream& bs) const {
	bs << unkown << Waypoints << unkown2;
}

//struct CWaypoints

void CWaypoints::ReadData(CInBitsStream& bs) {
	bs >> wMajic >> unkown >> wSize;
	if (wMajic != 0x5357 || wSize != 0x50)
		ThrowSaveError(::theApp.MsgBoxInfo(14));
	for (auto& p : wp)
		p.ReadData(bs);
}

void CWaypoints::WriteData(COutBitsStream& bs) const {
	bs << WORD(0x5357) << unkown << WORD(0x50);
	for (const auto& p : wp)
		p.WriteData(bs);
}

//CPlayerStats

static const DWORD PLAYER_STATS_BITS_COUNT[CPlayerStats::ARRAY_SIZE] = {
	10,10,10,10,10,8,
	21,21,21,21,21,21,
	7,32,25,25
};

void CPlayerStats::ReadData(CInBitsStream& bs) {
	bs >> wMajic;
	if (wMajic != 0x6667)
		ThrowSaveError(::theApp.MsgBoxInfo(15));
	::ZeroMemory(m_adwValue, sizeof(m_adwValue));
	for (bs >> bits(iEnd, 9); bs.Good() && iEnd < size(m_adwValue); bs >> bits(iEnd, 9))
		bs >> bits(m_adwValue[iEnd], PLAYER_STATS_BITS_COUNT[iEnd]);
	bs.AlignByte();
}

void CPlayerStats::WriteData(COutBitsStream& bs) const {
	bs << WORD(0x6667);
	for (UINT i = 0; bs.Good() && i < size(m_adwValue); ++i)
		if (m_adwValue[i])
			bs << bits(WORD(i), 9) << bits(m_adwValue[i], PLAYER_STATS_BITS_COUNT[i]);
	bs << bits<WORD>(0x1FF, 9);
	bs.AlignByte();
}

//struct CCharSkills

void CCharSkills::ReadData(CInBitsStream& bs) {
	bs >> wMagic;
	if (wMagic != 0x6669)
		ThrowSaveError(::theApp.MsgBoxInfo(16));
	bs >> bSkillLevel;
}

void CCharSkills::WriteData(COutBitsStream& bs) const {
	bs << WORD(0x6669) << bSkillLevel;
}

//struct CCorpseData

void CCorpseData::ReadData(CInBitsStream& bs, DWORD version) {
	bs >> unknown;
	stItems.ReadData(bs, version);
}

void CCorpseData::WriteData(COutBitsStream& bs, DWORD version) const {
	bs << unknown;
	stItems.WriteData(bs, version);
}

//struct CCorpse

void CCorpse::ReadData(CInBitsStream& bs, DWORD version) {
	const DWORD off = bs.BytePos();
	bs >> wMagic >> wCount;
	if (wMagic != 0x4D4A || wCount > 1)
		ThrowSaveError(CSFormat(_T("%s (offset %u, magic 0x%04X, count %u)"),
			::theApp.MsgBoxInfo(19), off, wMagic, wCount));
	if (wCount)
		pCorpseData.ensure().ReadData(bs, version);
}

void CCorpse::WriteData(COutBitsStream& bs, DWORD version) const {
	bs << WORD(0x4D4A);
	if (pCorpseData.exist()) {
		bs << WORD(1);
		pCorpseData->WriteData(bs, version);
	}
	else
		bs << WORD(0);
}

//struct CMercenary

void CMercenary::ReadData(CInBitsStream& bs, BOOL hasMercenary, DWORD version) {
	bs >> wMagic;
	if (wMagic != 0x666A)
		ThrowSaveError(::theApp.MsgBoxInfo(20));
	WORD nextMagic = 0;
	if (hasMercenary || (IsD2R(version) && bs.IsByteAligned() && bs.PeekWord(nextMagic) && nextMagic == 0x4D4A))
		stItems.ensure().ReadData(bs, version);
}

void CMercenary::WriteData(COutBitsStream& bs, BOOL hasMercenary, DWORD version) const {
	bs << WORD(0x666A);
	if (hasMercenary || stItems.exist()) {
		if (stItems.exist())
			stItems->WriteData(bs, version);
		else
			bs << WORD(0x4D4A) << WORD(0);
	}
}

//struct CGolem

void CGolem::ReadData(CInBitsStream& bs, DWORD version) {
	bs >> wMagic >> bHasGolem;
	if (wMagic != 0x666B)
		ThrowSaveError(::theApp.MsgBoxInfo(21));
	if (bHasGolem)
		pItem.ensure().ReadData(bs, version);
}

void CGolem::WriteData(COutBitsStream& bs, DWORD version) const {
	bs << WORD(0x666B) << bHasGolem;
	if (bHasGolem)
		pItem->WriteData(bs, version);
}

//struct CDemonSection

void CDemonSection::Reset() {
	bPresent = FALSE;
	bHasBridge = FALSE;
	wMagic = 0;
	wFollowerCount = 0;
	vPayload.clear();
}

void CDemonSection::ReadData(CInBitsStream& bs) {
	Reset();
	bs.AlignByte();
	WORD peek = 0;
	if (!bs.IsByteAligned() || !bs.PeekWord(peek))
		return;
	if (peek == 0x0001) {
		WORD lfMagic = 0;
		if (bs.PeekWord(lfMagic, sizeof(WORD)) && lfMagic == 0x666C) {
			bs >> peek;
			bHasBridge = TRUE;
		}
	}
	if (!bs.PeekWord(peek) || peek != 0x666C)
		return;
	bPresent = TRUE;
	bs >> wMagic >> wFollowerCount;
	if (wMagic != 0x666C)
		ThrowSaveError(::theApp.MsgBoxInfo(11));
	const DWORD payloadSize = wFollowerCount * FOLLOWER_PAYLOAD_SIZE;
	if (payloadSize > 0) {
		vPayload.resize(payloadSize);
		BYTE payload[FOLLOWER_PAYLOAD_SIZE];
		for (WORD i = 0; i < wFollowerCount; ++i) {
			bs >> payload;
			::CopyMemory(&vPayload[i * FOLLOWER_PAYLOAD_SIZE], payload, FOLLOWER_PAYLOAD_SIZE);
		}
	}
}

void CDemonSection::WriteData(COutBitsStream& bs) const {
	if (!bPresent)
		return;
	bs.AlignByte();
	if (bHasBridge)
		bs << WORD(0x0001);
	bs << WORD(0x666C) << wFollowerCount;
	if (wFollowerCount > 0) {
		BYTE payload[FOLLOWER_PAYLOAD_SIZE];
		for (WORD i = 0; i < wFollowerCount; ++i) {
			::CopyMemory(payload, &vPayload[i * FOLLOWER_PAYLOAD_SIZE], FOLLOWER_PAYLOAD_SIZE);
			bs << payload;
		}
	}
}

//CD2S_Struct

void CD2S_Struct::SyncLegacyFromV104() {
	dwWeaponSet = *reinterpret_cast<DWORD*>(&charSectionV104[0]);
	dwCharFlags = *reinterpret_cast<DWORD*>(&charSectionV104[4]);
	charType = (BYTE)(dwCharFlags & 0xFF);
	charClass = charSectionV104[8];
	charTitle = charSectionV104[9];
	charLevel = charSectionV104[0x0B];
	unkown3 = *reinterpret_cast<DWORD*>(&charSectionV104[0x0C]);
	dwTime = *reinterpret_cast<DWORD*>(&charSectionV104[0x10]);
	unkown4 = *reinterpret_cast<DWORD*>(&charSectionV104[0x14]);
	::CopyMemory(dwSkillKey, &charSectionV104[0x18], sizeof dwSkillKey);
	::CopyMemory(&dwLeftSkill1, &charSectionV104[0x58], sizeof dwLeftSkill1);
	::CopyMemory(&dwRightSkill1, &charSectionV104[0x5C], sizeof dwRightSkill1);
	::CopyMemory(&dwLeftSkill2, &charSectionV104[0x60], sizeof dwLeftSkill2);
	::CopyMemory(&dwRightSkill2, &charSectionV104[0x64], sizeof dwRightSkill2);
	::CopyMemory(outfit, &charSectionV104[0x68], sizeof outfit);
	::CopyMemory(colors, &charSectionV104[0x78], sizeof colors);
	::CopyMemory(Town, &charSectionV104[0x88], sizeof Town);
	dwMapSeed = *reinterpret_cast<DWORD*>(&charSectionV104[0x8B]);
	const DWORD mercFlags = *reinterpret_cast<DWORD*>(&charSectionV104[0x8F]);
	bMercDead = (mercFlags & 0x00010000) != 0;
	dwMercControl = *reinterpret_cast<DWORD*>(&charSectionV104[0x93]);
	wMercStatus = *reinterpret_cast<WORD*>(&charSectionV104[0x97]);
	wMercType = *reinterpret_cast<WORD*>(&charSectionV104[0x99]);
	dwMercExp = *reinterpret_cast<DWORD*>(&charSectionV104[0x9B]);
	if (IsD2R(dwVersion) && (dwCharFlags & 0x20) == 0) {
		dwCharFlags |= 0x20;
		charType = (BYTE)(dwCharFlags & 0xFF);
	}
}

void CD2S_Struct::SyncLegacyToV104() {
	*reinterpret_cast<DWORD*>(&charSectionV104[0]) = dwWeaponSet;
	*reinterpret_cast<DWORD*>(&charSectionV104[4]) = dwCharFlags;
	charSectionV104[8] = charClass;
	charSectionV104[9] = charTitle;
	charSectionV104[0x0B] = charLevel;
	*reinterpret_cast<DWORD*>(&charSectionV104[0x0C]) = unkown3;
	*reinterpret_cast<DWORD*>(&charSectionV104[0x10]) = dwTime;
	*reinterpret_cast<DWORD*>(&charSectionV104[0x14]) = unkown4;
	::CopyMemory(&charSectionV104[0x18], dwSkillKey, sizeof dwSkillKey);
	::CopyMemory(&charSectionV104[0x58], &dwLeftSkill1, sizeof dwLeftSkill1);
	::CopyMemory(&charSectionV104[0x5C], &dwRightSkill1, sizeof dwRightSkill1);
	::CopyMemory(&charSectionV104[0x60], &dwLeftSkill2, sizeof dwLeftSkill2);
	::CopyMemory(&charSectionV104[0x64], &dwRightSkill2, sizeof dwRightSkill2);
	::CopyMemory(&charSectionV104[0x68], outfit, sizeof outfit);
	::CopyMemory(&charSectionV104[0x78], colors, sizeof colors);
	::CopyMemory(&charSectionV104[0x88], Town, sizeof Town);
	*reinterpret_cast<DWORD*>(&charSectionV104[0x8B]) = dwMapSeed;
	DWORD mercFlags = *reinterpret_cast<DWORD*>(&charSectionV104[0x8F]);
	mercFlags = bMercDead ? (mercFlags | 0x00010000) : (mercFlags & ~0x00010000u);
	*reinterpret_cast<DWORD*>(&charSectionV104[0x8F]) = mercFlags;
	*reinterpret_cast<DWORD*>(&charSectionV104[0x93]) = dwMercControl;
	*reinterpret_cast<WORD*>(&charSectionV104[0x97]) = wMercStatus;
	*reinterpret_cast<WORD*>(&charSectionV104[0x99]) = wMercType;
	*reinterpret_cast<DWORD*>(&charSectionV104[0x9B]) = dwMercExp;
}

BOOL CD2S_Struct::ReadFile(const CString& path, CString* pError)
{
	try {
		CInBitsStream bs;
		bs.ReadFile(CFile(path, CFile::modeRead));
		ReadData(bs);
		return TRUE;
	} catch (const CString& msg) {
		if (pError)
			*pError = msg;
		return FALSE;
	}
}

void CD2S_Struct::WriteFile(const CString& path) const {
	COutBitsStream bs;
	if (!WriteData(bs))
		return;
	bs.WriteFile(CFile(path, CFile::modeCreate | CFile::modeWrite));
}

void CD2S_Struct::Reset() {
	::ZeroMemory(charSectionV104, sizeof charSectionV104);
	dwCharFlags = 0;
	QuestInfo.Reset();
	Waypoints.Reset();
	PlayerStats.Reset();
	Skills.Reset();
	ItemList.Reset();
	stCorpse.Reset();
	stMercenary.Reset();
	stGolem.Reset();
	stDemon.Reset();
}

void CD2S_Struct::ReadData(CInBitsStream& bs) {
	Reset();
	//得到人物信息
	bs >> dwMajic;
	if (dwMajic != 0xAA55AA55)
		ThrowSaveError(::theApp.MsgBoxInfo(11));
	bs >> dwVersion >> dwSize;
	if (bs.DataSize() != dwSize)
		ThrowSaveError(::theApp.MsgBoxInfo(12));
	const DWORD offCrc = bs.BytePos();
	bs >> dwCRC;
	if (!::ValidateCrc(bs.Data(), dwCRC, offCrc))	//校验CRC，会修改bs数据内容
		ThrowSaveError(::theApp.MsgBoxInfo(11));
	if (IsVersion104AndAbove(dwVersion)) {
		bs >> charSectionV104;
		SyncLegacyFromV104();
	}
	else {
		bs >> dwWeaponSet
			>> Name
			>> charType
			>> charTitle
			>> unkown1
			>> charClass
			>> unkown2
			>> charLevel
			>> unkown3
			>> dwTime
			>> unkown4
			>> dwSkillKey
			>> dwLeftSkill1
			>> dwRightSkill1
			>> dwLeftSkill2
			>> dwRightSkill2
			>> outfit
			>> colors
			>> Town
			>> dwMapSeed
			>> unkown5
			>> bMercDead
			>> unkown6
			>> dwMercControl
			>> wMercName
			>> wMercType
			>> dwMercExp
			>> unkown7
			>> NamePTR
			>> unkown8;
	}
	QuestInfo.ReadData(bs);
	Waypoints.ReadData(bs);
	bs >> NPC;
	PlayerStats.ReadData(bs);
	Skills.ReadData(bs);
	ItemList.ReadData(bs, dwVersion);
	stCorpse.ReadData(bs, dwVersion);
	if (isExpansion() || IsVersion103AndAbove(dwVersion)) {
		stMercenary.ReadData(bs, HasMercenary(), dwVersion);
		stGolem.ReadData(bs, dwVersion);
		if (IsVersion103AndAbove(dwVersion))
			stDemon.ReadData(bs);
	}
	bs.AlignByte();
	if (!bs.Good() || bs.DataSize() != bs.BytePos())
		ThrowSaveError(::theApp.MsgBoxInfo(11));
}

BOOL CD2S_Struct::WriteData(COutBitsStream& bs) const {
	// Character data
	bs << DWORD(0xAA55AA55)	//dwMajic
		<< dwVersion;
	const DWORD offSize = bs.BytePos();
	bs << DWORD(0);			//data size
	const DWORD offCrc = bs.BytePos();
	bs << DWORD(0)			//CRC
		;
	if (IsVersion104AndAbove(dwVersion)) {
		const_cast<CD2S_Struct*>(this)->SyncLegacyToV104();
		bs << charSectionV104;
	}
	else {
		bs << dwWeaponSet
			<< Name
			<< charType
			<< charTitle
			<< unkown1
			<< charClass
			<< unkown2
			<< charLevel
			<< unkown3
			<< dwTime
			<< unkown4
			<< dwSkillKey
			<< dwLeftSkill1
			<< dwRightSkill1
			<< dwLeftSkill2
			<< dwRightSkill2
			<< outfit
			<< colors
			<< Town
			<< dwMapSeed
			<< unkown5
			<< bMercDead
			<< unkown6
			<< dwMercControl
			<< wMercName
			<< wMercType
			<< dwMercExp
			<< unkown7
			<< NamePTR
			<< unkown8;
	}
	QuestInfo.WriteData(bs);
	Waypoints.WriteData(bs);
	bs << NPC;
	PlayerStats.WriteData(bs);
	Skills.WriteData(bs);
	ItemList.WriteData(bs, dwVersion);
	stCorpse.WriteData(bs, dwVersion);
	if (isExpansion() || IsVersion103AndAbove(dwVersion)) {
		stMercenary.WriteData(bs, HasMercenary(), dwVersion);
		stGolem.WriteData(bs, dwVersion);
		if (IsVersion103AndAbove(dwVersion))
			stDemon.WriteData(bs);
	}
	bs.AlignByte();
	//Data size
	bs << offset_value(offSize, bs.BytePos());
	//CRC
	auto& data = bs.Data();
	const DWORD dwCrc = ::ComputCRC(&data[0], data.size(), 0);
	bs << offset_value(offCrc, dwCrc);
	return bs.Good();
}

void CD2S_Struct::name(const CString& name) {
	CStringA utf8 = EncodeCharName(name);
	if (IsVersion104AndAbove(dwVersion)) {
		::ZeroMemory(&charSectionV104[V104_PREVIEW_NAME_OFFSET], 96);
		::CopyMemory(&charSectionV104[V104_PREVIEW_NAME_OFFSET], utf8, min(utf8.GetLength(), 95));
		return;
	}
	const BOOL isPtr24 = IsPtr24AndAbove(dwVersion);
	// Copy data
	BYTE* dest = isPtr24 ? NamePTR : Name;
	int destLen = isPtr24 ? sizeof NamePTR : sizeof Name;
	::ZeroMemory(dest, destLen);
	::CopyMemory(dest, utf8, min(utf8.GetLength(), destLen));
}
