#include "StdAfx.h"
#include "PythonGuild.h"
#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
#	include "PythonPlayer.h"
#endif
#include "AbstractPlayer.h"
#include "MarkManager.h"

std::map<DWORD, DWORD> g_GuildSkillSlotToIndexMap;

void CPythonGuild::EnableGuild()
{
	m_bGuildEnable = TRUE;
}

void CPythonGuild::SetGuildMoney(DWORD dwMoney)
{
	m_GuildInfo.dwGuildMoney = dwMoney;
}

void CPythonGuild::SetGuildEXP(BYTE byLevel, DWORD dwEXP)
{
	m_GuildInfo.dwGuildLevel = byLevel;
	m_GuildInfo.dwCurrentExperience = dwEXP;
}

void CPythonGuild::SetGradeData(BYTE byGradeNumber, TGuildGradeData& rGuildGradeData)
{
	m_GradeDataMap[byGradeNumber] = rGuildGradeData;
}

void CPythonGuild::SetGradeName(BYTE byGradeNumber, const char* c_szName)
{
	if (!__IsGradeData(byGradeNumber))
		return;

	TGradeDataMap::iterator it = m_GradeDataMap.find(byGradeNumber);
	if (it != m_GradeDataMap.end())
		it->second.strName = c_szName;
}

void CPythonGuild::SetGradeAuthority(BYTE byGradeNumber, BYTE byAuthority)
{
	if (!__IsGradeData(byGradeNumber))
		return;

	TGradeDataMap::iterator it = m_GradeDataMap.find(byGradeNumber);
	if (it != m_GradeDataMap.end())
		it->second.byAuthorityFlag = byAuthority;
}

void CPythonGuild::ClearComment()
{
	m_GuildBoardCommentVector.clear();
}

void CPythonGuild::RegisterComment(DWORD dwCommentID, const char* c_szName, const char* c_szComment)
{
	if (0 == strlen(c_szComment))
		return;

	TGuildBoardCommentData CommentData;
	CommentData.dwCommentID = dwCommentID;
	CommentData.strName = c_szName;
	CommentData.strComment = c_szComment;

	m_GuildBoardCommentVector.push_back(CommentData);
}

void CPythonGuild::RegisterMember(TGuildMemberData& rGuildMemberData)
{
	TGuildMemberData* pGuildMemberData;
	if (GetMemberDataPtrByPID(rGuildMemberData.dwPID, &pGuildMemberData))
	{
		pGuildMemberData->byGeneralFlag = rGuildMemberData.byGeneralFlag;
		pGuildMemberData->byGrade = rGuildMemberData.byGrade;
		pGuildMemberData->byLevel = rGuildMemberData.byLevel;
		pGuildMemberData->dwOffer = rGuildMemberData.dwOffer;
#if defined(ENABLE_GUILD_DONATE_ATTENDANCE)
		pGuildMemberData->bAttendance = rGuildMemberData.bAttendance;
		pGuildMemberData->byDonateCount = rGuildMemberData.byDonateCount;
#endif
	}
	else
	{
		m_GuildMemberDataVector.push_back(rGuildMemberData);
	}

	__CalculateLevelAverage();
	__SortMember();
}

struct CPythonGuild_FFindGuildMemberByPID
{
	CPythonGuild_FFindGuildMemberByPID(DWORD dwSearchingPID_) : dwSearchingPID(dwSearchingPID_) {}
	int operator () (CPythonGuild::TGuildMemberData& rGuildMemberData)
	{
		return rGuildMemberData.dwPID == dwSearchingPID;
	}

	DWORD dwSearchingPID;
};

struct CPythonGuild_FFindGuildMemberByName
{
	CPythonGuild_FFindGuildMemberByName(const char* c_szSearchingName) : strSearchingName(c_szSearchingName) {}
	int operator () (CPythonGuild::TGuildMemberData& rGuildMemberData)
	{
		return 0 == strSearchingName.compare(rGuildMemberData.strName.c_str());
	}

	std::string strSearchingName;
};

void CPythonGuild::ChangeGuildMemberGrade(DWORD dwPID, BYTE byGrade)
{
	TGuildMemberData* pGuildMemberData;
	if (!GetMemberDataPtrByPID(dwPID, &pGuildMemberData))
		return;

	pGuildMemberData->byGrade = byGrade;
}

void CPythonGuild::ChangeGuildMemberGeneralFlag(DWORD dwPID, BYTE byFlag)
{
	TGuildMemberData* pGuildMemberData;
	if (!GetMemberDataPtrByPID(dwPID, &pGuildMemberData))
		return;

	pGuildMemberData->byGeneralFlag = byFlag;
}

void CPythonGuild::RemoveMember(DWORD dwPID)
{
	TGuildMemberDataVector::iterator itor;
	itor = std::find_if(m_GuildMemberDataVector.begin(),
		m_GuildMemberDataVector.end(),
		CPythonGuild_FFindGuildMemberByPID(dwPID));

	if (m_GuildMemberDataVector.end() == itor)
		return;

	m_GuildMemberDataVector.erase(itor);
}

void CPythonGuild::RegisterGuildName(DWORD dwID, const char* c_szName)
{
	m_GuildNameMap.insert(make_pair(dwID, std::string(c_szName)));
}

BOOL CPythonGuild::IsMainPlayer(DWORD dwPID)
{
	TGuildMemberData* pGuildMemberData;
	if (!GetMemberDataPtrByPID(dwPID, &pGuildMemberData))
		return FALSE;

	IAbstractPlayer& rPlayer = IAbstractPlayer::GetSingleton();
	return 0 == pGuildMemberData->strName.compare(rPlayer.GetName());
}

BOOL CPythonGuild::IsGuildEnable()
{
	return m_bGuildEnable;
}

CPythonGuild::TGuildInfo& CPythonGuild::GetGuildInfoRef()
{
	return m_GuildInfo;
}

BOOL CPythonGuild::GetGradeDataPtr(DWORD dwGradeNumber, TGuildGradeData** ppData)
{
	TGradeDataMap::iterator itor = m_GradeDataMap.find(dwGradeNumber);
	if (m_GradeDataMap.end() == itor)
		return FALSE;

	*ppData = &(itor->second);

	return TRUE;
}

const CPythonGuild::TGuildBoardCommentDataVector& CPythonGuild::GetGuildBoardCommentVector()
{
	return m_GuildBoardCommentVector;
}

DWORD CPythonGuild::GetMemberCount()
{
	return m_GuildMemberDataVector.size();
}

BOOL CPythonGuild::GetMemberDataPtr(DWORD dwIndex, TGuildMemberData** ppData)
{
	if (dwIndex >= m_GuildMemberDataVector.size())
		return FALSE;

	*ppData = &m_GuildMemberDataVector[dwIndex];

	return TRUE;
}

BOOL CPythonGuild::GetMemberDataPtrByPID(DWORD dwPID, TGuildMemberData** ppData)
{
	TGuildMemberDataVector::iterator itor;
	itor = std::find_if(m_GuildMemberDataVector.begin(),
		m_GuildMemberDataVector.end(),
		CPythonGuild_FFindGuildMemberByPID(dwPID));

	if (m_GuildMemberDataVector.end() == itor)
		return FALSE;

	*ppData = &(*itor);
	return TRUE;
}

BOOL CPythonGuild::GetMemberDataPtrByName(const char* c_szName, TGuildMemberData** ppData)
{
	TGuildMemberDataVector::iterator itor;
	itor = std::find_if(m_GuildMemberDataVector.begin(),
		m_GuildMemberDataVector.end(),
		CPythonGuild_FFindGuildMemberByName(c_szName));

	if (m_GuildMemberDataVector.end() == itor)
		return FALSE;

	*ppData = &(*itor);
	return TRUE;
}

DWORD CPythonGuild::GetGuildMemberLevelSummary()
{
	return m_dwMemberLevelSummary;
}

DWORD CPythonGuild::GetGuildMemberLevelAverage()
{
	return m_dwMemberLevelAverage;
}

DWORD CPythonGuild::GetGuildExperienceSummary()
{
	return m_dwMemberExperienceSummary;
}

CPythonGuild::TGuildSkillData& CPythonGuild::GetGuildSkillDataRef()
{
	return m_GuildSkillData;
}

bool CPythonGuild::GetGuildName(DWORD dwID, std::string* pstrGuildName)
{
	if (m_GuildNameMap.end() == m_GuildNameMap.find(dwID))
		return false;

	*pstrGuildName = m_GuildNameMap[dwID];

	return true;
}

DWORD CPythonGuild::GetGuildID()
{
	return m_GuildInfo.dwGuildID;
}

BOOL CPythonGuild::HasGuildLand()
{
	return m_GuildInfo.bHasLand;
}

void CPythonGuild::StartGuildWar(DWORD dwEnemyGuildID)
{
	int i;

	for (i = 0; i < ENEMY_GUILD_SLOT_MAX_COUNT; ++i)
		if (dwEnemyGuildID == m_adwEnemyGuildID[i])
			return;

	for (i = 0; i < ENEMY_GUILD_SLOT_MAX_COUNT; ++i)
		if (0 == m_adwEnemyGuildID[i])
		{
			m_adwEnemyGuildID[i] = dwEnemyGuildID;
			break;
		}
}

void CPythonGuild::EndGuildWar(DWORD dwEnemyGuildID)
{
	for (int i = 0; i < ENEMY_GUILD_SLOT_MAX_COUNT; ++i)
		if (dwEnemyGuildID == m_adwEnemyGuildID[i])
			m_adwEnemyGuildID[i] = 0;
}

DWORD CPythonGuild::GetEnemyGuildID(DWORD dwIndex)
{
	if (dwIndex >= ENEMY_GUILD_SLOT_MAX_COUNT)
		return 0;

	return m_adwEnemyGuildID[dwIndex];
}

BOOL CPythonGuild::IsDoingGuildWar()
{
	for (int i = 0; i < ENEMY_GUILD_SLOT_MAX_COUNT; ++i)
	{
		if (0 != m_adwEnemyGuildID[i])
		{
			return TRUE;
		}
	}

	return FALSE;
}

#if defined(ENABLE_GUILD_DRAGONLAIR_SYSTEM)
CPythonGuild::SDragonLairRankingData* CPythonGuild::GetDragonLairRanking(BYTE bType, DWORD dwIndex)
{
	if (dwIndex >= GetDragonLairRankingShowCount(bType))
		return nullptr;

	TDragonLairRankingMap::const_iterator it = m_DragonLairRankingMap.find(bType);
	if (it != m_DragonLairRankingMap.end())
		return it->second.at(dwIndex).get();

	return nullptr;
}

CPythonGuild::SDragonLairRankingData* CPythonGuild::GetMyDragonLairRanking(BYTE bType, DWORD& dwIndex)
{
	dwIndex = 0;

	const DWORD dwGuildID = GetGuildID();
	TDragonLairRankingMap::iterator it = m_DragonLairRankingMap.find(bType);
	if (it != m_DragonLairRankingMap.end())
	{
		for (const TDragonLairRankingVector::value_type& rVector : it->second)
		{
			++dwIndex;

			if (rVector->dwGuildID == dwGuildID)
				return rVector.get();
		}
	}
	return nullptr;
}

size_t CPythonGuild::GetDragonLairRankingShowCount(BYTE bType)
{
	TDragonLairRankingMap::const_iterator it = m_DragonLairRankingMap.find(bType);
	if (it != m_DragonLairRankingMap.end())
		return it->second.size();

	return 0;
}

bool CPythonGuild::CheckDragonLairRanking(BYTE bType)
{
	return m_bCheckDragonLairRanking[bType];
}

bool CPythonGuild::IsDragonLairClearGuild(BYTE bType)
{
	const DWORD dwGuildID = GetGuildID();
	TDragonLairRankingMap::iterator it = m_DragonLairRankingMap.find(bType);
	if (it != m_DragonLairRankingMap.end())
	{
		for (const TDragonLairRankingVector::value_type& rVector : it->second)
		{
			if (rVector->dwGuildID == dwGuildID)
			{
				return true;
			}
		}
	}
	return false;
}

void CPythonGuild::ClearDragonLairRanking(BYTE bType)
{
	TDragonLairRankingMap::iterator it = m_DragonLairRankingMap.find(bType);
	if (it != m_DragonLairRankingMap.end())
		it->second.clear();
}

void CPythonGuild::RegisterDragonLairRanking(BYTE bType, DWORD dwGuildID, const char* pszGuildName, BYTE bMemberCount, DWORD dwTime)
{
	m_DragonLairRankingMap[bType].emplace_back(std::make_shared<TDragonLairRankingData>(dwGuildID, pszGuildName, bMemberCount, dwTime));
}
#endif

#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
CPythonGuild::TGuildBaseInfo& CPythonGuild::GetGuildBaseInfoRef()
{
	return m_GuildBaseInfo;
}

CPythonGuild::TGuildBankGoldInfo& CPythonGuild::GetGuildBankGoldInfoRef()
{
	return m_GuildBankGoldInfo;
}

void CPythonGuild::SetGuildWarRecord(const TGuildWarRecordInfo& kTable)
{
	memcpy(&m_GuildWarRecordInfo, &kTable, sizeof(TGuildWarRecordInfo));
}

const CPythonGuild::TGuildWarRecordInfo& CPythonGuild::GetGuildWarRecordInfoRef() const
{
	return m_GuildWarRecordInfo;
}

void CPythonGuild::SetBaseInfoBankGold(const char* c_szLastGoldUseUser, const char* c_szLastBankUseUser)
{
	strncpy(m_GuildBankGoldInfo.szLastGoldUseUser, c_szLastGoldUseUser, sizeof(m_GuildBankGoldInfo.szLastGoldUseUser));
	strncpy(m_GuildBankGoldInfo.szLastBankUseUser, c_szLastBankUseUser, sizeof(m_GuildBankGoldInfo.szLastBankUseUser));
}

const CPythonGuild::TGuildBankGoldInfo& CPythonGuild::GetBaseInfoBankGoldInfoPtr() const
{
	return m_GuildBankGoldInfo;
}

void CPythonGuild::SetGuildLadderRanking(DWORD dwLadderPoint, DWORD dwRanking)
{
	m_dwLadderPoint = dwLadderPoint;
	m_dwRanking = dwRanking;
}

DWORD CPythonGuild::GetGuildLadderPoint() const
{
	return m_dwLadderPoint;
}

DWORD CPythonGuild::GetGuildRanking() const
{
	return m_dwRanking;
}

void CPythonGuild::PushBackGuildObjectVnum(DWORD dwObjectVnum)
{
	m_GuildObjectVnumVector.push_back(dwObjectVnum);
}

DWORD CPythonGuild::GetGuildObjectVnum(DWORD dwIndex) const
{
	return (dwIndex >= m_GuildObjectVnumVector.size()) ? 0 : m_GuildObjectVnumVector.at(dwIndex);
}

void CPythonGuild::ClearGuildObjectList()
{
	m_GuildObjectVnumVector.clear();
}

void CPythonGuild::ClearGuildBuildingData()
{
	m_GuildBuildingDataVector.clear();
}

void CPythonGuild::PushBackGuildBuildingData(const TGuildBuildingData& kData)
{
	m_GuildBuildingDataVector.push_back(kData);
}

bool CPythonGuild::GetGuildBuildingDataPtr(DWORD dwIndex, TGuildBuildingData** ppData)
{
	if (dwIndex >= m_GuildBuildingDataVector.size())
	{
		*ppData = nullptr;
		return false;
	}

	*ppData = &m_GuildBuildingDataVector[dwIndex];
	return true;
}

bool CPythonGuild::GetGuildBuildingDataPtrByVnum(DWORD dwVnum, TGuildBuildingData** ppData)
{
	for (TGuildBuildingData& kData : m_GuildBuildingDataVector)
	{
		if (kData.dwVnum == dwVnum)
		{
			*ppData = &kData;
			return true;
		}
	}
	*ppData = nullptr;
	return false;
}

size_t CPythonGuild::GetGuildBuildingSize() const
{
	return m_GuildBuildingDataVector.size();
}

void CPythonGuild::ClearGuildRanking()
{
	m_GuildRankingList.clear();
	m_dwGuildRankingAllPage = 0;
	m_dwGuildRankingPage = 0;
	m_dwGuildRankingPageCount = 0;
}

void CPythonGuild::AddGuildRanking(const TPacketGuildRanking& t)
{
	m_GuildRankingList.push_back(t);
}

const CPythonGuild::TGuildRankingVector& CPythonGuild::GetRankingList() const
{
	return m_GuildRankingList;
}
#endif

#if defined(ENABLE_GUILD_DONATE_ATTENDANCE)
BYTE CPythonGuild::GetGuildAttendance()
{
	BYTE bCount = 0;
	for (const TGuildMemberData& rGuildMemberData : m_GuildMemberDataVector)
	{
		if (rGuildMemberData.bAttendance)
			++bCount;
	}

	m_bGuildAttendance = bCount;
	return m_bGuildAttendance;
}
#endif

void CPythonGuild::__CalculateLevelAverage()
{
	m_dwMemberLevelSummary = 0;
	m_dwMemberLevelAverage = 0;
	m_dwMemberExperienceSummary = 0;

	if (m_GuildMemberDataVector.empty())
		return;

	TGuildMemberDataVector::iterator itor;

	// Sum Level & Experience
	itor = m_GuildMemberDataVector.begin();
	for (; itor != m_GuildMemberDataVector.end(); ++itor)
	{
		TGuildMemberData& rGuildMemberData = *itor;
		m_dwMemberLevelSummary += rGuildMemberData.byLevel;
		m_dwMemberExperienceSummary += rGuildMemberData.dwOffer;
	}

	assert(!m_GuildMemberDataVector.empty());
	m_dwMemberLevelAverage = m_dwMemberLevelSummary / m_GuildMemberDataVector.size();
}

struct CPythonGuild_SLessMemberGrade
{
	bool operator() (CPythonGuild::TGuildMemberData& rleft, CPythonGuild::TGuildMemberData& rright)
	{
		if (rleft.byGrade < rright.byGrade)
			return true;

		return false;
	}
};

void CPythonGuild::__SortMember()
{
	std::sort(m_GuildMemberDataVector.begin(), m_GuildMemberDataVector.end(), CPythonGuild_SLessMemberGrade());
}

BOOL CPythonGuild::__IsGradeData(BYTE byGradeNumber)
{
	return m_GradeDataMap.end() != m_GradeDataMap.find(byGradeNumber);
}

void CPythonGuild::__Initialize()
{
	ZeroMemory(&m_GuildInfo, sizeof(m_GuildInfo));
	ZeroMemory(&m_GuildSkillData, sizeof(m_GuildSkillData));
	ZeroMemory(&m_adwEnemyGuildID, ENEMY_GUILD_SLOT_MAX_COUNT * sizeof(DWORD));
	m_GradeDataMap.clear();
	m_GuildMemberDataVector.clear();
	m_dwMemberLevelSummary = 0;
	m_dwMemberLevelAverage = 0;
	m_bGuildEnable = FALSE;
	m_GuildNameMap.clear();
#if defined(ENABLE_GUILD_DRAGONLAIR_SYSTEM)
	m_DragonLairRankingMap.clear();
	ZeroMemory(&m_bCheckDragonLairRanking, sizeof(m_bCheckDragonLairRanking));
#endif
#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
	ZeroMemory(&m_GuildBaseInfo, sizeof(m_GuildBaseInfo));
	ZeroMemory(&m_GuildBankGoldInfo, sizeof(m_GuildBankGoldInfo));
	ZeroMemory(&m_GuildWarRecordInfo, sizeof(m_GuildWarRecordInfo));
	m_GuildObjectVnumVector.clear();
	m_GuildBuildingDataVector.clear();
	m_dwLadderPoint = 0;
	m_dwRanking = 0;
	m_GuildRankingList.clear();
	m_dwGuildRankingAllPage = 0;
	m_dwGuildRankingPage = 0;
	m_dwGuildRankingPageCount = 0;
#endif
#if defined(ENABLE_GUILD_DONATE_ATTENDANCE)
	m_bGuildAttendance = 0;
	m_bGuildDonateCount = 0;
#endif
}

void CPythonGuild::Destroy()
{
	__Initialize();
}

CPythonGuild::CPythonGuild()
{
	__Initialize();
}

CPythonGuild::~CPythonGuild()
{
}

///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////

PyObject* guildIsGuildEnable(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("i", CPythonGuild::Instance().IsGuildEnable());
}

PyObject* guildGetGuildID(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("i", CPythonGuild::Instance().GetGuildID());
}

PyObject* guildHasGuildLand(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("i", CPythonGuild::Instance().HasGuildLand());
}

PyObject* guildGetGuildName(PyObject* poSelf, PyObject* poArgs)
{
	int iGuildID;
	if (!PyTuple_GetInteger(poArgs, 0, &iGuildID))
	{
		CPythonGuild::TGuildInfo& rGuildInfo = CPythonGuild::Instance().GetGuildInfoRef();
		return Py_BuildValue("s", rGuildInfo.szGuildName);
	}

	std::string strGuildName;
	if (!CPythonGuild::Instance().GetGuildName(iGuildID, &strGuildName))
		return Py_BuildValue("s", "Noname");

	return Py_BuildValue("s", strGuildName.c_str());
}

PyObject* guildGetGuildMasterName(PyObject* poSelf, PyObject* poArgs)
{
	CPythonGuild::TGuildInfo& rGuildInfo = CPythonGuild::Instance().GetGuildInfoRef();

	CPythonGuild::TGuildMemberData* pData;
	if (!CPythonGuild::Instance().GetMemberDataPtrByPID(rGuildInfo.dwMasterPID, &pData))
		return Py_BuildValue("s", "Noname");

	return Py_BuildValue("s", pData->strName.c_str());
}

PyObject* guildGetEnemyGuildName(PyObject* poSelf, PyObject* poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BuildValue("s", "");

	DWORD dwEnemyGuildID = CPythonGuild::Instance().GetEnemyGuildID(iIndex);

	std::string strEnemyGuildName;
	if (!CPythonGuild::Instance().GetGuildName(dwEnemyGuildID, &strEnemyGuildName))
		return Py_BuildValue("s", "");

	return Py_BuildValue("s", strEnemyGuildName.c_str());
}

PyObject* guildGetGuildMoney(PyObject* poSelf, PyObject* poArgs)
{
	CPythonGuild::TGuildInfo& rGuildInfo = CPythonGuild::Instance().GetGuildInfoRef();
	return Py_BuildValue("i", rGuildInfo.dwGuildMoney);
}

PyObject* guildGetGuildBoardCommentCount(PyObject* poSelf, PyObject* poArgs)
{
	const CPythonGuild::TGuildBoardCommentDataVector& rCommentVector = CPythonGuild::Instance().GetGuildBoardCommentVector();
	return Py_BuildValue("i", rCommentVector.size());
}

PyObject* guildGetGuildBoardCommentData(PyObject* poSelf, PyObject* poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BuildException();

	const CPythonGuild::TGuildBoardCommentDataVector& c_rCommentVector = CPythonGuild::Instance().GetGuildBoardCommentVector();
	if (DWORD(iIndex) >= c_rCommentVector.size())
		return Py_BuildValue("iss", 0, "Noname", "Noname");

	const CPythonGuild::TGuildBoardCommentData& c_rData = c_rCommentVector[iIndex];

	return Py_BuildValue("iss", c_rData.dwCommentID, c_rData.strName.c_str(), c_rData.strComment.c_str());
}

PyObject* guildGetGuildLevel(PyObject* poSelf, PyObject* poArgs)
{
	CPythonGuild::TGuildInfo& rGuildInfo = CPythonGuild::Instance().GetGuildInfoRef();
	return Py_BuildValue("i", rGuildInfo.dwGuildLevel);
}

PyObject* guildGetGuildExperience(PyObject* poSelf, PyObject* poArgs)
{
	CPythonGuild::TGuildInfo& rGuildInfo = CPythonGuild::Instance().GetGuildInfoRef();

#if defined(ENABLE_GUILD_DONATE_ATTENDANCE)
	int GULID_MAX_LEVEL = 40;
#else
	int GULID_MAX_LEVEL = 20;
#endif
	if (rGuildInfo.dwGuildLevel >= GULID_MAX_LEVEL)
		return Py_BuildValue("ii", 0, 0);

	unsigned lastExp = LocaleService_GetLastExp(rGuildInfo.dwGuildLevel);

	return Py_BuildValue("ii", rGuildInfo.dwCurrentExperience, lastExp - rGuildInfo.dwCurrentExperience);
}

PyObject* guildGetGuildMemberCount(PyObject* poSelf, PyObject* poArgs)
{
	CPythonGuild::TGuildInfo& rGuildInfo = CPythonGuild::Instance().GetGuildInfoRef();
	return Py_BuildValue("ii", rGuildInfo.dwCurrentMemberCount, rGuildInfo.dwMaxMemberCount);
}

PyObject* guildGetGuildMemberLevelSummary(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("i", CPythonGuild::Instance().GetGuildMemberLevelSummary());
}

PyObject* guildGetGuildMemberLevelAverage(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("i", CPythonGuild::Instance().GetGuildMemberLevelAverage());
}

PyObject* guildGetGuildExperienceSummary(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("i", CPythonGuild::Instance().GetGuildExperienceSummary());
}

PyObject* guildGetGuildSkillPoint(PyObject* poSelf, PyObject* poArgs)
{
	const CPythonGuild::TGuildSkillData& c_rSkillData = CPythonGuild::Instance().GetGuildSkillDataRef();
	return Py_BuildValue("i", c_rSkillData.bySkillPoint);
}

PyObject* guildGetDragonPowerPoint(PyObject* poSelf, PyObject* poArgs)
{
	const CPythonGuild::TGuildSkillData& c_rSkillData = CPythonGuild::Instance().GetGuildSkillDataRef();
	return Py_BuildValue("ii", c_rSkillData.wGuildPoint, c_rSkillData.wMaxGuildPoint);
}

PyObject* guildGetGuildSkillLevel(PyObject* poSelf, PyObject* poArgs)
{
	assert(FALSE && !"guildGetGuildSkillLevel - 사용하지 않는 함수입니다.");

	int iSkillIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSkillIndex))
		return Py_BuildException();

	const CPythonGuild::TGuildSkillData& c_rSkillData = CPythonGuild::Instance().GetGuildSkillDataRef();
	return Py_BuildValue("i", c_rSkillData.bySkillLevel[iSkillIndex]);
}

PyObject* guildGetSkillLevel(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BuildException();

	std::map<DWORD, DWORD>::iterator itor = g_GuildSkillSlotToIndexMap.find(iSlotIndex);

	if (g_GuildSkillSlotToIndexMap.end() == itor)
		return Py_BuildValue("i", 0);

	DWORD dwSkillIndex = itor->second;
	assert(dwSkillIndex < CPythonGuild::GUILD_SKILL_MAX_NUM);

	const CPythonGuild::TGuildSkillData& c_rSkillData = CPythonGuild::Instance().GetGuildSkillDataRef();
	return Py_BuildValue("i", c_rSkillData.bySkillLevel[dwSkillIndex]);
}

PyObject* guildGetSkillMaxLevelNew(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BuildException();

	std::map<DWORD, DWORD>::iterator itor = g_GuildSkillSlotToIndexMap.find(iSlotIndex);

	if (g_GuildSkillSlotToIndexMap.end() == itor)
		return Py_BuildValue("i", 0);

	DWORD dwSkillIndex = itor->second;
	assert(dwSkillIndex < CPythonGuild::GUILD_SKILL_MAX_NUM);

	const CPythonGuild::TGuildSkillData& c_rSkillData = CPythonGuild::Instance().GetGuildSkillDataRef();
	return Py_BuildValue("i", c_rSkillData.bySkillLevel[dwSkillIndex]);
}

PyObject* guildSetSkillIndex(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BuildException();
	int iSkillIndex;
	if (!PyTuple_GetInteger(poArgs, 1, &iSkillIndex))
		return Py_BuildException();

	g_GuildSkillSlotToIndexMap.insert(std::make_pair(iSlotIndex, iSkillIndex));

	return Py_BuildNone();
}

PyObject* guildGetSkillIndex(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BuildException();

	std::map<DWORD, DWORD>::iterator itor = g_GuildSkillSlotToIndexMap.find(iSlotIndex);

	if (g_GuildSkillSlotToIndexMap.end() == itor)
		return Py_BuildValue("i", 0);

	DWORD dwSkillIndex = itor->second;
	return Py_BuildValue("i", dwSkillIndex);
}

PyObject* guildGetGradeData(PyObject* poSelf, PyObject* poArgs)
{
	int iGradeNumber;
	if (!PyTuple_GetInteger(poArgs, 0, &iGradeNumber))
		return Py_BuildException();

	CPythonGuild::TGuildGradeData* pData;
	if (!CPythonGuild::Instance().GetGradeDataPtr(iGradeNumber, &pData))
		return Py_BuildValue("si", "?", 0);

	return Py_BuildValue("si", pData->strName.c_str(), pData->byAuthorityFlag);
}

PyObject* guildGetGradeName(PyObject* poSelf, PyObject* poArgs)
{
	int iGradeNumber;
	if (!PyTuple_GetInteger(poArgs, 0, &iGradeNumber))
		return Py_BuildException();

	CPythonGuild::TGuildGradeData* pData;
	if (!CPythonGuild::Instance().GetGradeDataPtr(iGradeNumber, &pData))
		return Py_BuildValue("s", "?");

	return Py_BuildValue("s", pData->strName.c_str());
}

PyObject* guildGetMemberCount(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("i", CPythonGuild::Instance().GetMemberCount());
}

PyObject* guildGetMemberData(PyObject* poSelf, PyObject* poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BuildException();

	CPythonGuild::TGuildMemberData* pData;
	if (!CPythonGuild::Instance().GetMemberDataPtr(iIndex, &pData))
		return Py_BuildValue("isiiiii", -1, "", 0, 0, 0, 0, 0);

	return Py_BuildValue("isiiiii", pData->dwPID, pData->strName.c_str(), pData->byGrade, pData->byJob, pData->byLevel, pData->dwOffer, pData->byGeneralFlag);
}

PyObject* guildMemberIndexToPID(PyObject* poSelf, PyObject* poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BuildException();

	CPythonGuild::TGuildMemberData* pData;
	if (!CPythonGuild::Instance().GetMemberDataPtr(iIndex, &pData))
		return Py_BuildValue("i", -1);

	return Py_BuildValue("i", pData->dwPID);
}

PyObject* guildIsMember(PyObject* poSelf, PyObject* poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BuildException();

	CPythonGuild::TGuildMemberData* pData;
	if (CPythonGuild::Instance().GetMemberDataPtr(iIndex, &pData))
		return Py_BuildValue("i", TRUE);

	return Py_BuildValue("i", FALSE);
}

PyObject* guildIsMemberByName(PyObject* poSelf, PyObject* poArgs)
{
	char* szName;
	if (!PyTuple_GetString(poArgs, 0, &szName))
		return Py_BuildException();

	CPythonGuild::TGuildMemberData* pData;
	if (CPythonGuild::Instance().GetMemberDataPtrByName(szName, &pData))
		return Py_BuildValue("i", TRUE);

	return Py_BuildValue("i", FALSE);
}

PyObject* guildMainPlayerHasAuthority(PyObject* poSelf, PyObject* poArgs)
{
	int iAuthority;
	if (!PyTuple_GetInteger(poArgs, 0, &iAuthority))
		return Py_BuildException();

	IAbstractPlayer& rPlayer = IAbstractPlayer::GetSingleton();
	const char* c_szMainPlayerName = rPlayer.GetName();

	CPythonGuild::TGuildMemberData* pMemberData;
	if (!CPythonGuild::Instance().GetMemberDataPtrByName(c_szMainPlayerName, &pMemberData))
		return Py_BuildValue("i", FALSE);

	CPythonGuild::TGuildGradeData* pGradeData;
	if (!CPythonGuild::Instance().GetGradeDataPtr(pMemberData->byGrade, &pGradeData))
		return Py_BuildValue("i", FALSE);

	return Py_BuildValue("i", iAuthority == (pGradeData->byAuthorityFlag & iAuthority));
}

PyObject* guildDestroy(PyObject* poSelf, PyObject* poArgs)
{
	CPythonGuild::Instance().Destroy();
	g_GuildSkillSlotToIndexMap.clear();
	return Py_BuildNone();
}

PyObject* guildGuildIDToMarkID(PyObject* poSelf, PyObject* poArgs)
{
	int guild_id;
	if (!PyTuple_GetInteger(poArgs, 0, &guild_id))
		return Py_BuildException();

	return Py_BuildValue("i", CGuildMarkManager::Instance().GetMarkID(guild_id));
}

PyObject* guildGetMarkImageFilenameByMarkID(PyObject* poSelf, PyObject* poArgs)
{
	int markID;

	if (!PyTuple_GetInteger(poArgs, 0, &markID))
		return Py_BuildException();

	std::string imagePath;
	CGuildMarkManager::Instance().GetMarkImageFilename(markID / CGuildMarkImage::MARK_TOTAL_COUNT, imagePath);
	return Py_BuildValue("s", imagePath.c_str());
}

PyObject* guildGetMarkIndexByMarkID(PyObject* poSelf, PyObject* poArgs)
{
	int markID;

	if (!PyTuple_GetInteger(poArgs, 0, &markID))
		return Py_BuildException();

	return Py_BuildValue("i", markID % CGuildMarkImage::MARK_TOTAL_COUNT);
}

#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
PyObject* guildSetWarType(PyObject* poSelf, PyObject* poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BuildException();

	CPythonPlayer::Instance().SetGuildWarType(iIndex);
	return Py_BuildNone();
}

PyObject* guildGetWarRecord(PyObject* poSelf, PyObject* poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BuildException();

	if (iIndex >= CPythonGuild::GUILD_WAR_TYPE_MAX_NUM)
		return Py_BuildException();

	const CPythonGuild::TGuildWarRecordInfo& rkGuildWarRecordInfo = CPythonGuild::Instance().GetGuildWarRecordInfoRef();

	DWORD dwWin = rkGuildWarRecordInfo.dwWin[iIndex];
	DWORD dwDraw = rkGuildWarRecordInfo.dwDraw[iIndex];
	DWORD dwLoss = rkGuildWarRecordInfo.dwLoss[iIndex];
	DWORD dwAll = dwWin + dwDraw + dwLoss;

	return Py_BuildValue("iiii", dwWin, dwLoss, dwDraw, dwAll);
}

PyObject* guildGetGuildLadderRanking(PyObject* poSelf, PyObject* poArgs)
{
	CPythonGuild& rkGuild = CPythonGuild::Instance();
	return Py_BuildValue("ii", rkGuild.GetGuildLadderPoint(), rkGuild.GetGuildRanking());
}

PyObject* guildGetBaseInfoBankGold(PyObject* poSelf, PyObject* poArgs)
{
	const CPythonGuild::TGuildInfo& c_rGuildInfo = CPythonGuild::Instance().GetGuildInfoRef();
	const CPythonGuild::TGuildBankGoldInfo& c_rBankGoldInfo = CPythonGuild::Instance().GetGuildBankGoldInfoRef();
	return Py_BuildValue("iss", c_rGuildInfo.dwGuildMoney, c_rBankGoldInfo.szLastGoldUseUser, c_rBankGoldInfo.szLastBankUseUser);
}

PyObject* guildGetBaseInfo(PyObject* poSelf, PyObject* poArgs)
{
	const CPythonGuild::TGuildBaseInfo& c_rBaseInfo = CPythonGuild::Instance().GetGuildBaseInfoRef();
	return Py_BuildValue("ii", c_rBaseInfo.dwMapIndex, c_rBaseInfo.dwBankLevel);
}

PyObject* guildGetBuildingSize(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("i", CPythonGuild::Instance().GetGuildBuildingSize());
}

PyObject* guildGetBuildingInfo(PyObject* poSelf, PyObject* poArgs)
{
	int iObjectVnum;
	if (!PyTuple_GetInteger(poArgs, 0, &iObjectVnum))
		return Py_BuildException();

	CPythonGuild::TGuildBuildingData* pData;
	if (!CPythonGuild::Instance().GetGuildBuildingDataPtr(iObjectVnum, &pData))
		return Py_BuildValue("i", 0);

	return Py_BuildValue("i", pData->dwVnum);
}

PyObject* guildGetObjectVID(PyObject* poSelf, PyObject* poArgs)
{
	int iObjectVnum;
	if (!PyTuple_GetInteger(poArgs, 0, &iObjectVnum))
		return Py_BuildException();

	CPythonGuild::TGuildBuildingData* pData;
	if (!CPythonGuild::Instance().GetGuildBuildingDataPtr(iObjectVnum, &pData))
		return Py_BuildValue("i", 0);

	return Py_BuildValue("i", pData->dwVID);
}

PyObject* guildGetObjectXY(PyObject* poSelf, PyObject* poArgs)
{
	int iObjectVnum;
	if (!PyTuple_GetInteger(poArgs, 0, &iObjectVnum))
		return Py_BuildException();

	CPythonGuild::TGuildBuildingData* pData;
	if (!CPythonGuild::Instance().GetGuildBuildingDataPtr(iObjectVnum, &pData))
		return Py_BuildValue("(ii)", 0, 0);

	return Py_BuildValue("(ii)", pData->x, pData->y);
}

PyObject* guildGetObjectZRot(PyObject* poSelf, PyObject* poArgs)
{
	int iObjectVnum;
	if (!PyTuple_GetInteger(poArgs, 0, &iObjectVnum))
		return Py_BuildException();

	CPythonGuild::TGuildBuildingData* pData;
	if (!CPythonGuild::Instance().GetGuildBuildingDataPtr(iObjectVnum, &pData))
		return Py_BuildValue("f", 0.0f);

	return Py_BuildValue("f", pData->angle);
}

PyObject* guildPushBackGuildObjectVnum(PyObject* poSelf, PyObject* poArgs)
{
	int iObjectVnum;
	if (!PyTuple_GetInteger(poArgs, 0, &iObjectVnum))
		return Py_BuildException();

	CPythonGuild::Instance().PushBackGuildObjectVnum(iObjectVnum);
	return Py_BuildNone();
}

PyObject* guildClearGuildObjectList(PyObject* poSelf, PyObject* poArgs)
{
	CPythonGuild::Instance().ClearGuildObjectList();
	return Py_BuildNone();
}

PyObject* guildClearGuildRanking(PyObject* poSelf, PyObject* poArgs)
{
	CPythonGuild::Instance().ClearGuildRanking();
	return Py_BuildNone();
}

PyObject* guildGetRankingPageInfo(PyObject* poSelf, PyObject* poArgs)
{
	int type;
	if (!PyTuple_GetInteger(poArgs, 0, &type))
		return Py_BuildException();
	int empire;
	if (!PyTuple_GetInteger(poArgs, 1, &empire))
		return Py_BuildException();

	const CPythonGuild& rkGuild = CPythonGuild::Instance();
	return Py_BuildValue("iii", rkGuild.GetGuildRankingAllPage(), rkGuild.GetGuildRankingPage(), 0);
}

PyObject* guildGetRankingInfo(PyObject* poSelf, PyObject* poArgs)
{
	int page;
	if (!PyTuple_GetInteger(poArgs, 0, &page))
		return Py_BuildException();

	int type;
	if (!PyTuple_GetInteger(poArgs, 1, &type))
		return Py_BuildException();

	int empire;
	if (!PyTuple_GetInteger(poArgs, 2, &empire))
		return Py_BuildException();

	int index;
	if (!PyTuple_GetInteger(poArgs, 3, &index))
		return Py_BuildException();

	const CPythonGuild::TGuildRankingVector& list = CPythonGuild::Instance().GetRankingList();
	if (index < 0 || index >= list.size())
		return Py_BuildValue("siiiiii", "", 0, 0, 0, 0, 0, 0);

	const TPacketGuildRanking& t = list[index];
	return Py_BuildValue("siiiiii", t.guildName, t.level, t.ladderPoint, t.minMember, t.maxMember, t.promote, t.rank);
}
#endif

#if defined(ENABLE_GUILD_DONATE_ATTENDANCE)
PyObject* guildGetGuildAttendance(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("i", CPythonGuild::Instance().GetGuildAttendance());
}

PyObject* guildGetMemberAttendance(PyObject* poSelf, PyObject* poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BuildException();

	CPythonGuild::TGuildMemberData* pData;
	if (CPythonGuild::Instance().GetMemberDataPtr(iIndex, &pData))
		return Py_BuildValue("b", pData->bAttendance);

	return Py_BuildValue("b", false);
}

PyObject* guildGetMemberAttendanceByName(PyObject* poSelf, PyObject* poArgs)
{
	char* szName;
	if (!PyTuple_GetString(poArgs, 0, &szName))
		return Py_BuildException();

	CPythonGuild::TGuildMemberData* pData;
	if (CPythonGuild::Instance().GetMemberDataPtrByName(szName, &pData))
		return Py_BuildValue("b", pData->bAttendance);

	return Py_BuildValue("b", false);
}

PyObject* guildGetDonateCountByName(PyObject* poSelf, PyObject* poArgs)
{
	char* szName;
	if (!PyTuple_GetString(poArgs, 0, &szName))
		return Py_BuildException();

	CPythonGuild::TGuildMemberData* pData;
	if (CPythonGuild::Instance().GetMemberDataPtrByName(szName, &pData))
		return Py_BuildValue("i", pData->byDonateCount);

	return Py_BuildValue("i", 0);
}
#endif

#if defined(ENABLE_GUILD_DRAGONLAIR_SYSTEM)
PyObject* guildGetDragonLairRanking(PyObject* poSelf, PyObject* poArgs)
{
	BYTE bType;
	if (!PyTuple_GetByte(poArgs, 0, &bType))
		return Py_BadArgument();

	DWORD dwIndex;
	if (!PyTuple_GetUnsignedLong(poArgs, 1, &dwIndex))
		return Py_BadArgument();

	const CPythonGuild::SDragonLairRankingData* pRankingData = CPythonGuild::Instance().GetDragonLairRanking(bType, dwIndex);
	if (pRankingData == nullptr)
		return Py_BuildException();

	int iMinutes = pRankingData->dwTime / 60;
	int iSeconds = pRankingData->dwTime % 60;

	return Py_BuildValue("siii", pRankingData->strGuildName.c_str(), pRankingData->bMemberCount, iMinutes, iSeconds);
}

PyObject* guildGetMyDragonLairRanking(PyObject* poSelf, PyObject* poArgs)
{
	BYTE bType;
	if (!PyTuple_GetByte(poArgs, 0, &bType))
		return Py_BadArgument();

	DWORD dwIndex = 0;
	const CPythonGuild::SDragonLairRankingData* pRankingData = CPythonGuild::Instance().GetMyDragonLairRanking(bType, dwIndex);
	if (pRankingData == nullptr)
		return Py_BuildException();

	int iMinutes = pRankingData->dwTime / 60;
	int iSeconds = pRankingData->dwTime % 60;

	return Py_BuildValue("iiii", dwIndex, pRankingData->bMemberCount, iMinutes, iSeconds);
}

PyObject* guildGetDragonLairRankingShowCount(PyObject* poSelf, PyObject* poArgs)
{
	BYTE bType;
	if (!PyTuple_GetByte(poArgs, 0, &bType))
		return Py_BuildException();

	return Py_BuildValue("i", CPythonGuild::Instance().GetDragonLairRankingShowCount(bType));
}

PyObject* guildCheckDragonLairRanking(PyObject* poSelf, PyObject* poArgs)
{
	BYTE bType;
	if (!PyTuple_GetByte(poArgs, 0, &bType))
		return Py_BadArgument();

	return Py_BuildValue("i", CPythonGuild::Instance().CheckDragonLairRanking(bType));
}

PyObject* guildIsDragonLairClearGuild(PyObject* poSelf, PyObject* poArgs)
{
	BYTE bType;
	if (!PyTuple_GetByte(poArgs, 0, &bType))
		return Py_BuildException();

	return Py_BuildValue("b", CPythonGuild::Instance().IsDragonLairClearGuild(bType));
}

PyObject* guildClearDragonLairRanking(PyObject* poSelf, PyObject* poArgs)
{
	BYTE bType;
	if (!PyTuple_GetByte(poArgs, 0, &bType))
		return Py_BadArgument();

	CPythonGuild::Instance().ClearDragonLairRanking(bType);
	return Py_BuildNone();
}
#endif

void initguild()
{
	static PyMethodDef s_methods[] =
	{
		// Enable
		{ "IsGuildEnable", guildIsGuildEnable, METH_VARARGS },
		{ "GuildIDToMarkID", guildGuildIDToMarkID, METH_VARARGS },
		{ "GetMarkImageFilenameByMarkID", guildGetMarkImageFilenameByMarkID, METH_VARARGS },
		{ "GetMarkIndexByMarkID", guildGetMarkIndexByMarkID, METH_VARARGS },

		// GuildInfo
		{ "GetGuildID", guildGetGuildID, METH_VARARGS },
		{ "HasGuildLand", guildHasGuildLand, METH_VARARGS },
		{ "GetGuildName", guildGetGuildName, METH_VARARGS },
		{ "GetGuildMasterName", guildGetGuildMasterName, METH_VARARGS },
		{ "GetEnemyGuildName", guildGetEnemyGuildName, METH_VARARGS },
		{ "GetGuildMoney", guildGetGuildMoney, METH_VARARGS },

		// BoardPage
		{ "GetGuildBoardCommentCount", guildGetGuildBoardCommentCount, METH_VARARGS },
		{ "GetGuildBoardCommentData", guildGetGuildBoardCommentData, METH_VARARGS },

		// MemberPage
		{ "GetGuildLevel", guildGetGuildLevel, METH_VARARGS },
		{ "GetGuildExperience", guildGetGuildExperience, METH_VARARGS },
		{ "GetGuildMemberCount", guildGetGuildMemberCount, METH_VARARGS },
		{ "GetGuildMemberLevelSummary", guildGetGuildMemberLevelSummary, METH_VARARGS },
		{ "GetGuildMemberLevelAverage", guildGetGuildMemberLevelAverage, METH_VARARGS },
		{ "GetGuildExperienceSummary", guildGetGuildExperienceSummary, METH_VARARGS },

		// SkillPage
		{ "GetGuildSkillPoint", guildGetGuildSkillPoint, METH_VARARGS },
		{ "GetDragonPowerPoint", guildGetDragonPowerPoint, METH_VARARGS },
		{ "GetGuildSkillLevel", guildGetGuildSkillLevel, METH_VARARGS },
		{ "GetSkillLevel", guildGetSkillLevel, METH_VARARGS },
		{ "GetSkillMaxLevelNew", guildGetSkillMaxLevelNew, METH_VARARGS },

		{ "SetSkillIndex", guildSetSkillIndex, METH_VARARGS },
		{ "GetSkillIndex", guildGetSkillIndex, METH_VARARGS },

		// GradePage
		{ "GetGradeData", guildGetGradeData, METH_VARARGS },
		{ "GetGradeName", guildGetGradeName, METH_VARARGS },

		// About Member
		{ "GetMemberCount", guildGetMemberCount, METH_VARARGS },
		{ "GetMemberData", guildGetMemberData, METH_VARARGS },
		{ "MemberIndexToPID", guildMemberIndexToPID, METH_VARARGS },
		{ "IsMember", guildIsMember, METH_VARARGS },
		{ "IsMemberByName", guildIsMemberByName, METH_VARARGS },
		{ "MainPlayerHasAuthority", guildMainPlayerHasAuthority, METH_VARARGS },

		// Guild
		{ "Destroy", guildDestroy, METH_VARARGS },

#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
		{ "SetWarType", guildSetWarType, METH_VARARGS},
		{ "GetWarRecord", guildGetWarRecord, METH_VARARGS },
		{ "GetGuildLadderRanking", guildGetGuildLadderRanking, METH_VARARGS },
		{ "GetBaseInfoBankGold", guildGetBaseInfoBankGold, METH_VARARGS },
		{ "GetBaseInfo", guildGetBaseInfo, METH_VARARGS },
		{ "GetBuildingSize", guildGetBuildingSize, METH_VARARGS },
		{ "GetBuildingInfo", guildGetBuildingInfo, METH_VARARGS },
		{ "GetObjectVID", guildGetObjectVID, METH_VARARGS },
		{ "GetObjectXY", guildGetObjectXY, METH_VARARGS },
		{ "GetObjectZRot", guildGetObjectZRot, METH_VARARGS },
		{ "PushBackGuildObjectVnum", guildPushBackGuildObjectVnum, METH_VARARGS },
		{ "ClearGuildObjectList", guildClearGuildObjectList, METH_VARARGS },
		{ "ClearGuildRanking", guildClearGuildRanking, METH_VARARGS },
		{ "GetRankingPageInfo", guildGetRankingPageInfo, METH_VARARGS },
		{ "GetRankingInfo", guildGetRankingInfo, METH_VARARGS },
#endif
#if defined(ENABLE_GUILD_DONATE_ATTENDANCE)
		{ "GetGuildAttendance", guildGetGuildAttendance, METH_VARARGS },
		{ "GetMemberAttendance", guildGetMemberAttendance, METH_VARARGS },
		{ "GetMemberAttendanceByName", guildGetMemberAttendanceByName, METH_VARARGS },
		{ "GetDonateCountByName", guildGetDonateCountByName, METH_VARARGS },
#endif

#if defined(ENABLE_GUILD_DRAGONLAIR_SYSTEM)
		// Dragon Lair Ranking
		{ "GetDragonLairRanking", guildGetDragonLairRanking, METH_VARARGS },
		{ "GetMyDragonLairRanking", guildGetMyDragonLairRanking, METH_VARARGS },
		{ "GetDragonLairRankingShowCount", guildGetDragonLairRankingShowCount, METH_VARARGS },
		{ "CheckDragonLairRanking", guildCheckDragonLairRanking, METH_VARARGS },
		{ "IsDragonLairClearGuild", guildIsDragonLairClearGuild, METH_VARARGS },
		{ "ClearDragonLairRanking", guildClearDragonLairRanking, METH_VARARGS },
#endif

		{ NULL, NULL, NULL },
	};

	PyObject* poModule = Py_InitModule("guild", s_methods);

	PyModule_AddIntConstant(poModule, "AUTH_ADD_MEMBER", GUILD_AUTH_ADD_MEMBER);
	PyModule_AddIntConstant(poModule, "AUTH_REMOVE_MEMBER", GUILD_AUTH_REMOVE_MEMBER);
	PyModule_AddIntConstant(poModule, "AUTH_NOTICE", GUILD_AUTH_NOTICE);
	PyModule_AddIntConstant(poModule, "AUTH_SKILL", GUILD_AUTH_SKILL);
#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
	PyModule_AddIntConstant(poModule, "AUTH_WAR", GUILD_AUTH_WAR);
	PyModule_AddIntConstant(poModule, "AUTH_BANK", GUILD_AUTH_BANK);
#endif

	PyModule_AddIntConstant(poModule, "ENEMY_GUILD_SLOT_MAX_COUNT", CPythonGuild::ENEMY_GUILD_SLOT_MAX_COUNT);

#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_OUT", CPythonGuild::GUILD_GOLD_TYPE_OUT);
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_IN", CPythonGuild::GUILD_GOLD_TYPE_IN);
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_PROMOTE", CPythonGuild::GUILD_GOLD_TYPE_PROMOTE);
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_PROMOTE_UPDATE", CPythonGuild::GUILD_GOLD_TYPE_PROMOTE_UPDATE);
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_OBJECT_CHANGE", CPythonGuild::GUILD_GOLD_TYPE_OBJECT_CHANGE);
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_OBJECT_CREATE", CPythonGuild::GUILD_GOLD_TYPE_OBJECT_CREATE);
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_DRAGON_SP_RECOVER", CPythonGuild::GUILD_GOLD_TYPE_DRAGON_SP_RECOVER);
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_CHANGE_SMELTER", CPythonGuild::GUILD_GOLD_TYPE_CHANGE_SMELTER);
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_UPGRADE_ALTEROFPOWER", CPythonGuild::GUILD_GOLD_TYPE_UPGRADE_ALTEROFPOWER);
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_UPGRADE_GUILDBANK", CPythonGuild::GUILD_GOLD_TYPE_UPGRADE_GUILDBANK);
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_CHANGE_BLACKSMITH", CPythonGuild::GUILD_GOLD_TYPE_CHANGE_BLACKSMITH);
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_LAND_TAX", CPythonGuild::GUILD_GOLD_TYPE_LAND_TAX);
	PyModule_AddIntConstant(poModule, "GUILD_GOLD_TYPE_MAX_NUM", CPythonGuild::GUILD_GOLD_TYPE_MAX_NUM);

	PyModule_AddIntConstant(poModule, "GUILD_SITE_AUCTION_STATE_NONE", CPythonGuild::GUILD_SITE_AUCTION_STATE_NONE);
	PyModule_AddIntConstant(poModule, "GUILD_SITE_AUCTION_STATE_WAIT", CPythonGuild::GUILD_SITE_AUCTION_STATE_WAIT);
	PyModule_AddIntConstant(poModule, "GUILD_SITE_AUCTION_STATE_REGIST", CPythonGuild::GUILD_SITE_AUCTION_STATE_REGIST);
	PyModule_AddIntConstant(poModule, "GUILD_SITE_AUCTION_STATE_RUN", CPythonGuild::GUILD_SITE_AUCTION_STATE_RUN);

	PyModule_AddIntConstant(poModule, "REQUEST_TYPE_OPEN", CPythonGuild::REQUEST_TYPE_OPEN);
	PyModule_AddIntConstant(poModule, "REQUEST_TYPE_SKILL", CPythonGuild::REQUEST_TYPE_SKILL);
	PyModule_AddIntConstant(poModule, "REQUEST_TYPE_BUILDING_PAGE", CPythonGuild::REQUEST_TYPE_BUILDING_PAGE);

	PyModule_AddIntConstant(poModule, "RANKING_INFO_ALL", RANKING_INFO_ALL);
	PyModule_AddIntConstant(poModule, "RANKING_INFO_EMPIRE", RANKING_INFO_EMPIRE);
	PyModule_AddIntConstant(poModule, "RANKING_INFO_PROMOTE_ALL", RANKING_INFO_PROMOTE_ALL);
	PyModule_AddIntConstant(poModule, "RANKING_INFO_PROMOTE_EMPIRE", RANKING_INFO_PROMOTE_EMPIRE);
	PyModule_AddIntConstant(poModule, "RANKING_INFO_SEARCH", RANKING_INFO_SEARCH);
	PyModule_AddIntConstant(poModule, "RANKING_INFO_APPLICANT", RANKING_INFO_APPLICANT);
	PyModule_AddIntConstant(poModule, "RANKING_INFO_APPLICANT_GUILD", RANKING_INFO_APPLICANT_GUILD);
#endif

#if defined(ENABLE_GUILD_DONATE_ATTENDANCE)
	PyModule_AddIntConstant(poModule, "GUILD_SUBHEADER_GC_DONATE_RESULT", GUILD_SUBHEADER_GC_DONATE_RESULT);
	PyModule_AddIntConstant(poModule, "GUILD_SUBHEADER_GC_DONATE_INIT", GUILD_SUBHEADER_GC_DONATE_INIT);
	PyModule_AddIntConstant(poModule, "GUILD_SUBHEADER_GC_ATTENDANCE_RESULT", GUILD_SUBHEADER_GC_ATTENDANCE_RESULT);
#endif

#if defined(ENABLE_GUILD_DRAGONLAIR_SYSTEM)
	PyModule_AddIntConstant(poModule, "GUILD_DRAGONLAIR_TYPE_RED", GUILD_DRAGONLAIR_TYPE_RED);
	PyModule_AddIntConstant(poModule, "GUILD_DRAGONLAIR_TYPE_BLUE", GUILD_DRAGONLAIR_TYPE_BLUE);
	PyModule_AddIntConstant(poModule, "GUILD_DRAGONLAIR_TYPE_GREEN", GUILD_DRAGONLAIR_TYPE_GREEN);
#endif
}
