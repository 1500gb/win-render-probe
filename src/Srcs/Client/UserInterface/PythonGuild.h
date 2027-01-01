#pragma once

#include "Packet.h"

class CPythonGuild : public CSingleton<CPythonGuild>
{
public:
	enum
	{
		GUILD_SKILL_MAX_NUM = 12,
		ENEMY_GUILD_SLOT_MAX_COUNT = 6,
	};

#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
	enum EGuildWarType
	{
		GUILD_WAR_TYPE_DEFENSE,
		GUILD_WAR_TYPE_DIE,
		GUILD_WAR_TYPE_FLAG,
		GUILD_WAR_TYPE_NORMAL,
		GUILD_WAR_TYPE_TIGER,
		GUILD_WAR_TYPE_TIME,
		GUILD_WAR_TYPE_MAX_NUM
	};

	enum EGuildGoldTypeInOut
	{
		GUILD_GOLD_TYPE_OUT,
		GUILD_GOLD_TYPE_IN,
		GUILD_GOLD_TYPE_PROMOTE,
		GUILD_GOLD_TYPE_PROMOTE_UPDATE,
		GUILD_GOLD_TYPE_OBJECT_CHANGE,
		GUILD_GOLD_TYPE_OBJECT_CREATE,
		GUILD_GOLD_TYPE_DRAGON_SP_RECOVER,
		GUILD_GOLD_TYPE_CHANGE_SMELTER,
		GUILD_GOLD_TYPE_UPGRADE_ALTEROFPOWER,
		GUILD_GOLD_TYPE_UPGRADE_GUILDBANK,
		GUILD_GOLD_TYPE_CHANGE_BLACKSMITH,
		GUILD_GOLD_TYPE_LAND_TAX,
		GUILD_GOLD_TYPE_MAX_NUM
	};

	enum EGuildSiteAuctionState
	{
		GUILD_SITE_AUCTION_STATE_NONE,
		GUILD_SITE_AUCTION_STATE_WAIT,
		GUILD_SITE_AUCTION_STATE_REGIST,
		GUILD_SITE_AUCTION_STATE_RUN,
	};

	enum ERequestType
	{
		REQUEST_TYPE_OPEN,
		REQUEST_TYPE_SKILL,
		REQUEST_TYPE_BUILDING_PAGE,
	};
#endif

	typedef struct SGulidInfo
	{
		DWORD dwGuildID;
		char szGuildName[GUILD_NAME_MAX_LEN + 1];
		DWORD dwMasterPID;
		DWORD dwGuildLevel;
		DWORD dwCurrentExperience;
		DWORD dwCurrentMemberCount;
		DWORD dwMaxMemberCount;
		DWORD dwGuildMoney;
		BOOL bHasLand;
	} TGuildInfo;

	typedef struct SGuildGradeData
	{
		SGuildGradeData() {}
		SGuildGradeData(BYTE byAuthorityFlag_, const char* c_szName_) : byAuthorityFlag(byAuthorityFlag_), strName(c_szName_) {}
		BYTE byAuthorityFlag;
		std::string strName;
	} TGuildGradeData;
	typedef std::map<BYTE, TGuildGradeData> TGradeDataMap;

	typedef struct SGuildMemberData
	{
		DWORD dwPID;

		std::string strName;
		BYTE byGrade;
		BYTE byJob;
		BYTE byLevel;
		BYTE byGeneralFlag;
		DWORD dwOffer;
#if defined(ENABLE_GUILD_DONATE_ATTENDANCE)
		bool bAttendance;
		BYTE byDonateCount;
#endif
	} TGuildMemberData;
	typedef std::vector<TGuildMemberData> TGuildMemberDataVector;

	typedef struct SGuildBoardCommentData
	{
		DWORD dwCommentID;
		std::string strName;
		std::string strComment;
	} TGuildBoardCommentData;
	typedef std::vector<TGuildBoardCommentData> TGuildBoardCommentDataVector;

	typedef struct SGuildSkillData
	{
		BYTE bySkillPoint;
		BYTE bySkillLevel[GUILD_SKILL_MAX_NUM];
		WORD wGuildPoint;
		WORD wMaxGuildPoint;
	} TGuildSkillData;

	typedef std::map<DWORD, std::string> TGuildNameMap;

#if defined(ENABLE_GUILD_DRAGONLAIR_SYSTEM)
	typedef struct SDragonLairRankingData
	{
		SDragonLairRankingData(DWORD dwGuildID, const char* pszGuildName, BYTE bMemberCount, DWORD dwTime) :
			dwGuildID(dwGuildID), strGuildName(pszGuildName), bMemberCount(bMemberCount), dwTime(dwTime) {
		}
		DWORD dwGuildID;
		std::string strGuildName;
		BYTE bMemberCount;
		DWORD dwTime;
	} TDragonLairRankingData;

	typedef std::vector<std::shared_ptr<SDragonLairRankingData>> TDragonLairRankingVector;
	typedef std::map<BYTE, TDragonLairRankingVector> TDragonLairRankingMap;
#endif

#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
	typedef struct SGuildBaseInfo
	{
		DWORD dwMapIndex;
		DWORD dwBankLevel;
	} TGuildBaseInfo;

	typedef struct SGuildBuildingData
	{
		DWORD dwVnum;
		DWORD dwVID;
		long x, y;
		float angle;
	} TGuildBuildingData;

	typedef struct SGuildBankGoldInfo
	{
		char szLastGoldUseUser[CHARACTER_NAME_MAX_LEN + 1];
		char szLastBankUseUser[CHARACTER_NAME_MAX_LEN + 1];
	} TGuildBankGoldInfo;

	typedef struct SGuildWarRecordInfo
	{
		DWORD dwWin[GUILD_WAR_TYPE_MAX_NUM];
		DWORD dwDraw[GUILD_WAR_TYPE_MAX_NUM];
		DWORD dwLoss[GUILD_WAR_TYPE_MAX_NUM];
	} TGuildWarRecordInfo;

	typedef struct SGuildLadderRankingInfo
	{
		DWORD dwLadderPoint;
		DWORD dwRanking;
	} TGuildLadderRankingInfo;
#endif

public:
	CPythonGuild();
	virtual ~CPythonGuild();

	void Destroy();

	void EnableGuild();
	void SetGuildMoney(DWORD dwMoney);
	void SetGuildEXP(BYTE byLevel, DWORD dwEXP);
	void SetGradeData(BYTE byGradeNumber, TGuildGradeData& rGuildGradeData);
	void SetGradeName(BYTE byGradeNumber, const char* c_szName);
	void SetGradeAuthority(BYTE byGradeNumber, BYTE byAuthority);
	void ClearComment();
	void RegisterComment(DWORD dwCommentID, const char* c_szName, const char* c_szComment);
	void RegisterMember(TGuildMemberData& rGuildMemberData);
	void ChangeGuildMemberGrade(DWORD dwPID, BYTE byGrade);
	void ChangeGuildMemberGeneralFlag(DWORD dwPID, BYTE byFlag);
	void RemoveMember(DWORD dwPID);
	void RegisterGuildName(DWORD dwID, const char* c_szName);

	BOOL IsMainPlayer(DWORD dwPID);
	BOOL IsGuildEnable();
	TGuildInfo& GetGuildInfoRef();
	BOOL GetGradeDataPtr(DWORD dwGradeNumber, TGuildGradeData** ppData);
	const TGuildBoardCommentDataVector& GetGuildBoardCommentVector();
	DWORD GetMemberCount();
	BOOL GetMemberDataPtr(DWORD dwIndex, TGuildMemberData** ppData);
	BOOL GetMemberDataPtrByPID(DWORD dwPID, TGuildMemberData** ppData);
	BOOL GetMemberDataPtrByName(const char* c_szName, TGuildMemberData** ppData);
	DWORD GetGuildMemberLevelSummary();
	DWORD GetGuildMemberLevelAverage();
	DWORD GetGuildExperienceSummary();
	TGuildSkillData& GetGuildSkillDataRef();
	bool GetGuildName(DWORD dwID, std::string* pstrGuildName);
	DWORD GetGuildID();
	BOOL HasGuildLand();

	void StartGuildWar(DWORD dwEnemyGuildID);
	void EndGuildWar(DWORD dwEnemyGuildID);
	DWORD GetEnemyGuildID(DWORD dwIndex);
	BOOL IsDoingGuildWar();

#if defined(ENABLE_GUILD_DRAGONLAIR_SYSTEM)
public:
	TDragonLairRankingData* GetDragonLairRanking(BYTE bType, DWORD dwIndex);
	TDragonLairRankingData* GetMyDragonLairRanking(BYTE bType, DWORD& dwIndex);
	size_t GetDragonLairRankingShowCount(BYTE bType);

	bool CheckDragonLairRanking(BYTE bType);
	bool IsDragonLairClearGuild(BYTE bType);
	void ClearDragonLairRanking(BYTE bType);
	void RegisterDragonLairRanking(BYTE bType, DWORD dwGuildID, const char* pszGuildName, BYTE bMemberCount, DWORD dwTime);

protected:
	TDragonLairRankingMap m_DragonLairRankingMap;
	bool m_bCheckDragonLairRanking[GUILD_DRAGONLAIR_TYPE_MAX_NUM];
#endif

#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
public:
	TGuildBaseInfo& GetGuildBaseInfoRef();
	TGuildBankGoldInfo& GetGuildBankGoldInfoRef();

	void SetGuildWarRecord(const TGuildWarRecordInfo& kTable);
	const TGuildWarRecordInfo& GetGuildWarRecordInfoRef() const;

	void SetBaseInfoBankGold(const char* c_szLastGoldUseUser, const char* c_szLastBankUseUser);
	const TGuildBankGoldInfo& GetBaseInfoBankGoldInfoPtr() const;

	void SetGuildLadderRanking(DWORD dwLadderPoints, DWORD dwRanking);

	DWORD GetGuildLadderPoint() const;
	DWORD GetGuildRanking() const;

protected:
	TGuildBaseInfo m_GuildBaseInfo;
	TGuildBankGoldInfo m_GuildBankGoldInfo;
	TGuildWarRecordInfo m_GuildWarRecordInfo;

	DWORD m_dwLadderPoint;
	DWORD m_dwRanking;

public:
	// Guild Object
	void ClearGuildObjectList();
	void PushBackGuildObjectVnum(DWORD dwObjectVnum);
	DWORD GetGuildObjectVnum(DWORD dwIndex) const;

	// Guild Building Data
	void ClearGuildBuildingData();
	void PushBackGuildBuildingData(const TGuildBuildingData& kData);
	bool GetGuildBuildingDataPtr(DWORD dwIndex, TGuildBuildingData** ppData);
	bool GetGuildBuildingDataPtrByVnum(DWORD dwVnum, TGuildBuildingData** ppData);
	size_t GetGuildBuildingSize() const;

private:
	typedef std::vector<DWORD> TGuildObjectVnumVector;
	TGuildObjectVnumVector m_GuildObjectVnumVector;

	typedef std::vector<TGuildBuildingData> TGuildBuildingDataVector;
	TGuildBuildingDataVector m_GuildBuildingDataVector;

public:
	void ClearGuildRanking();
	void AddGuildRanking(const TPacketGuildRanking& t);

	void SetGuildRankingAllPage(DWORD dwAllPage) { m_dwGuildRankingAllPage = dwAllPage; }
	DWORD GetGuildRankingAllPage() const { return m_dwGuildRankingAllPage; }
	
	void SetGuildRankingPage(DWORD dwPage) { m_dwGuildRankingPage = dwPage; }
	DWORD GetGuildRankingPage() const { return m_dwGuildRankingPage; }

	typedef std::vector<TPacketGuildRanking> TGuildRankingVector;
	const TGuildRankingVector& GetRankingList() const;

private:
	TGuildRankingVector m_GuildRankingList;

	DWORD m_dwGuildRankingAllPage;
	DWORD m_dwGuildRankingPage;
	DWORD m_dwGuildRankingPageCount;
#endif

#if defined(ENABLE_GUILD_DONATE_ATTENDANCE)
public:
	BYTE GetGuildAttendance();
	BYTE SetDonateCount(BYTE bCount) { m_bGuildDonateCount = bCount; }
private:
	BYTE m_bGuildAttendance;
	BYTE m_bGuildDonateCount;
#endif

protected:
	void __CalculateLevelAverage();
	void __SortMember();
	BOOL __IsGradeData(BYTE byGradeNumber);

	void __Initialize();

protected:
	TGuildInfo m_GuildInfo;
	TGradeDataMap m_GradeDataMap;
	TGuildMemberDataVector m_GuildMemberDataVector;
	TGuildBoardCommentDataVector m_GuildBoardCommentVector;
	TGuildSkillData m_GuildSkillData;
	TGuildNameMap m_GuildNameMap;
	DWORD m_adwEnemyGuildID[ENEMY_GUILD_SLOT_MAX_COUNT];

	DWORD m_dwMemberLevelSummary;
	DWORD m_dwMemberLevelAverage;
	DWORD m_dwMemberExperienceSummary;

	BOOL m_bGuildEnable;
};
