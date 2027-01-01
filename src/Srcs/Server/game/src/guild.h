#ifndef __INC_GUILD_H__
#define __INC_GUILD_H__

#include "skill.h"

typedef struct _SQLMsg SQLMsg;

enum
{
	GUILD_GRADE_NAME_MAX_LEN = 8,
	GUILD_GRADE_COUNT = 15,
	GUILD_COMMENT_MAX_COUNT = 12,
	GUILD_COMMENT_MAX_LEN = 50,
	GUILD_LEADER_GRADE = 1,
	GUILD_BASE_POWER = 400,
	GUILD_POWER_PER_SKILL_LEVEL = 200,
	GUILD_POWER_PER_LEVEL = 100,
	GUILD_MINIMUM_LEADERSHIP = 40,
	GUILD_WAR_MIN_MEMBER_COUNT = 8,
	GUILD_LADDER_POINT_PER_LEVEL = 1000,
	GUILD_CREATE_ITEM_VNUM = 70101,

#if defined(__GUILDRENEWAL_SYSTEM__)
	GUILD_MEMBER_MAX_NUM = 90,
	GUILD_BANK_GOLD_WITHDRAW_TAX = 15,

	GUILD_BONUS_LEVEL_OFFER_EXP = 5,
	GUILD_BONUS_LEVEL_MEMBER_COUNT = 10,
	GUILD_BONUS_LEVEL_CHARGE_SP = 15,
	GUILD_BONUS_LEVEL_BANK_WITHDRAW_TAX = 20,
#endif

	GUILD_MEMBER_COUNT_SMALL = 6,
	GUILD_MEMBER_COUNT_MEDIUM = 12,
	GUILD_MEMBER_COUNT_LARGE = 18,
};

#if defined(__GUILDRENEWAL_SYSTEM__)
enum EGuildBankType
{
	GUILD_BANK_TYPE_GOLD,
	GUILD_BANK_TYPE_ITEM,
	GUILD_BANK_TYPE_MAX_NUM
};

enum EGuildGoldType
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

typedef struct SGuildBankInfo
{
	char szName[CHARACTER_NAME_MAX_LEN + 1];
	char szItemName[ITEM_NAME_MAX_LEN + 1];
	BYTE bItemInOut;
	BYTE bItemCount;
	BYTE bDataType;
} TGuildBankInfo;
#endif

#if defined(__GUILDRENEWAL_SYSTEM__)
enum EGuildRequestType
{
	REQUEST_TYPE_OPEN,
	REQUEST_TYPE_SKILL,
	REQUEST_TYPE_BUILDING_PAGE,
};
#endif

#if defined(__GUILD_DONATE_ATTENDANCE__)
enum EGuildAttendanceFailType
{
	GUILD_ATTENDANCE_SUCCESS,
	GUILD_ATTENDANCE_FAIL_ERROR,
	GUILD_ATTENDANCE_FAIL_JOIN_TIME,
	GUILD_ATTENDANCE_ALREADY,
};

enum EGuildDonateType
{
	GUILD_DONATE_TYPE_NORMAL,
	GUILD_DONATE_TYPE_MIDDLE,
	GUILD_DONATE_TYPE_HIGH,
	GUILD_DONATE_TYPE_MAX_NUM,
};

enum EGuildDonateFailType
{
	GUILD_DONATE_SUCCESS,
	GUILD_DONATE_FAIL_ERROR,
	GUILD_DONATE_FAIL_NOT_ENOUGH_INVENTORY,
	GUILD_DONATE_FAIL_NOT_ENOUGH_YANG,
	GUILD_DONATE_FAIL_NOT_ENOUGH_MIDDLE_ITEM,
	GUILD_DONATE_FAIL_NOT_ENOUGH_HIGH_ITEM,
	GUILD_DONATE_FAIL_NOT_ENOUGH_LEVEL,
	GUILD_DONATE_FAIL_TIME,
};
#endif

struct SGuildMaster
{
	DWORD pid;
};

typedef struct SGuildMember
{
	DWORD pid; // player 테이블의 id; primary key
	BYTE grade; // 길드상의 플레이어의 계급 1 to 15 (1이 짱)
	BYTE is_general;
	BYTE job;
	BYTE level;
	DWORD offer_exp; // 공헌한 경험치
	BYTE name_flag;

#if defined(__GUILD_DONATE_ATTENDANCE__)
	bool attendance;
	BYTE donate_count;
#endif

	std::string name;

#if defined(__GUILD_DONATE_ATTENDANCE__)
	DWORD join_time; // player guild join time
	DWORD attendance_time; // last attendance time
	DWORD donate_time; // last donate time
#endif

	SGuildMember(LPCHARACTER ch, BYTE grade, DWORD offer_exp
#if defined(__GUILD_DONATE_ATTENDANCE__)
		, DWORD join_time
		, DWORD attendance_time
		, DWORD donate_time
		, BYTE donate_count
#endif
	);
	SGuildMember(DWORD pid, BYTE grade, BYTE is_general, BYTE job, BYTE level, DWORD offer_exp, char* name
#if defined(__GUILD_DONATE_ATTENDANCE__)
		, DWORD join_time
		, DWORD attendance_time
		, DWORD donate_time
		, BYTE donate_count
#endif
	);

} TGuildMember;

#pragma pack(1)
typedef struct SGuildMemberPacketData
{
	DWORD pid;
	BYTE grade;
	BYTE is_general;
	BYTE job;
	BYTE level;
	DWORD offer;
	BYTE name_flag;
#if defined(__GUILD_DONATE_ATTENDANCE__)
	bool attendance;
	BYTE donate_count;
#else
	char name[CHARACTER_NAME_MAX_LEN + 1];
#endif
} TGuildMemberPacketData;

#if defined(__GUILD_DONATE_ATTENDANCE__)
typedef struct SGuildMemberNamePacket
{
	char name[CHARACTER_NAME_MAX_LEN + 1];
} TGuildMemberNamePacket;
#endif

typedef struct packet_guild_sub_info
{
	WORD member_count;
	WORD max_member_count;
	DWORD guild_id;
	DWORD master_pid;
	DWORD exp;
	BYTE level;
	char name[GUILD_NAME_MAX_LEN + 1];
	DWORD gold;
	BYTE has_land;
} TPacketGCGuildInfo;

typedef struct SGuildGrade
{
	char grade_name[GUILD_GRADE_NAME_MAX_LEN + 1]; // 8+1 길드장, 길드원 등의 이름
	BYTE auth_flag;
} TGuildGrade;

struct TOneGradeNamePacket
{
	BYTE grade;
	char grade_name[GUILD_GRADE_NAME_MAX_LEN + 1];
};

struct TOneGradeAuthPacket
{
	BYTE grade;
	BYTE auth;
};
#pragma pack()

enum
{
	GUILD_AUTH_ADD_MEMBER = (1 << 0),
	GUILD_AUTH_REMOVE_MEMBER = (1 << 1),
	GUILD_AUTH_NOTICE = (1 << 2),
	GUILD_AUTH_USE_SKILL = (1 << 3),
#if defined(__GUILDRENEWAL_SYSTEM__)
	GUILD_AUTH_WAR = (1 << 4),
	GUILD_AUTH_BANK = (1 << 5),
#endif
};

typedef struct SGuildData
{
	DWORD guild_id;
	DWORD master_pid;
#if defined(__GUILD_RANKING__)
	BYTE empire;
#endif
	DWORD exp;
	BYTE level;
	char name[GUILD_NAME_MAX_LEN + 1];

	TGuildGrade grade_array[GUILD_GRADE_COUNT];

	BYTE skill_point;
	BYTE abySkill[GUILD_SKILL_COUNT];

	int power;
	int max_power;

	int ladder_point;

#if defined(__GUILD_WAR_EXTEND__)
	int win[GUILD_WAR_TYPE_MAX_NUM];
	int draw[GUILD_WAR_TYPE_MAX_NUM];
	int loss[GUILD_WAR_TYPE_MAX_NUM];
#else
	int win;
	int draw;
	int loss;
#endif

	int gold;

#if defined(__GUILD_BANK_INFO__)
	char last_gold_withdrawer[CHARACTER_NAME_MAX_LEN + 1];
	char last_bank_withdrawer[CHARACTER_NAME_MAX_LEN + 1];
#endif
} TGuildData;

struct TGuildCreateParameter
{
	LPCHARACTER master;
	char name[GUILD_NAME_MAX_LEN + 1];
};

typedef struct SGuildWar
{
	DWORD war_start_time;
	DWORD score;
	DWORD state;
	BYTE type;
#if defined(__GUILD_WAR_EXTEND__)
	BYTE win_type;
	BYTE score_type;
	BYTE time_type;
#endif
	DWORD map_index;

	SGuildWar(BYTE type)
		: war_start_time(0),
		score(0),
		state(GUILD_WAR_RECV_DECLARE),
		type(type),
#if defined(__GUILD_WAR_EXTEND__)
		win_type(0),
		score_type(0),
		time_type(0),
#endif
		map_index(0)
	{
	}
	bool IsWarBegin() const
	{
		return state == GUILD_WAR_ON_WAR;
	}
#if defined(__GUILD_WAR_EXTEND__)
	BYTE GetWinType() const { return win_type; }
	BYTE GetScoreType() const { return score_type; }
	BYTE GetTimeType() const { return time_type; }
#endif
} TGuildWar;

#if defined(__GUILD_WAR_EXTEND__)
typedef struct SGuildWarRecordInfo
{
	DWORD dwWin[GUILD_WAR_TYPE_MAX_NUM];
	DWORD dwDraw[GUILD_WAR_TYPE_MAX_NUM];
	DWORD dwLoss[GUILD_WAR_TYPE_MAX_NUM];
} TGuildWarRecordInfo;
#endif

#if defined(__GUILDRENEWAL_SYSTEM__) 
typedef struct SGuildBuildingInfo
{
	DWORD vnum;
	DWORD vid;
	long x, y;
	float angle;
} TGuildBuildingInfo;
#endif

class CGuild
{
public:
	CGuild(TGuildCreateParameter& cp);
	explicit CGuild(DWORD guild_id) { Load(guild_id); }
	~CGuild();

	DWORD GetID() const { return m_data.guild_id; }
	const char* GetName() const { return m_data.name; }
	int GetSP() const { return m_data.power; }
	int GetMaxSP() { return m_data.max_power; }
	DWORD GetMasterPID() const { return m_data.master_pid; }
	LPCHARACTER GetMasterCharacter();
	BYTE GetLevel() const { return m_data.level; }
#if defined(__GUILD_RANKING__)
	BYTE GetEmpire() const { return m_data.empire; }
	bool IsPromoting() const { return false; /* unimplemented */ }
#endif

	void Reset() { m_data.power = m_data.max_power; }

	void RequestDisband(DWORD pid);
	void Disband();

	void RequestAddMember(LPCHARACTER ch, int grade = 15);
	void AddMember(TPacketDGGuildMember* p);

	bool RequestRemoveMember(DWORD pid);
	bool RemoveMember(DWORD pid);

	void LoginMember(LPCHARACTER ch);
	void P2PLoginMember(DWORD pid);

	void LogoutMember(LPCHARACTER ch);
	void P2PLogoutMember(DWORD pid);

	void ChangeMemberGrade(DWORD pid, BYTE grade);
	bool OfferExp(LPCHARACTER ch, int amount);
	void LevelChange(DWORD pid, BYTE level);
	void ChangeMemberData(DWORD pid, DWORD offer, BYTE level, BYTE grade
#if defined(__GUILDRENEWAL_SYSTEM__)
		, BYTE is_general
#endif
#if defined(__GUILD_DONATE_ATTENDANCE__)
		, DWORD join_time
		, DWORD attendance_time
		, DWORD donate_time
		, BYTE donate_count
#endif
	);

	void ChangeGradeName(BYTE grade, const char* grade_name);
	void ChangeGradeAuth(BYTE grade, BYTE auth);
	void P2PChangeGrade(BYTE grade);

	bool ChangeMemberGeneral(DWORD pid, BYTE is_general);
#if defined(__GUILDRENEWAL_SYSTEM__) || defined(__GUILD_DRAGONLAIR_SYSTEM__)
	BYTE IsGeneralMember(DWORD pid);
	BYTE IsLeaderMember(DWORD pid);
#endif

	bool ChangeMasterTo(DWORD dwPID);

	void Packet(const void* buf, int size);

	void SendOnlineRemoveOnePacket(DWORD pid);
	void SendAllGradePacket(LPCHARACTER ch);
	void SendListPacket(LPCHARACTER ch);
	void SendListOneToAll(DWORD pid);
	void SendListOneToAll(LPCHARACTER ch);
	void SendLoginPacket(LPCHARACTER ch, LPCHARACTER chLogin);
	void SendLogoutPacket(LPCHARACTER ch, LPCHARACTER chLogout);
	void SendLoginPacket(LPCHARACTER ch, DWORD pid);
	void SendLogoutPacket(LPCHARACTER ch, DWORD pid);
	void SendGuildInfoPacket(LPCHARACTER ch);
	void SendGuildDataUpdateToAllMember(SQLMsg* pmsg);

	void Load(DWORD guild_id);
	void SaveLevel();
	void SaveSkill();
	void SaveMember(DWORD pid);

#if defined(__GUILDRENEWAL_SYSTEM__) || defined(__GUILD_DRAGONLAIR_SYSTEM__)
	int GetNearMemberCount(LPCHARACTER ch);
#endif
	int GetMaxMemberCount();
	int GetMemberCount() { return m_member.size(); }
	int GetTotalLevel() const;

	// GUILD_MEMBER_COUNT_BONUS
	void SetMemberCountBonus(int iBonus);
	void BroadcastMemberCountBonus();
	// END_OF_GUILD_MEMBER_COUNT_BONUS

	int GetMaxGeneralCount() const { return 1 /* + GetSkillLevel(GUILD_SKILL_DEUNGYONG) / 3 */; }
	int GetGeneralCount() const { return m_general_count; }

	TGuildMember* GetMember(DWORD pid);
	DWORD GetMemberPID(const std::string& strName);
#if defined(__GUILD_LEADER_GRADE_NAME__)
	BYTE GetGeneralPID(DWORD pid);
#endif

	bool HasGradeAuth(int grade, int auth_flag) const { return (bool)(m_data.grade_array[grade - 1].auth_flag & auth_flag); }

	void AddComment(LPCHARACTER ch, const std::string& str);
	void DeleteComment(LPCHARACTER ch, DWORD comment_id);

	void RefreshComment(LPCHARACTER ch);
	void RefreshCommentForce(DWORD player_id);

	int GetSkillLevel(DWORD vnum);
	void SkillLevelUp(DWORD dwVnum);
	void UseSkill(DWORD dwVnum, LPCHARACTER ch, DWORD pid);

	void SendSkillInfoPacket(LPCHARACTER ch) const;
	void ComputeGuildPoints();

	void GuildPointChange(BYTE type, int amount, bool save = false);

	//void GuildUpdateAffect(LPCHARACTER ch);
	//void GuildRemoveAffect(LPCHARACTER ch);

	void UpdateSkill(BYTE grade, BYTE* skill_levels);
	void SendDBSkillUpdate(int amount = 0);

	void SkillRecharge();
	bool ChargeSP(LPCHARACTER ch, int iSP);

	void Chat(const char* c_pszText);
	void P2PChat(const char* c_pszText); // 길드 채팅

	void SkillUsableChange(DWORD dwSkillVnum, bool bUsable);
	void AdvanceLevel(int iLevel);
#if defined(__GUILDRENEWAL_SYSTEM__)
	void SetExp(int iExp);
	void GiveExp(int iAmount);
#endif

	// Guild Money
	void RequestDepositMoney(LPCHARACTER ch, int iGold);
	void RequestWithdrawMoney(LPCHARACTER ch, int iGold
#if defined(__GUILD_BANK_GOLD__)
		, bool bTax = false
		, bool bBuilding = false
#endif
	);

	void RecvMoneyChange(int iGold);
#if !defined(__GUILD_BANK_GOLD__)
	void RecvWithdrawMoneyGive(int iChangeGold); // bGive == 1 이면 길드장에게 주는 걸 시도하고 성공실패를 디비에게 보낸다
#endif

	int GetGuildMoney() const { return m_data.gold; }

	// War general
	void GuildWarPacket(DWORD guild_id, BYTE bWarType, BYTE bWarState
#if defined(__GUILD_WAR_EXTEND__)
		, BYTE bWinType, BYTE bScoreType, BYTE bTimeType
#endif
	);
	void SendEnemyGuild(LPCHARACTER ch);

	int GetGuildWarState(DWORD guild_id);
	bool CanStartWar(BYTE bGuildWarType);
	DWORD GetWarStartTime(DWORD guild_id);
	bool UnderWar(DWORD guild_id); // 전쟁중인가?
	DWORD UnderAnyWar(BYTE bType = GUILD_WAR_TYPE_MAX_NUM);

	// War map relative
	void SetGuildWarMapIndex(DWORD dwGuildID, long lMapIndex);
	int GetGuildWarType(DWORD dwOppGID);
	DWORD GetGuildWarMapIndex(DWORD dwOppGID);

#if defined(__GUILD_WAR_EXTEND__)
	// War options
	BYTE GetGuildWarWinType(DWORD dwOppGID) const;
	BYTE GetGuildWarScoreType(DWORD dwOppGID) const;
	BYTE GetGuildWarTimeType(DWORD dwOppGID) const;
#endif

	// War entry question
	void GuildWarEntryAsk(DWORD guild_opp);
	void GuildWarEntryAccept(DWORD guild_opp, LPCHARACTER ch);

	// War state relative
	void NotifyGuildMaster(const char* msg);
	void RequestDeclareWar(DWORD guild_id, BYTE type
#if defined(__GUILD_WAR_EXTEND__)
		, BYTE win_type, BYTE score_type, BYTE time_type
#endif
	);
	void RequestRefuseWar(DWORD guild_id);

	bool DeclareWar(DWORD guild_id, BYTE type, BYTE state
#if defined(__GUILD_WAR_EXTEND__)
		, BYTE win_type, BYTE score_type, BYTE time_type
#endif
	);
	void RefuseWar(DWORD guild_id);
	bool WaitStartWar(DWORD guild_id);
	bool CheckStartWar(DWORD guild_id); // check if StartWar method fails (call it before StartWar)
	void StartWar(DWORD guild_id);
	void EndWar(DWORD guild_id);
	void ReserveWar(DWORD guild_id, BYTE type);

	// War points relative
	void SetWarScoreAgainstTo(DWORD guild_opponent, int newpoint);
	int GetWarScoreAgainstTo(DWORD guild_opponent);

	int GetLadderPoint() const { return m_data.ladder_point; }
	void SetLadderPoint(int point);

#if defined(__GUILD_WAR_EXTEND__)
	void SetWarData(const long* pWin, const long* pDraw, const long* pLoss) {
		for (int i = 0; i < GUILD_WAR_TYPE_MAX_NUM; ++i)
		{
			m_data.win[i] = pWin[i];
			m_data.draw[i] = pDraw[i];
			m_data.loss[i] = pLoss[i];
		}
	}
#else
	void SetWarData(int iWin, int iDraw, int iLoss) { m_data.win = iWin, m_data.draw = iDraw, m_data.loss = iLoss; }
#endif

	void ChangeLadderPoint(int iChange);

#if defined(__GUILD_WAR_EXTEND__)
	int GetGuildWarWinCount(BYTE bWarType) const { return m_data.win[bWarType]; }
	int GetGuildWarDrawCount(BYTE bWarType) const { return m_data.draw[bWarType]; }
	int GetGuildWarLossCount(BYTE bWarType) const { return m_data.loss[bWarType]; }
#else
	int GetGuildWarWinCount() const { return m_data.win; }
	int GetGuildWarDrawCount() const { return m_data.draw; }
	int GetGuildWarLossCount() const { return m_data.loss; }
#endif

	bool HasLand();

	// GUILD_JOIN_BUG_FIX
	/// character 에게 길드가입 초대를 한다.
	/**
	* @param pchInviter 초대한 character.
	* @param pchInvitee 초대할 character.
	*
	* 초대하거나 받을수 없는 상태라면 해당하는 채팅 메세지를 전송한다.
	**/
	void Invite(LPCHARACTER pchInviter, LPCHARACTER pchInvitee);

	/// 길드초대에 대한 상대 character 의 수락을 처리한다.
	/**
	* @param pchInvitee 초대받은 character
	*
	* 길드에 가입가능한 상태가 아니라면 해당하는 채팅 메세지를 전송한다.
	**/
	void InviteAccept(LPCHARACTER pchInvitee);

	/// 길드초대에 대한 상대 character 의 거부를 처리한다.
	/**
	* @param dwPID 초대받은 character 의 PID
	**/
	void InviteDeny(DWORD dwPID);
	// END_OF_GUILD_JOIN_BUG_FIX

#if defined(__GUILDRENEWAL_SYSTEM__)
public:
	void SendLandInfoPacket(LPCHARACTER pChar);
	void P2PUpdateBaseInfo();
#endif

#if defined(__GUILD_BANK_INFO__)
public:
	void SendBankInfoPacket(LPCHARACTER ch);
	void SendBankGoldInfoPacket(LPCHARACTER ch);

	void SetLastBankGoldUse(const char* last_withdrawer, bool is_bank_withdraw);
	void P2PUpdateLastBankGoldUse();

protected:
	void __P2PUpdateLastBankGoldUse(SQLMsg* pmsg);

public:
	void SendWarInfoPacket(LPCHARACTER ch);

protected:
	void __SendWarRecordInfoPacket(LPCHARACTER ch);
	void __SendLadderRankingPacket(LPCHARACTER ch);
#endif

#if defined(__GUILD_DONATE_ATTENDANCE__)
public:
	void SendAttendanceResultPacket(LPCHARACTER, BYTE result);
	void Attendance(LPCHARACTER ch);

	void SendDonateResultPacket(LPCHARACTER ch, BYTE result);
	void Donate(LPCHARACTER ch, BYTE type);

protected:
	bool __GetMemberAttendance(TGuildMember& m);
	BYTE __GetMemberDonateCount(TGuildMember& m);
#endif

private:
	void Initialize();

	TGuildData m_data;
	int m_general_count;

	// GUILD_MEMBER_COUNT_BONUS
	int m_iMemberCountBonus;
	// END_OF_GUILD_MEMBER_COUNT_BONUS

	typedef std::map<DWORD, TGuildMember> TGuildMemberContainer;
	TGuildMemberContainer m_member;

	typedef CHARACTER_SET TGuildMemberOnlineContainer;
	TGuildMemberOnlineContainer m_memberOnline;

	typedef std::set<DWORD> TGuildMemberP2POnlineContainer;
	TGuildMemberP2POnlineContainer m_memberP2POnline;

	void LoadGuildData(SQLMsg* pmsg);
	void LoadGuildGradeData(SQLMsg* pmsg);
	void LoadGuildMemberData(SQLMsg* pmsg);

	void __P2PUpdateGrade(SQLMsg* pmsg);

	typedef std::map<DWORD, TGuildWar> TEnemyGuildContainer;
	TEnemyGuildContainer m_EnemyGuild;

	std::map<DWORD, DWORD> m_mapGuildWarEndTime;

	bool abSkillUsable[GUILD_SKILL_COUNT];

	// GUILD_JOIN_BUG_FIX
	/// 길드 가입을 할 수 없을 경우의 에러코드.
	enum GuildJoinErrCode
	{
		GERR_NONE = 0, ///< 처리성공
		GERR_WITHDRAWPENALTY, ///< 탈퇴후 가입가능한 시간이 지나지 않음
		GERR_COMMISSIONPENALTY, ///< 해산후 가입가능한 시간이 지나지 않음
		GERR_ALREADYJOIN, ///< 길드가입 대상 캐릭터가 이미 길드에 가입해 있음
		GERR_GUILDISFULL, ///< 길드인원 제한 초과
		GERR_GUILD_IS_IN_WAR, ///< 길드가 현재 전쟁중
		GERR_INVITE_LIMIT, ///< 길드원 가입 제한 상태
		GERR_MAX ///< Error code 최고치. 이 앞에 Error code 를 추가한다.
	};

	/// 길드에 가입 가능한 조건을 검사한다.
	/**
	* @param [in] pchInvitee 초대받는 character
	* @return GuildJoinErrCode
	**/
	GuildJoinErrCode VerifyGuildJoinableCondition(const LPCHARACTER pchInvitee);

	typedef std::map< DWORD, LPEVENT > EventMap;
	EventMap m_GuildInviteEventMap; ///< 길드 초청 Event map. key: 초대받은 캐릭터의 PID
	// END_OF_GUILD_JOIN_BUG_FIX

protected:
	int m_guildPostCommentPulse;
};

#endif // __INC_GUILD_H__
