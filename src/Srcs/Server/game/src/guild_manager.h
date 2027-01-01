#ifndef __INC_GUILD_MANAGER_H__
#define __INC_GUILD_MANAGER_H__

class CGuild;
struct TGuildCreateParameter;

#define GUILD_SYMBOL_FILENAME "guild_symbol.tga"

class CGuildWarReserveForGame
{
public:
	TGuildWarReserve data;
	std::map<std::string, std::pair<DWORD, DWORD>> mapBet;
};

class CGuildManager : public singleton<CGuildManager>
{
public:
	CGuildManager();
	virtual ~CGuildManager();

	DWORD CreateGuild(TGuildCreateParameter& gcp);
	CGuild* FindGuild(DWORD guild_id);
	CGuild* FindGuildByName(const std::string guild_name);
	void LoadGuild(DWORD guild_id);
	CGuild* TouchGuild(DWORD guild_id);
	void DisbandGuild(DWORD guild_id);

	void Initialize();

	void Link(DWORD pid, CGuild* guild);
	void Unlink(DWORD pid);
	CGuild* GetLinkedGuild(DWORD pid);

	void LoginMember(LPCHARACTER ch);
	void P2PLoginMember(DWORD pid);
	void P2PLogoutMember(DWORD pid);

	void SkillRecharge();

	void ShowGuildWarList(LPCHARACTER ch);
	void SendGuildWar(LPCHARACTER ch);

	void RequestEndWar(DWORD guild_id1, DWORD guild_id2);
	void RequestCancelWar(DWORD guild_id1, DWORD guild_id2);
	void RequestWarOver(DWORD dwGuild1, DWORD dwGuild2, DWORD dwGuildWinner, long lReward);

	void DeclareWar(DWORD guild_id1, DWORD guild_id2, BYTE bType
#if defined(__GUILD_WAR_EXTEND__)
		, BYTE bWinType, BYTE bScoreType, BYTE bTimeType
#endif
	);
	void RefuseWar(DWORD guild_id1, DWORD guild_id2);
	void StartWar(DWORD guild_id1, DWORD guild_id2);
	void WaitStartWar(DWORD guild_id1, DWORD guild_id2);
	void WarOver(DWORD guild_id1, DWORD guild_id2, bool bDraw);
	void CancelWar(DWORD guild_id1, DWORD guild_id2);
	bool EndWar(DWORD guild_id1, DWORD guild_id2);
	void ReserveWar(DWORD dwGuild1, DWORD dwGuild2, BYTE bType);

	void ReserveWarAdd(TGuildWarReserve* p);
	void ReserveWarDelete(DWORD dwID);
	std::vector<CGuildWarReserveForGame*>& GetReserveWarRef();
	void ReserveWarBet(TPacketGDGuildWarBet* p);
	bool IsBet(DWORD dwID, const char* c_pszLogin);

	void StopAllGuildWar();

	void Kill(LPCHARACTER killer, LPCHARACTER victim);

	int GetRank(CGuild* g);
	// void GetHighRankString(DWORD dwMyGuild, char * buffer);
	// void GetAroundRankString(DWORD dwMyGuild, char * buffer);
	void GetHighRankString(DWORD dwMyGuild
#if defined(__GUILD_WAR_EXTEND__)
		, BYTE bWarType
#endif
		, char* buffer, size_t buflen
	);
	void GetAroundRankString(DWORD dwMyGuild
#if defined(__GUILD_WAR_EXTEND__)
		, BYTE bWarType
#endif
		, char* buffer, size_t buflen
	);

#if defined(__GUILD_RANKING__)
	void SendGuildRanking(LPCHARACTER pChar, DWORD dwPage = 0, BYTE byType = RANKING_INFO_ALL, BYTE bEmpire = 0, const char* c_szGuildName = NULL, bool bPromote = false);
#endif

	template <typename Func> void for_each_war(Func& f);

	int GetDisbandDelay();
	int GetWithdrawDelay();

	void ChangeMaster(DWORD dwGID);

#if defined(__GUILD_EVENT_FLAG__) || defined(__GUILD_DRAGONLAIR_SYSTEM__)
public:
	void SendGuildEventFlagList(LPCHARACTER pChar);

	void RequestSetEventFlag(DWORD dwGuildID, const std::string& strFlagName, long lValue);
	void SetEventFlag(DWORD dwGuildID, const std::string& strFlagName, long lValue);
	long GetEventFlag(DWORD dwGuildID, const std::string& strFlagName);

private:
	typedef std::map<std::string, long> TEventFlagMap;
	typedef std::map<DWORD, TEventFlagMap> TGuildEventFlagMap;
	TGuildEventFlagMap m_mapGuildEventFlag;
#endif

#if defined(__GUILDRENEWAL_SYSTEM__)
public:
	bool HasGradeAuth(LPCHARACTER ch, BYTE auth);
#endif

private:
	typedef std::map<DWORD, CGuild*> TGuildMap;
	TGuildMap m_mapGuild;

	typedef std::set<std::pair<DWORD, DWORD>> TGuildWarContainer;
	TGuildWarContainer m_GuildWar;

	typedef std::map<std::pair<DWORD, DWORD>, DWORD> TGuildWarEndTimeContainer;
	TGuildWarEndTimeContainer m_GuildWarEndTime;

	TGuildMap m_map_pkGuildByPID;

	std::map<DWORD, CGuildWarReserveForGame*> m_map_kReserveWar;
	std::vector<CGuildWarReserveForGame*> m_vec_kReserveWar;

	friend class CGuild;
};

template <typename Func> void CGuildManager::for_each_war(Func& f)
{
	for (auto it = m_GuildWar.begin(); it != m_GuildWar.end(); ++it)
	{
		f(it->first, it->second);
	}
}

extern void SendGuildWarScore(DWORD dwGuild, DWORD dwGuildOpp, int iDelta, int iBetScoreDelta = 0);

#endif // __INC_GUILD_MANAGER_H__
