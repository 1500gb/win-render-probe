#include "stdafx.h"

#include "questlua.h"
#include "questmanager.h"
#include "desc_client.h"
#include "char.h"
#include "char_manager.h"
#include "utils.h"
#include "guild.h"
#include "guild_manager.h"

#undef sys_err
#define sys_err(fmt, ...) quest::CQuestManager::instance().QuestError(__FUNCTION__, __LINE__, fmt, ##__VA_ARGS__)

namespace quest
{
	//
	// "guild" Lua functions
	//
	int guild_around_ranking_string(lua_State* L)
	{
#if defined(__GUILD_WAR_EXTEND__)
		if (!lua_isnumber(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}
#endif

		CQuestManager& q = CQuestManager::instance();
		LPCHARACTER ch = q.GetCurrentCharacterPtr();
		if (!ch->GetGuild())
			lua_pushstring(L, "");
		else
		{
			char szBuf[4096 + 1];
#if defined(__GUILD_WAR_EXTEND__)
			CGuildManager::instance().GetAroundRankString(ch->GetGuild()->GetID(), (BYTE)lua_tonumber(L, 1), szBuf, sizeof(szBuf));
#else
			CGuildManager::instance().GetAroundRankString(ch->GetGuild()->GetID(), szBuf, sizeof(szBuf));
#endif
			lua_pushstring(L, szBuf);
		}
		return 1;
	}

	int guild_high_ranking_string(lua_State* L)
	{
#if defined(__GUILD_WAR_EXTEND__)
		if (!lua_isnumber(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}
#endif

		CQuestManager& q = CQuestManager::instance();
		LPCHARACTER ch = q.GetCurrentCharacterPtr();
		DWORD dwMyGuild = 0;
		if (ch->GetGuild())
			dwMyGuild = ch->GetGuild()->GetID();

		char szBuf[4096 + 1];
#if defined(__GUILD_WAR_EXTEND__)
		CGuildManager::instance().GetHighRankString(dwMyGuild, (BYTE)lua_tonumber(L, 1), szBuf, sizeof(szBuf));
#else
		CGuildManager::instance().GetHighRankString(dwMyGuild, szBuf, sizeof(szBuf));
#endif
		lua_pushstring(L, szBuf);
		return 1;
	}

	int guild_get_ladder_point(lua_State* L)
	{
		CQuestManager& q = CQuestManager::instance();
		LPCHARACTER ch = q.GetCurrentCharacterPtr();
		if (!ch->GetGuild())
		{
			lua_pushnumber(L, -1);
		}
		else
		{
			lua_pushnumber(L, ch->GetGuild()->GetLadderPoint());
		}
		return 1;
	}

	int guild_get_rank(lua_State* L)
	{
		CQuestManager& q = CQuestManager::instance();
		LPCHARACTER ch = q.GetCurrentCharacterPtr();

		if (!ch->GetGuild())
		{
			lua_pushnumber(L, -1);
		}
		else
		{
			lua_pushnumber(L, CGuildManager::instance().GetRank(ch->GetGuild()));
		}
		return 1;
	}

	int guild_is_war(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();

		if (ch->GetGuild() && ch->GetGuild()->UnderWar((DWORD)lua_tonumber(L, 1)))
			lua_pushboolean(L, true);
		else
			lua_pushboolean(L, false);

		return 1;
	}

	int guild_name(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}

		CGuild* pkGuild = CGuildManager::instance().FindGuild((DWORD)lua_tonumber(L, 1));

		if (pkGuild)
			lua_pushstring(L, pkGuild->GetName());
		else
			lua_pushstring(L, "");

		return 1;
	}

	int guild_level(lua_State* L)
	{
		luaL_checknumber(L, 1);

		CGuild* pkGuild = CGuildManager::instance().FindGuild((DWORD)lua_tonumber(L, 1));

		if (pkGuild)
			lua_pushnumber(L, pkGuild->GetLevel());
		else
			lua_pushnumber(L, 0);

		return 1;
	}

	int guild_war_enter(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}

		CQuestManager& q = CQuestManager::instance();
		LPCHARACTER ch = q.GetCurrentCharacterPtr();

		if (ch->GetGuild())
			ch->GetGuild()->GuildWarEntryAccept((DWORD)lua_tonumber(L, 1), ch);

		return 0;
	}

	int guild_get_any_war(lua_State* L)
	{
		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();

		if (ch->GetGuild())
			lua_pushnumber(L, ch->GetGuild()->UnderAnyWar());
		else
			lua_pushnumber(L, 0);

		return 1;
	}

	int guild_get_name(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			lua_pushstring(L, "");
			return 1;
		}

		CGuild* pkGuild = CGuildManager::instance().FindGuild((DWORD)lua_tonumber(L, 1));

		if (pkGuild)
			lua_pushstring(L, pkGuild->GetName());
		else
			lua_pushstring(L, "");

		return 1;
	}

	int guild_war_bet(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();

		TPacketGDGuildWarBet p;

		p.dwWarID = (DWORD)lua_tonumber(L, 1);
		strlcpy(p.szLogin, ch->GetDesc()->GetAccountTable().login, sizeof(p.szLogin));
		p.dwGuild = (DWORD)lua_tonumber(L, 2);
		p.dwGold = (DWORD)lua_tonumber(L, 3);

		sys_log(0, "GUILD_WAR_BET: %s login %s war_id %u guild %u gold %u",
			ch->GetName(), p.szLogin, p.dwWarID, p.dwGuild, p.dwGold);

		db_clientdesc->DBPacket(HEADER_GD_GUILD_WAR_BET, 0, &p, sizeof(p));
		return 0;
	}

	int guild_is_bet(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			sys_err("invalid argument");
			lua_pushboolean(L, true);
			return 1;
		}

		bool bBet = CGuildManager::instance().IsBet((DWORD)lua_tonumber(L, 1),
			CQuestManager::instance().GetCurrentCharacterPtr()->GetDesc()->GetAccountTable().login);

		lua_pushboolean(L, bBet);
		return 1;
	}

	int guild_get_warp_war_list(lua_State* L)
	{
		FBuildLuaGuildWarList f(L);
		CGuildManager::instance().for_each_war(f);
		return 1;
	}

	int guild_get_reserve_war_table(lua_State* L)
	{
		std::vector<CGuildWarReserveForGame*>& con = CGuildManager::instance().GetReserveWarRef();

		int i = 0;
		std::vector<CGuildWarReserveForGame*>::iterator it = con.begin();

		sys_log(0, "con.size(): %d", con.size());

		// stack : table1
		lua_newtable(L);

		while (it != con.end())
		{
			TGuildWarReserve* p = &(*(it++))->data;

			if (p->bType != GUILD_WAR_TYPE_BATTLE)
				continue;

			lua_newtable(L);

			sys_log(0, "con.size(): %u %u %u handi %d", p->dwID, p->dwGuildFrom, p->dwGuildTo, p->lHandicap);

			// stack : table1 table2
			lua_pushnumber(L, p->dwID);
			// stack : table1 table2 dwID
			lua_rawseti(L, -2, 1);

			// stack : table1 table2
			if (p->lPowerFrom > p->lPowerTo)
				lua_pushnumber(L, p->dwGuildFrom);
			else
				lua_pushnumber(L, p->dwGuildTo);
			// stack : table1 table2 guildfrom
			lua_rawseti(L, -2, 2);

			// stack : table1 table2
			if (p->lPowerFrom > p->lPowerTo)
				lua_pushnumber(L, p->dwGuildTo);
			else
				lua_pushnumber(L, p->dwGuildFrom);
			// stack : table1 table2 guildto
			lua_rawseti(L, -2, 3);

			lua_pushnumber(L, p->lHandicap);
			lua_rawseti(L, -2, 4);

			// stack : table1 table2
			lua_rawseti(L, -2, ++i);
		}

		return 1;
	}

	int guild_get_member_count(lua_State* L)
	{
		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();

		if (ch == NULL)
		{
			lua_pushnumber(L, 0);
			return 1;
		}

		CGuild* pGuild = ch->GetGuild();

		if (pGuild == NULL)
		{
			lua_pushnumber(L, 0);
			return 1;
		}

		lua_pushnumber(L, pGuild->GetMemberCount());

		return 1;
	}

	int guild_change_master(lua_State* L)
	{
		// 리턴값
		// 0 : 입력한 이름이 잘못되었음 ( 문자열이 아님 )
		// 1 : 길드장이 아님
		// 2 : 지정한 이름의 길드원이 없음
		// 3 : 요청 성공
		// 4 : 길드가 없음

		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();

		CGuild* pGuild = ch->GetGuild();

		if (pGuild != NULL)
		{
			if (pGuild->GetMasterPID() == ch->GetPlayerID())
			{
				if (lua_isstring(L, 1) == false)
				{
					lua_pushnumber(L, 0);
				}
				else
				{
					bool ret = pGuild->ChangeMasterTo(pGuild->GetMemberPID(lua_tostring(L, 1)));

					lua_pushnumber(L, ret == false ? 2 : 3);
				}
			}
			else
			{
				lua_pushnumber(L, 1);
			}
		}
		else
		{
			lua_pushnumber(L, 4);
		}

		return 1;
	}

	int guild_change_master_with_limit(lua_State* L)
	{
		// 인자
		// arg0 : 새 길드장 이름
		// arg1 : 새 길드장 레벨 제한
		// arg2 : resign_limit 제한 시간
		// arg3 : be_other_leader 제한 시간
		// arg4 : be_other_member 제한 시간
		// arg5 : 캐시템인가 아닌가
		//
		// 리턴값
		// 0 : 입력한 이름이 잘못되었음 ( 문자열이 아님 )
		// 1 : 길드장이 아님
		// 2 : 지정한 이름의 길드원이 없음
		// 3 : 요청 성공
		// 4 : 길드가 없음
		// 5 : 지정한 이름이 온라인이 아님
		// 6 : 지정한 캐릭터 레벨이 기준레벨보다 낮음
		// 7 : 새 길드장이 be_other_leader 제한에 걸림

		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();

		CGuild* pGuild = ch->GetGuild();

		if (pGuild != NULL)
		{
			if (pGuild->GetMasterPID() == ch->GetPlayerID())
			{
				if (lua_isstring(L, 1) == false)
				{
					lua_pushnumber(L, 0);
				}
				else
				{
					LPCHARACTER pNewMaster = CHARACTER_MANAGER::instance().FindPC(lua_tostring(L, 1));

					if (pNewMaster != NULL)
					{
						if (pNewMaster->GetLevel() < lua_tonumber(L, 2))
						{
							lua_pushnumber(L, 6);
						}
						else
						{
							int nBeOtherLeader = pNewMaster->GetQuestFlag("change_guild_master.be_other_leader");
							CQuestManager::instance().GetPC(ch->GetPlayerID());

							if (lua_toboolean(L, 6) == true) nBeOtherLeader = 0;

							if (nBeOtherLeader > get_global_time())
							{
								lua_pushnumber(L, 7);
							}
							else
							{
								bool ret = pGuild->ChangeMasterTo(pGuild->GetMemberPID(lua_tostring(L, 1)));

								if (ret == false)
								{
									lua_pushnumber(L, 2);
								}
								else
								{
									lua_pushnumber(L, 3);

									pNewMaster->SetQuestFlag("change_guild_master.be_other_leader", 0);
									pNewMaster->SetQuestFlag("change_guild_master.be_other_member", 0);
									pNewMaster->SetQuestFlag("change_guild_master.resign_limit", (int)lua_tonumber(L, 3));

									ch->SetQuestFlag("change_guild_master.be_other_leader", (int)lua_tonumber(L, 4));
									ch->SetQuestFlag("change_guild_master.be_other_member", (int)lua_tonumber(L, 5));
									ch->SetQuestFlag("change_guild_master.resign_limit", 0);
								}
							}
						}
					}
					else
					{
						lua_pushnumber(L, 5);
					}
				}
			}
			else
			{
				lua_pushnumber(L, 1);
			}
		}
		else
		{
			lua_pushnumber(L, 4);
		}

		return 1;
	}

#if defined(__GUILD_BANK_GOLD__)
	int guild_get_gold(lua_State* L)
	{
		LPCHARACTER ch = CQuestManager::Instance().GetCurrentCharacterPtr();
		CGuild* guild = ch ? ch->GetGuild() : NULL;

		lua_pushnumber(L, guild ? guild->GetGuildMoney() : 0);
		return 1;
	}

	int guild_bank_deposit(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();
		if (ch && ch->GetGuild())
			ch->GetGuild()->RequestDepositMoney(ch, (int)lua_tonumber(L, 1));

		return 0;
	}

	int guild_bank_withdraw(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isboolean(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();
		if (ch && ch->GetGuild())
			ch->GetGuild()->RequestWithdrawMoney(ch, (int)lua_tonumber(L, 1), lua_toboolean(L, 2));

		return 0;
	}
#endif

#if defined(__GUILDRENEWAL_SYSTEM__) || defined(__GUILD_DRAGONLAIR_SYSTEM__)
	int guild_is_general(lua_State* L)
	{
		LPCHARACTER ch = CQuestManager::Instance().GetCurrentCharacterPtr();
		LPGUILD guild = ch ? ch->GetGuild() : NULL;
		lua_pushboolean(L, guild && guild->IsGeneralMember(ch->GetPlayerID()));
		return 1;
	}

	int guild_is_leader(lua_State* L)
	{
		LPCHARACTER ch = CQuestManager::Instance().GetCurrentCharacterPtr();
		LPGUILD guild = ch ? ch->GetGuild() : NULL;
		lua_pushboolean(L, guild && guild->IsLeaderMember(ch->GetPlayerID()));
		return 1;
	}

	int guild_get_near_count(lua_State* L)
	{
		LPCHARACTER ch = CQuestManager::Instance().GetCurrentCharacterPtr();

		if (ch && ch->GetGuild())
			lua_pushnumber(L, ch->GetGuild()->GetNearMemberCount(ch));
		else
			lua_pushnumber(L, 0);

		return 1;
	}

	int guild_chat(lua_State* L)
	{
		if (!lua_isstring(L, 1))
			return 0;

		CQuestManager& rkQuestMgr = CQuestManager::instance();
		LPCHARACTER pkChar = rkQuestMgr.GetCurrentCharacterPtr();
		if (!pkChar)
			return 0;

		LPGUILD pkGuild = pkChar->GetGuild();
		if (!pkGuild)
			return 0;

		pkGuild->P2PChat(lua_tostring(L, 1));
		return 0;
	}

	int guild_give_exp(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPCHARACTER ch = CQuestManager::Instance().GetCurrentCharacterPtr();
		if (!ch)
			return 0;

		LPGUILD guild = ch->GetGuild();
		if (!guild)
			return 0;

		int amount = (int)lua_tonumber(L, 1);
		if (amount <= 0)
			return 0;

		guild->GiveExp(amount);
		return 0;
	}
#endif

#if defined(__GUILD_EVENT_FLAG__) || defined(__GUILD_DRAGONLAIR_SYSTEM__)
	int guild_set_event_flag(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isnumber(L, 2))
			return 0;

		LPCHARACTER pChar = CQuestManager::instance().GetCurrentCharacterPtr();
		if (pChar && pChar->GetGuild())
			CGuildManager::instance().RequestSetEventFlag(pChar->GetGuild()->GetID(), lua_tostring(L, 1), static_cast<long>(lua_tonumber(L, 2)));

		return 0;
	}

	int guild_get_event_flag(lua_State* L)
	{
		if (!lua_isstring(L, 1))
			return 0;

		LPCHARACTER pChar = CQuestManager::instance().GetCurrentCharacterPtr();
		if (pChar && pChar->GetGuild())
			lua_pushnumber(L, CGuildManager::instance().GetEventFlag(pChar->GetGuild()->GetID(), lua_tostring(L, 1)));
		else
			lua_pushnumber(L, 0);

		return 1;
	}
#endif

	void RegisterGuildFunctionTable()
	{
		luaL_reg guild_functions[] =
		{
			{ "get_rank", guild_get_rank },
			{ "get_ladder_point", guild_get_ladder_point },
			{ "high_ranking_string", guild_high_ranking_string },
			{ "around_ranking_string", guild_around_ranking_string },
			{ "name", guild_name },
			{ "level", guild_level },
			{ "is_war", guild_is_war },
			{ "war_enter", guild_war_enter },
			{ "get_any_war", guild_get_any_war },
			{ "get_reserve_war_table", guild_get_reserve_war_table },
			{ "get_name", guild_get_name },
			{ "war_bet", guild_war_bet },
			{ "is_bet", guild_is_bet },
			{ "get_warp_war_list", guild_get_warp_war_list },
			{ "get_member_count", guild_get_member_count },
			{ "change_master", guild_change_master },
			{ "change_master_with_limit", guild_change_master_with_limit },
#if defined(__GUILD_BANK_GOLD__)
			{ "get_gold", guild_get_gold },
			{ "bank_deposit", guild_bank_deposit },
			{ "bank_withdraw", guild_bank_withdraw },
#endif
#if  defined(__GUILDRENEWAL_SYSTEM__) || defined(__GUILD_DRAGONLAIR_SYSTEM__)
			{ "is_general", guild_is_general },
			{ "is_leader", guild_is_leader },
			{ "get_near_count", guild_get_near_count },
			{ "chat", guild_chat },
			{ "give_exp", guild_give_exp },
#endif
#if defined(__GUILD_EVENT_FLAG__) || defined(__GUILD_DRAGONLAIR_SYSTEM__)
			{ "set_event_flag", guild_set_event_flag },
			{ "get_event_flag", guild_get_event_flag },
#endif
			{ NULL, NULL }
		};

		CQuestManager::instance().AddLuaFunctionTable("guild", guild_functions);
	}
}
