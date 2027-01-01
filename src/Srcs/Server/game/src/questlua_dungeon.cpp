#include "stdafx.h"
#include "constants.h"
#include "questmanager.h"
#include "questlua.h"
#include "dungeon.h"
#include "char.h"
#include "party.h"
#include "buffer_manager.h"
#include "char_manager.h"
#include "packet.h"
#include "desc_client.h"
#include "desc_manager.h"

#include "config.h"
#include "db.h"
#include "p2p.h"

#undef sys_err
#define sys_err(fmt, ...) quest::CQuestManager::instance().QuestError(__FUNCTION__, __LINE__, fmt, ##__VA_ARGS__)

template <class Func> Func CDungeon::ForEachMember(Func f)
{
	CHARACTER_SET::iterator it = m_set_pkCharacter.begin();
	for (; it != m_set_pkCharacter.end(); ++it)
	{
		sys_log(0, "Dungeon ForEachMember %s", (*it)->GetName());
		f(*it);
	}
	return f;
}

namespace quest
{
	//
	// "dungeon" lua functions
	//
	int dungeon_notice(lua_State* L)
	{
		if (!lua_isstring(L, 1))
			return 0;

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->Notice(lua_tostring(L, 1));

		return 0;
	}

	int dungeon_mission_msg(lua_State* L)
	{
		if (!lua_isstring(L, 1))
			return 0;

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->MissionMessage(lua_tostring(L, 1));

		return 0;
	}

	int dungeon_sub_mission_msg(lua_State* L)
	{
		if (!lua_isstring(L, 1))
			return 0;

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->SubMissionMessage(lua_tostring(L, 1));

		return 0;
	}

	int dungeon_clear_mission_msg(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->MissionMessage("");

		return 0;
	}

	int dungeon_set_quest_flag(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isnumber(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		CQuestManager& q = CQuestManager::instance();

		LPCHARACTER ch = q.GetCurrentCharacterPtr();
		if (!ch)
			return 0;

		LPDUNGEON pDungeon = q.GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		FSetQuestFlag f;
		f.flagname = q.GetCurrentPC()->GetCurrentQuestName() + "." + lua_tostring(L, 1);
		f.value = (int)rint(lua_tonumber(L, 2));

		pDungeon->ForEachMember(f);
		return 0;
	}

	int dungeon_set_flag(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isnumber(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			sys_err("no dungeon");
			return 0;
		}

		const char* sz = lua_tostring(L, 1);
		int value = (int)lua_tonumber(L, 2);
		pDungeon->SetFlag(sz, value);

		return 0;
	}

	int dungeon_get_flag(lua_State* L)
	{
		if (!lua_isstring(L, 1))
		{
			sys_err("invalid argument");
			lua_pushnumber(L, 0);
			return 1;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			sys_err("no dungeon");
			lua_pushnumber(L, 0);
			return 1;
		}

		const char* sz = lua_tostring(L, 1);
		lua_pushnumber(L, pDungeon->GetFlag(sz));
		return 1;
	}

	int dungeon_get_flag_from_map_index(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isnumber(L, 2))
		{
			sys_err("invalid argument");
			lua_pushnumber(L, 0);
			return 1;
		}

		long lMapIndex = (long)lua_tonumber(L, 2);

		LPDUNGEON pDungeon = CDungeonManager::instance().FindByMapIndex(lMapIndex);
		if (!pDungeon)
		{
			sys_err("no dungeon for map index %ld", lMapIndex);
			lua_pushnumber(L, 0);
			return 1;
		}

		const char* sz = lua_tostring(L, 1);
		lua_pushnumber(L, pDungeon->GetFlag(sz));
		return 1;
	}

	int dungeon_get_map_index(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			sys_err("no dungeon");
			lua_pushnumber(L, 0);
			return 1;
		}

		lua_pushnumber(L, pDungeon->GetMapIndex());
		return 1;
	}

	int dungeon_regen_file(lua_State* L)
	{
		if (!lua_isstring(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->SpawnRegen(lua_tostring(L, 1));

		return 0;
	}

	int dungeon_set_regen_file(lua_State* L)
	{
		if (!lua_isstring(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->SpawnRegen(lua_tostring(L, 1), false);

		return 0;
	}

	int dungeon_clear_regen(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->ClearRegen();
		return 0;
	}

	int dungeon_check_eliminated(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->CheckEliminated();
		return 0;
	}

	int dungeon_set_exit_all_at_eliminate(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->SetExitAllAtEliminate((long)lua_tonumber(L, 1));

		return 0;
	}

	int dungeon_set_warp_at_eliminate(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			sys_err("wrong time");
			return 0;
		}

		if (!lua_isnumber(L, 2))
		{
			sys_err("wrong map index");
			return 0;
		}

		if (!lua_isnumber(L, 3))
		{
			sys_err("wrong X");
			return 0;
		}

		if (!lua_isnumber(L, 4))
		{
			sys_err("wrong Y");
			return 0;
		}

		const char* c_pszRegenFile = NULL;
		if (lua_gettop(L) >= 5)
			c_pszRegenFile = lua_tostring(L, 5);

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
		{
			pDungeon->SetWarpAtEliminate((long)lua_tonumber(L, 1),
				(long)lua_tonumber(L, 2),
				(long)lua_tonumber(L, 3),
				(long)lua_tonumber(L, 4),
				c_pszRegenFile);
		}
		else
			sys_err("cannot find dungeon");

		return 0;
	}

	int dungeon_new_jump(lua_State* L)
	{
		if (lua_gettop(L) < 3)
		{
			sys_err("not enough argument");
			return 0;
		}

		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3))
		{
			sys_err("invalid argument");
			return 0;
		}

		long lMapIndex = (long)lua_tonumber(L, 1);

		LPDUNGEON pDungeon = CDungeonManager::instance().Create(lMapIndex);
		if (!pDungeon)
		{
			sys_err("cannot create dungeon %d", lMapIndex);
			return 0;
		}

		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();
		if (!ch)
			return 0;

		ch->WarpSet((int)lua_tonumber(L, 2), (int)lua_tonumber(L, 3), pDungeon->GetMapIndex());
		return 0;
	}

	int dungeon_new_jump_all(lua_State* L)
	{
		if (lua_gettop(L) < 3 || !lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3))
		{
			sys_err("not enough argument");
			return 0;
		}

		long lMapIndex = (long)lua_tonumber(L, 1);

		LPDUNGEON pDungeon = CDungeonManager::instance().Create(lMapIndex);
		if (!pDungeon)
		{
			sys_err("cannot create dungeon %d", lMapIndex);
			return 0;
		}

		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();
		if (!ch)
			return 0;

		pDungeon->JumpAll(ch->GetMapIndex(), (int)lua_tonumber(L, 2), (int)lua_tonumber(L, 3));
		return 0;
	}

	int dungeon_new_jump_party(lua_State* L)
	{
		if (lua_gettop(L) < 3 || !lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3))
		{
			sys_err("not enough argument");
			return 0;
		}

		long lMapIndex = (long)lua_tonumber(L, 1);

		LPDUNGEON pDungeon = CDungeonManager::instance().Create(lMapIndex);
		if (!pDungeon)
		{
			sys_err("cannot create dungeon %d", lMapIndex);
			return 0;
		}

		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();
		if (ch->GetParty() == NULL)
		{
			sys_err("cannot go to dungeon alone.");
			return 0;
		}

		pDungeon->JumpParty(ch->GetParty(), ch->GetMapIndex(), (int)lua_tonumber(L, 2), (int)lua_tonumber(L, 3));
		return 0;
	}

	int dungeon_jump_all(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		int x = (int)lua_tonumber(L, 1);
		int y = (int)lua_tonumber(L, 2);

		pDungeon->JumpAll(pDungeon->GetMapIndex(), x, y);
		return 0;
	}

	int dungeon_warp_all(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		int x = (int)lua_tonumber(L, 1);
		int y = (int)lua_tonumber(L, 2);

		pDungeon->WarpAll(pDungeon->GetMapIndex(), x, y);
		return 0;
	}

	int dungeon_get_kill_stone_count(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			lua_pushnumber(L, 0);
			return 1;
		}

		lua_pushnumber(L, pDungeon->GetKillStoneCount());
		return 1;
	}

	int dungeon_get_kill_mob_count(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			lua_pushnumber(L, 0);
			return 1;
		}

		lua_pushnumber(L, pDungeon->GetKillMobCount());
		return 1;
	}

	int dungeon_is_use_potion(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			lua_pushboolean(L, false);
			return 1;
		}

		lua_pushboolean(L, pDungeon->IsUsePotion());
		return 1;
	}

	int dungeon_revived(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			lua_pushboolean(L, false);
			return 1;
		}

		lua_pushboolean(L, pDungeon->IsUseRevive());
		return 1;
	}

	int dungeon_set_dest(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();
		if (!ch)
			return 0;

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		LPPARTY pParty = ch->GetParty();
		if (!pParty)
			return 0;

		long x = (long)lua_tonumber(L, 1);
		long y = (long)lua_tonumber(L, 2);

		pDungeon->SendDestPositionToParty(pParty, x, y);
		return 0;
	}

	int dungeon_unique_set_maxhp(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isnumber(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* key = lua_tostring(L, 1);
		int max_hp = (int)lua_tonumber(L, 2);

		pDungeon->UniqueSetMaxHP(key, max_hp);
		return 0;
	}

	int dungeon_unique_set_hp(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isnumber(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* key = lua_tostring(L, 1);
		int hp = (int)lua_tonumber(L, 2);

		pDungeon->UniqueSetHP(key, hp);
		return 0;
	}

	int dungeon_unique_set_def_grade(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isnumber(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* key = lua_tostring(L, 1);
		int grade = (int)lua_tonumber(L, 2);

		pDungeon->UniqueSetDefGrade(key, grade);
		return 0;
	}

	int dungeon_unique_get_hp_perc(lua_State* L)
	{
		if (!lua_isstring(L, 1))
		{
			lua_pushnumber(L, 0);
			return 1;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			lua_pushnumber(L, 0);
			return 1;
		}

		const char* key = lua_tostring(L, 1);
		lua_pushnumber(L, pDungeon->GetUniqueHpPerc(key));
		return 1;
	}

	int dungeon_is_unique_dead(lua_State* L)
	{
		if (!lua_isstring(L, 1))
		{
			lua_pushboolean(L, false);
			return 1;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			lua_pushboolean(L, false);
			return 1;
		}

		const char* key = lua_tostring(L, 1);
		lua_pushboolean(L, pDungeon->IsUniqueDead(key));
		return 1;
	}

	int dungeon_purge_unique(lua_State* L)
	{
		if (!lua_isstring(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* key = lua_tostring(L, 1);

		sys_log(0, "QUEST_DUNGEON_PURGE_UNIQUE %s", key);

		pDungeon->PurgeUnique(key);
		return 0;
	}

	struct FPurgeArea
	{
		int x1, y1, x2, y2;
		LPCHARACTER ExceptChar;

		FPurgeArea(int a, int b, int c, int d, LPCHARACTER ch)
			: x1(a), y1(b), x2(c), y2(d), ExceptChar(ch)
		{
		}

		void operator()(LPENTITY ent)
		{
			if (!ent->IsType(ENTITY_CHARACTER))
				return;

			LPCHARACTER ch = static_cast<LPCHARACTER>(ent);
			if (ch == ExceptChar)
				return;

			if (!(ch->IsMonster() || ch->IsStone()))
				return;

#if defined(__PET_SYSTEM__)
			if (ch->IsPet())
				return;
#endif

			long x = ch->GetX();
			long y = ch->GetY();

			if (x < x1 || x > x2 || y < y1 || y > y2)
				return;

			M2_DESTROY_CHARACTER(ch);
		}
	};

	int dungeon_purge_area(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3) || !lua_isnumber(L, 4))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			sys_err("no dungeon");
			return 0;
		}

		int x1 = (int)lua_tonumber(L, 1);
		int y1 = (int)lua_tonumber(L, 2);
		int x2 = (int)lua_tonumber(L, 3);
		int y2 = (int)lua_tonumber(L, 4);

		int map_index = pDungeon->GetMapIndex();
		if (map_index == 0)
		{
			sys_err("dungeon_purge_area: cannot get a map index with (%d, %d)", x1, y1);
			return 0;
		}

		LPSECTREE_MAP pSectree = SECTREE_MANAGER::instance().GetMap(map_index);
		if (!pSectree)
		{
			sys_err("cannot find map by index %d", map_index);
			return 0;
		}

		LPCHARACTER npc = CQuestManager::instance().GetCurrentNPCCharacterPtr();
		if (!npc)
			return 0;

		sys_log(0, "QUEST_DUNGEON_PURGE_AREA");

		FPurgeArea func(x1, y1, x2, y2, npc);
		pSectree->for_each(func);

		return 0;
	}

	int dungeon_kill_unique(lua_State* L)
	{
		if (!lua_isstring(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* key = lua_tostring(L, 1);

		sys_log(0, "QUEST_DUNGEON_KILL_UNIQUE %s", key);

		pDungeon->KillUnique(key);
		return 0;
	}

	int dungeon_spawn_stone_door(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isstring(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* key = lua_tostring(L, 1);
		const char* pos = lua_tostring(L, 2);

		sys_log(0, "QUEST_DUNGEON_SPAWN_STONE_DOOR %s %s", key, pos);

		pDungeon->SpawnStoneDoor(key, pos);
		return 0;
	}

	int dungeon_spawn_wooden_door(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isstring(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* key = lua_tostring(L, 1);
		const char* pos = lua_tostring(L, 2);

		sys_log(0, "QUEST_DUNGEON_SPAWN_WOODEN_DOOR %s %s", key, pos);

		pDungeon->SpawnWoodenDoor(key, pos);
		return 0;
	}

	int dungeon_spawn_move_group(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isstring(L, 2) || !lua_isstring(L, 3))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		DWORD vnum = (DWORD)lua_tonumber(L, 1);
		const char* pos_from = lua_tostring(L, 2);
		const char* pos_to = lua_tostring(L, 3);

		sys_log(0, "QUEST_DUNGEON_SPAWN_MOVE_GROUP %u %s %s", vnum, pos_from, pos_to);

		pDungeon->SpawnMoveGroup(vnum, pos_from, pos_to);
		return 0;
	}

	int dungeon_spawn_move_unique(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isnumber(L, 2) || !lua_isstring(L, 3) || !lua_isstring(L, 4))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* key = lua_tostring(L, 1);
		DWORD vnum = (DWORD)lua_tonumber(L, 2);
		const char* pos_from = lua_tostring(L, 3);
		const char* pos_to = lua_tostring(L, 4);

		sys_log(0, "QUEST_DUNGEON_SPAWN_MOVE_UNIQUE %s %u %s %s", key, vnum, pos_from, pos_to);

		pDungeon->SpawnMoveUnique(key, vnum, pos_from, pos_to);
		return 0;
	}

	int dungeon_spawn_unique(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isnumber(L, 2) || !lua_isstring(L, 3))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* name = lua_tostring(L, 1);
		DWORD vnum = (DWORD)lua_tonumber(L, 2);
		const char* pos = lua_tostring(L, 3);

		sys_log(0, "QUEST_DUNGEON_SPAWN_UNIQUE %s %u %s", name, vnum, pos);

		pDungeon->SpawnUnique(name, vnum, pos);
		return 0;
	}

	int dungeon_spawn(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isstring(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		DWORD vnum = (DWORD)lua_tonumber(L, 1);
		const char* pos = lua_tostring(L, 2);

		sys_log(0, "QUEST_DUNGEON_SPAWN %u %s", vnum, pos);

		pDungeon->Spawn(vnum, pos);
		return 0;
	}

	int dungeon_set_unique(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isnumber(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* name = lua_tostring(L, 1);
		DWORD vid = (DWORD)lua_tonumber(L, 2);

		pDungeon->SetUnique(name, vid);
		return 0;
	}

	int dungeon_get_unique_vid(lua_State* L)
	{
		if (!lua_isstring(L, 1))
		{
			lua_pushnumber(L, 0);
			return 1;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			lua_pushnumber(L, 0);
			return 1;
		}

		const char* name = lua_tostring(L, 1);
		lua_pushnumber(L, pDungeon->GetUniqueVID(name));
		return 1;
	}

	int dungeon_spawn_mob(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3))
		{
			sys_err("invalid argument");
			lua_pushnumber(L, 0);
			return 1;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			lua_pushnumber(L, 0);
			return 1;
		}

		DWORD vnum = (DWORD)lua_tonumber(L, 1);
		long x = (long)lua_tonumber(L, 2);
		long y = (long)lua_tonumber(L, 3);
		float radius = lua_isnumber(L, 4) ? (float)lua_tonumber(L, 4) : 0.0f;
		DWORD count = lua_isnumber(L, 5) ? (DWORD)lua_tonumber(L, 5) : 1;

		if (count == 0)
			count = 1;

		sys_log(0, "dungeon_spawn_mob %u %ld %ld", vnum, x, y);

		DWORD vid = 0;

		while (count--)
		{
			long nx = x;
			long ny = y;

			if (radius >= 1.0f)
			{
				float angle = number(0, 999) * M_PI * 2 / 1000.0f;
				float r = number(0, 999) * radius / 1000.0f;

				nx = x + (long)(r * cos(angle));
				ny = y + (long)(r * sin(angle));
			}

			LPCHARACTER ch = pDungeon->SpawnMob(vnum, nx, ny);
			if (ch && vid == 0)
				vid = ch->GetVID();
		}

		lua_pushnumber(L, vid);
		return 1;
	}

	int dungeon_spawn_mob_dir(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3) || !lua_isnumber(L, 4))
		{
			sys_err("invalid argument");
			lua_pushnumber(L, 0);
			return 1;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			lua_pushnumber(L, 0);
			return 1;
		}

		DWORD vnum = (DWORD)lua_tonumber(L, 1);
		long x = (long)lua_tonumber(L, 2);
		long y = (long)lua_tonumber(L, 3);
		BYTE dir = (BYTE)lua_tonumber(L, 4);

		DWORD vid = 0;

		LPCHARACTER ch = pDungeon->SpawnMob(vnum, x, y, dir);
		if (ch && vid == 0)
			vid = ch->GetVID();

		lua_pushnumber(L, vid);
		return 1;
	}

	int dungeon_spawn_mob_ac_dir(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3) || !lua_isnumber(L, 4))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			lua_pushnumber(L, 0);
			return 1;
		}

		DWORD vnum = (DWORD)lua_tonumber(L, 1);
		long x = (long)lua_tonumber(L, 2);
		long y = (long)lua_tonumber(L, 3);
		BYTE dir = (BYTE)lua_tonumber(L, 4);

		DWORD vid = 0;

		LPCHARACTER ch = pDungeon->SpawnMob_ac_dir(vnum, x, y, dir);
		if (ch && vid == 0)
			vid = ch->GetVID();

		lua_pushnumber(L, vid);
		return 1;
	}

	int dungeon_spawn_goto_mob(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3) || !lua_isnumber(L, 4))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		long lFromX = (long)lua_tonumber(L, 1);
		long lFromY = (long)lua_tonumber(L, 2);
		long lToX = (long)lua_tonumber(L, 3);
		long lToY = (long)lua_tonumber(L, 4);

		pDungeon->SpawnGotoMob(lFromX, lFromY, lToX, lToY);
		return 0;
	}

	int dungeon_spawn_name_mob(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3) || !lua_isstring(L, 4))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		DWORD vnum = (DWORD)lua_tonumber(L, 1);
		long x = (long)lua_tonumber(L, 2);
		long y = (long)lua_tonumber(L, 3);
		const char* name = lua_tostring(L, 4);

		pDungeon->SpawnNameMob(vnum, x, y, lua_tostring(L, 4));
		return 0;
	}

	int dungeon_spawn_group(lua_State* L)
	{
		//
		// argument: vnum, x, y, radius, aggressive, count
		//
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3) || !lua_isnumber(L, 4) || !lua_isboolean(L, 5) || !lua_isnumber(L, 6))
		{
			sys_err("invalid argument");
			lua_pushnumber(L, 0);
			return 1;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			lua_pushnumber(L, 0);
			return 1;
		}

		DWORD group_vnum = (DWORD)lua_tonumber(L, 1);
		long local_x = (long)lua_tonumber(L, 2) * 100;
		long local_y = (long)lua_tonumber(L, 3) * 100;
		float radius = (float)lua_tonumber(L, 4) * 100;
		bool aggressive = lua_toboolean(L, 5) != 0;
		DWORD count = (DWORD)lua_tonumber(L, 6);

		DWORD vid = 0;
		LPCHARACTER ch = pDungeon->SpawnGroup(group_vnum, local_x, local_y, radius, aggressive, count);
		if (ch && vid == 0)
			vid = ch->GetVID();

		lua_pushnumber(L, vid);
		return 1;
	}

	int dungeon_join(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
			return 0;

		long lMapIndex = (long)lua_tonumber(L, 1);

		LPDUNGEON pDungeon = CDungeonManager::instance().Create(lMapIndex);
		if (!pDungeon)
			return 0;

		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();
		if (!ch)
			return 0;

		if (ch->GetParty() && ch->GetParty()->GetLeaderPID() == ch->GetPlayerID())
			pDungeon->JoinParty(ch->GetParty());
		else if (!ch->GetParty())
			pDungeon->Join(ch);

		return 0;
	}

	int dungeon_exit(lua_State* L) // 던전에 들어오기 전 위치로 보냄
	{
		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();
		if (ch)
			ch->ExitToSavedLocation();

		return 0;
	}

	int dungeon_exit_all(lua_State* L) // 던전에 있는 모든 사람을 던전에 들어오기 전 위치로 보냄
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->ExitAll();

		return 0;
	}

	struct FSayDungeonByItemGroup
	{
		const CDungeon::ItemGroup* item_group;
		std::string can_enter_ment;
		std::string cant_enter_ment;

		void operator()(LPENTITY ent)
		{
			if (!item_group)
				return;

			if (!ent->IsType(ENTITY_CHARACTER))
				return;

			LPCHARACTER ch = static_cast<LPCHARACTER>(ent);
			if (!ch->IsPC())
				return;

			LPDESC d = ch->GetDesc();
			if (!d)
				return;

			const std::string* message = &cant_enter_ment;
			for (const CDungeon::ItemGroup::value_type& it : *item_group)
			{
				if (ch->CountSpecifyItem(it.first) >= it.second)
				{
					message = &can_enter_ment;
					break;
				}
			}

			struct ::packet_script packet_script;
			TEMP_BUFFER buf;

			packet_script.header = HEADER_GC_SCRIPT;
			packet_script.skin = quest::CQuestManager::QUEST_SKIN_NORMAL;
			packet_script.src_size = static_cast<WORD>(message->size());
			packet_script.size = packet_script.src_size + sizeof(packet_script);

			buf.write(&packet_script, sizeof(packet_script));
			buf.write(message->data(), message->size());

			d->Packet(buf.read_peek(), buf.size());
		}
	};

	int dungeon_say_diff_by_item_group(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isstring(L, 2) || !lua_isstring(L, 3))
		{
			sys_log(0, "invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			sys_err("no dungeon");
			return 0;
		}

		long lMapIndex = pDungeon->GetMapIndex();

		LPSECTREE_MAP pMap = SECTREE_MANAGER::instance().GetMap(lMapIndex);
		if (!pMap)
		{
			sys_err("cannot find map by index %ld", lMapIndex);
			return 0;
		}

		std::string group_name(lua_tostring(L, 1));

		FSayDungeonByItemGroup f;
		f.item_group = pDungeon->GetItemGroup(group_name);
		if (!f.item_group)
		{
			sys_err("invalid item group");
			return 0;
		}

		f.can_enter_ment = lua_tostring(L, 2);
		f.can_enter_ment += "[ENTER][ENTER][ENTER][ENTER][DONE]";

		f.cant_enter_ment = lua_tostring(L, 3);
		f.cant_enter_ment += "[ENTER][ENTER][ENTER][ENTER][DONE]";

		pMap->for_each(f);
		return 0;
	}

	struct FExitDungeonByItemGroup
	{
		const CDungeon::ItemGroup* item_group;

		void operator()(LPENTITY ent)
		{
			if (!item_group)
				return;

			if (!ent->IsType(ENTITY_CHARACTER))
				return;

			LPCHARACTER ch = static_cast<LPCHARACTER>(ent);
			if (!ch->IsPC())
				return;

			for (const CDungeon::ItemGroup::value_type& it : *item_group)
			{
				if (ch->CountSpecifyItem(it.first) >= it.second)
					return;
			}

			ch->ExitToSavedLocation();
		}
	};

	int dungeon_exit_all_by_item_group(lua_State* L) // 특정 아이템 그룹에 속한 아이템이 없는사람은 강퇴
	{
		if (!lua_isstring(L, 1))
		{
			sys_log(0, "invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			sys_err("no dungeon");
			return 0;
		}

		long lMapIndex = pDungeon->GetMapIndex();

		LPSECTREE_MAP pMap = SECTREE_MANAGER::instance().GetMap(lMapIndex);
		if (!pMap)
		{
			sys_err("cannot find map by index %ld", lMapIndex);
			return 0;
		}

		std::string group_name(lua_tostring(L, 1));

		FExitDungeonByItemGroup f;
		f.item_group = pDungeon->GetItemGroup(group_name);
		if (!f.item_group)
		{
			sys_err("invalid item group");
			return 0;
		}

		pMap->for_each(f);
		return 0;
	}

	struct FDeleteItemInItemGroup
	{
		const CDungeon::ItemGroup* item_group;

		void operator()(LPENTITY ent)
		{
			if (!item_group)
				return;

			if (!ent->IsType(ENTITY_CHARACTER))
				return;

			LPCHARACTER ch = static_cast<LPCHARACTER>(ent);
			if (!ch->IsPC())
				return;

			for (const CDungeon::ItemGroup::value_type& it : *item_group)
			{
				if (ch->CountSpecifyItem(it.first) >= it.second)
				{
					ch->RemoveSpecifyItem(it.first, it.second);
					return;
				}
			}
		}
	};

	int dungeon_delete_item_in_item_group_from_all(lua_State* L) // 특정 아이템을 던전 내 pc에게서 삭제.
	{
		if (!lua_isstring(L, 1))
		{
			sys_log(0, "invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			sys_err("no dungeon");
			return 0;
		}

		long lMapIndex = pDungeon->GetMapIndex();

		LPSECTREE_MAP pMap = SECTREE_MANAGER::instance().GetMap(lMapIndex);
		if (!pMap)
		{
			sys_err("cannot find map by index %ld", lMapIndex);
			return 0;
		}

		std::string group_name(lua_tostring(L, 1));

		FDeleteItemInItemGroup f;
		f.item_group = pDungeon->GetItemGroup(group_name);
		if (!f.item_group)
		{
			sys_err("invalid item group");
			return 0;
		}

		pMap->for_each(f);
		return 0;
	}

	int dungeon_kill_all(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->KillAll();

		return 0;
	}

	int dungeon_purge(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->Purge();

		return 0;
	}

	int dungeon_exit_all_to_start_position(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->ExitAllToStartPosition();

		return 0;
	}

	int dungeon_count_monster(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			sys_err("no dungeon");
			lua_pushnumber(L, 0);
			return 1;
		}

		lua_pushnumber(L, pDungeon->CountMonster());
		return 1;
	}

	int dungeon_select(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			CQuestManager::instance().SelectDungeon(NULL);
			lua_pushboolean(L, false);
			return 1;
		}

		LPDUNGEON pDungeon = CDungeonManager::instance().FindByMapIndex((DWORD)lua_tonumber(L, 1));

		CQuestManager::instance().SelectDungeon(pDungeon);
		lua_pushboolean(L, pDungeon != NULL);

		return 1;
	}

	int dungeon_find(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			lua_pushboolean(L, false);
			return 1;
		}

		LPDUNGEON pDungeon = CDungeonManager::instance().FindByMapIndex((DWORD)lua_tonumber(L, 1));
		lua_pushboolean(L, pDungeon != NULL);
		return 1;
	}

	int dungeon_all_near_to(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2))
		{
			lua_pushboolean(L, false);
			return 1;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
		{
			lua_pushboolean(L, false);
			return 1;
		}

		int x = (int)lua_tonumber(L, 1);
		int y = (int)lua_tonumber(L, 2);

		lua_pushboolean(L, pDungeon->IsAllPCNearTo(x, y, 30));
		return 1;
	}

	int dungeon_set_warp_location(lua_State* L)
	{
		if (lua_gettop(L) < 3 || !lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon == NULL)
			return 0;

		FSetWarpLocation f((int)lua_tonumber(L, 1), (int)lua_tonumber(L, 2), (int)lua_tonumber(L, 3));
		pDungeon->ForEachMember(f);

		return 0;
	}

	int dungeon_set_item_group(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isnumber(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		std::string group_name(lua_tostring(L, 1));
		int size = (int)lua_tonumber(L, 2);
		if (size < 0)
			return 0;

		int expected_args = 2 + size * 2;
		if (lua_gettop(L) < expected_args)
		{
			sys_err("not enough argument");
			return 0;
		}

		CDungeon::ItemGroup item_group;
		item_group.reserve(size);

		for (int i = 0; i < size; ++i)
		{
			int vnum = i * 2 + 3;
			int count = i * 2 + 4;

			if (!lua_isnumber(L, vnum) || !lua_isnumber(L, count))
				return 0;

			item_group.push_back(std::make_pair((DWORD)lua_tonumber(L, vnum), (int)lua_tonumber(L, count)));
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		pDungeon->CreateItemGroup(group_name, item_group);
		return 0;
	}

	int dungeon_set_quest_flag2(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isstring(L, 2) || !lua_isnumber(L, 3))
		{
			sys_err("invalid argument");
			return 0;
		}

		CQuestManager& q = CQuestManager::instance();

		LPDUNGEON pDungeon = q.GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		FSetQuestFlag f;
		f.flagname = std::string(lua_tostring(L, 1)) + "." + lua_tostring(L, 2);
		f.value = (int)rint(lua_tonumber(L, 3));

		pDungeon->ForEachMember(f);
		return 0;
	}

#if defined(__DUNGEON_RENEWAL__)
	int dungeon_create(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			sys_err("invalid argument");
			lua_pushnumber(L, 0);
			return 1;
		}

		long lMapIndex = (long)lua_tonumber(L, 1);

		LPDUNGEON pDungeon = CDungeonManager::instance().Create(lMapIndex);
		if (!pDungeon)
		{
			sys_err("cannot create dungeon %d", lMapIndex);
			return 1;
		}

		if (lua_gettop(L) >= 2 && lua_isnumber(L, 2))
		{
			int iDeadLimitTime = lua_tonumber(L, 2);
			pDungeon->SetDeadEvent(iDeadLimitTime);
		}

		lua_pushnumber(L, pDungeon->GetMapIndex());
		return 1;
	}

	int dungeon_destroy(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			sys_err("invalid argument");
			lua_pushboolean(L, false);
			return 1;
		}

		long lMapIndex = (long)lua_tonumber(L, 1);

		LPDUNGEON pDungeon = CDungeonManager::instance().FindByMapIndex(lMapIndex);
		if (!pDungeon)
		{
			lua_pushboolean(L, false);
			return 1;
		}

		pDungeon->Destroy();
		lua_pushboolean(L, true);
		return 1;
	}

	int dungeon_destroy_when_empty(lua_State* L)
	{
		if (!lua_isboolean(L, 1))
		{
			sys_err("invalid argument");
			return 0;
		}

		bool bDestroyWhenEmpty = lua_toboolean(L, 1);
	
		LPDUNGEON pDungeon = NULL;
		if (lua_isnumber(L, 2))
		{
			long lMapIndex = (long)lua_tonumber(L, 2);
			pDungeon = CDungeonManager::instance().FindByMapIndex(lMapIndex);
		}
		else
			pDungeon = CQuestManager::instance().GetCurrentDungeon();

		if (!pDungeon)
		{
			sys_err("no dungeon");
			return 0;
		}

		pDungeon->SetDestroyWhenEmpty(bDestroyWhenEmpty);
		return 0;
	}

	int dungeon_jump(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2))
		{
			sys_err("invalid argument");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		LPCHARACTER ch = CQuestManager::instance().GetCurrentCharacterPtr();
		if (!ch)
			return 0;

		long x = (long)lua_tonumber(L, 1) * 100;
		long y = (long)lua_tonumber(L, 2) * 100;
		long lMapIndex = pDungeon->GetMapIndex();

		if (ch->GetMapIndex() == lMapIndex)
		{
			ch->Show(lMapIndex, x, y, 0);
			ch->Stop();
		}
		else
		{
			ch->WarpSet(x, y, lMapIndex);
		}

		return 0;
	}

	int dungeon_set_flag_for_map_index(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3))
		{
			sys_err("invalid argument");
			return 0;
		}

		long lMapIndex = (long)lua_tonumber(L, 3);

		LPDUNGEON pDungeon = CDungeonManager::instance().FindByMapIndex(lMapIndex);
		if (!pDungeon)
		{
			sys_err("no dungeon");
			return 0;
		}

		const char* sz = lua_tostring(L, 1);
		int value = (int)lua_tonumber(L, 2);
		pDungeon->SetFlag(sz, value);

		return 0;
	}

	int dungeon_spawn_mob_for_map_index(lua_State* L)
	{
		if (!lua_isnumber(L, 1) || !lua_isnumber(L, 2) || !lua_isnumber(L, 3) || !lua_isnumber(L, 4))
		{
			sys_err("invalid argument");
			return 0;
		}

		long lMapIndex = (long)lua_tonumber(L, 4);

		LPDUNGEON pDungeon = CDungeonManager::Instance().FindByMapIndex(lMapIndex);
		if (!pDungeon)
		{
			sys_err("no dungeon");
			return 0;
		}

		pDungeon->SpawnMob((DWORD)lua_tonumber(L, 1), (int)lua_tonumber(L, 2), (int)lua_tonumber(L, 3));
		return 0;
	}

	int dungeon_party_notice(lua_State* L)
	{
		if (!lua_isstring(L, 1))
			return 0;

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* sz = lua_tostring(L, 1);
		SendPartyNotice(pDungeon->GetParty(), sz);
		return 0;
	}

	int dungeon_syschat(lua_State* L)
	{
		if (!lua_isstring(L, 1))
			return 0;

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* sz = lua_tostring(L, 1);
		FPartyChat f(CHAT_TYPE_INFO, sz);
		pDungeon->ForEachMember(f);
		return 0;
	}

	int dungeon_party_chat(lua_State* L)
	{
		if (!lua_isstring(L, 1))
			return 0;

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* sz = lua_tostring(L, 1);
		FPartyChat f(CHAT_TYPE_PARTY, sz);
		pDungeon->ForEachMember(f);
		return 0;
	}

	int dungeon_guild_chat(lua_State* L)
	{
		if (!lua_isstring(L, 1))
			return 0;

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		const char* sz = lua_tostring(L, 1);
		FPartyChat f(CHAT_TYPE_GUILD, sz);
		pDungeon->ForEachMember(f);
		return 0;
	}

	int dungeon_set_quest_flag2_all_near(lua_State* L)
	{
		if (!lua_isstring(L, 1) || !lua_isstring(L, 2) || !lua_isnumber(L, 3) || !lua_isnumber(L, 4))
		{
			sys_err("invalid argument");
			return 0;
		}

		CQuestManager& q = CQuestManager::Instance();

		LPCHARACTER ch = q.GetCurrentCharacterPtr();
		if (!ch)
			return 0;

		FSetQuestFlagToNearMembers f;
		f.flagname = string(lua_tostring(L, 1)) + "." + lua_tostring(L, 2);
		f.value = (int)rint(lua_tonumber(L, 3));
		f.x = ch->GetX();
		f.y = ch->GetY();
		f.dist = (int)lua_tonumber(L, 4);

		LPDUNGEON pDungeon = q.GetCurrentDungeon();
		if (pDungeon)
			pDungeon->ForEachMember(f);

		return 0;
	}

	struct FSetPointToNearMembers
	{
		POINT_TYPE wType;
		POINT_VALUE lValue;

		void operator()(LPENTITY pkEntity)
		{
			if (!pkEntity->IsType(ENTITY_CHARACTER))
				return;

			LPCHARACTER pkChar = static_cast<LPCHARACTER>(pkEntity);
			if (pkChar->IsPC())
				pkChar->PointChange(wType, lValue, true);
		}
	};

	int dungeon_set_point_to_near_members(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			sys_err("wrong point type");
			return 0;
		}

		if (!lua_isnumber(L, 2))
		{
			sys_err("wrong point value");
			return 0;
		}

		FSetPointToNearMembers f;
		f.wType = (POINT_TYPE)lua_tonumber(L, 1);
		f.lValue = (POINT_VALUE)lua_tonumber(L, 2);

		LPDUNGEON pDungeon = CQuestManager::Instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->ForEachMember(f);

		return 0;
	}

	int dungeon_reset_regen(lua_State* L)
	{
		int x, y = 0;

		if (lua_gettop(L) >= 2 && lua_isnumber(L, 1) && lua_isnumber(L, 2))
		{
			x = (int)lua_tonumber(L, 1);
			y = (int)lua_tonumber(L, 2);
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (pDungeon)
			pDungeon->ResetRegen(x, y);

		return 0;
	}
#endif

#if defined(__CLIENT_TIMER__)
	struct FSendClientTimer
	{
		FSendClientTimer(DWORD bSubHeader, DWORD dwEndTime = 0, DWORD dwAlarmSec = 0)
			: m_bSubHeader(bSubHeader), m_dwEndTime(dwEndTime), m_dwAlarmSec(dwAlarmSec)
		{
		}
		void operator() (LPCHARACTER pChar)
		{
			if (pChar)
				pChar->SendClientTimer(m_bSubHeader, m_dwEndTime, m_dwAlarmSec);
		}
		BYTE m_bSubHeader;
		DWORD m_dwEndTime, m_dwAlarmSec;
	};

	int dungeon_set_client_timer(lua_State* L)
	{
		if (!lua_isnumber(L, 1))
		{
			sys_err("wrong time");
			return 0;
		}

		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		DWORD dwEndTime = (DWORD)lua_tonumber(L, 1);
		DWORD dwAlarmTime = lua_isnumber(L, 2) ? (DWORD)lua_tonumber(L, 2) : 0;

		FSendClientTimer ClientTimer(CLIENT_TIMER_SUBHEADER_GC_SET, dwEndTime, dwAlarmTime);
		pDungeon->ForEachMember(ClientTimer);

		return 0;
	}

	int dungeon_clear_client_timer(lua_State* L)
	{
		LPDUNGEON pDungeon = CQuestManager::instance().GetCurrentDungeon();
		if (!pDungeon)
			return 0;

		FSendClientTimer clientTimer(CLIENT_TIMER_SUBHEADER_GC_DELETE);
		pDungeon->ForEachMember(clientTimer);

		return 0;
	}
#endif

	void RegisterDungeonFunctionTable()
	{
		luaL_reg dungeon_functions[] =
		{
			{ "join", dungeon_join },
			{ "exit", dungeon_exit },
			{ "exit_all", dungeon_exit_all },
			{ "set_item_group", dungeon_set_item_group },
			{ "exit_all_by_item_group", dungeon_exit_all_by_item_group },
			{ "say_diff_by_item_group", dungeon_say_diff_by_item_group },
			{ "delete_item_in_item_group_from_all", dungeon_delete_item_in_item_group_from_all },
			{ "purge", dungeon_purge },
			{ "kill_all", dungeon_kill_all },
			{ "spawn", dungeon_spawn },
			{ "spawn_mob", dungeon_spawn_mob },
			{ "spawn_mob_dir", dungeon_spawn_mob_dir },
			{ "spawn_mob_ac_dir", dungeon_spawn_mob_ac_dir },
			{ "spawn_name_mob", dungeon_spawn_name_mob },
			{ "spawn_goto_mob", dungeon_spawn_goto_mob },
			{ "spawn_group", dungeon_spawn_group },
			{ "spawn_unique", dungeon_spawn_unique },
			{ "spawn_move_unique", dungeon_spawn_move_unique },
			{ "spawn_move_group", dungeon_spawn_move_group },
			{ "spawn_stone_door", dungeon_spawn_stone_door },
			{ "spawn_wooden_door", dungeon_spawn_wooden_door },
			{ "purge_unique", dungeon_purge_unique },
			{ "purge_area", dungeon_purge_area },
			{ "kill_unique", dungeon_kill_unique },
			{ "is_unique_dead", dungeon_is_unique_dead },
			{ "unique_get_hp_perc", dungeon_unique_get_hp_perc },
			{ "unique_set_def_grade", dungeon_unique_set_def_grade },
			{ "unique_set_hp", dungeon_unique_set_hp },
			{ "unique_set_maxhp", dungeon_unique_set_maxhp },
			{ "get_unique_vid", dungeon_get_unique_vid },
			{ "get_kill_stone_count", dungeon_get_kill_stone_count },
			{ "get_kill_mob_count", dungeon_get_kill_mob_count },
			{ "is_use_potion", dungeon_is_use_potion },
			{ "revived", dungeon_revived },
			{ "set_dest", dungeon_set_dest },
			{ "jump_all", dungeon_jump_all },
			{ "warp_all", dungeon_warp_all },
			{ "new_jump_all", dungeon_new_jump_all },
			{ "new_jump_party", dungeon_new_jump_party },
			{ "new_jump", dungeon_new_jump },
			{ "regen_file", dungeon_regen_file },
			{ "set_regen_file", dungeon_set_regen_file },
			{ "clear_regen", dungeon_clear_regen },
			{ "set_exit_all_at_eliminate", dungeon_set_exit_all_at_eliminate},
			{ "set_warp_at_eliminate", dungeon_set_warp_at_eliminate},
			{ "get_map_index", dungeon_get_map_index },
			{ "check_eliminated", dungeon_check_eliminated },
			{ "exit_all_to_start_position", dungeon_exit_all_to_start_position },
			{ "count_monster", dungeon_count_monster },
			{ "setf", dungeon_set_flag },
			{ "getf", dungeon_get_flag },
			{ "getf_from_map_index", dungeon_get_flag_from_map_index },
			{ "set_unique", dungeon_set_unique },
			{ "select", dungeon_select },
			{ "find", dungeon_find },
			{ "notice", dungeon_notice },
			{ "mission_msg", dungeon_mission_msg },
			{ "sub_mission_msg", dungeon_sub_mission_msg },
			{ "clear_mission_msg", dungeon_clear_mission_msg },
			{ "setqf", dungeon_set_quest_flag },
			{ "all_near_to", dungeon_all_near_to },
			{ "set_warp_location", dungeon_set_warp_location },
			{ "setqf2", dungeon_set_quest_flag2 },
#if defined(__DUNGEON_RENEWAL__)
			{ "create", dungeon_create },
			{ "destroy", dungeon_destroy },
			{ "destroy_when_empty", dungeon_destroy_when_empty },
			{ "jump", dungeon_jump},
			{ "setf_for_map_index", dungeon_set_flag_for_map_index },
			{ "spawn_for_map_index", dungeon_spawn_mob_for_map_index },
			{ "party_notice", dungeon_party_notice },
			{ "syschat", dungeon_syschat },
			{ "party_chat", dungeon_party_chat },
			{ "guild_chat", dungeon_guild_chat },
			{ "setqf2_all_near", dungeon_set_quest_flag2_all_near },
			{ "set_point_to_near_members", dungeon_set_point_to_near_members },
			{ "reset_regen", dungeon_reset_regen },
#endif
#if defined(__CLIENT_TIMER__)
			{ "setct", dungeon_set_client_timer },
			{ "clearct", dungeon_clear_client_timer },
#endif
			{ NULL, NULL }
		};

		CQuestManager::instance().AddLuaFunctionTable("d", dungeon_functions);
	}
}
