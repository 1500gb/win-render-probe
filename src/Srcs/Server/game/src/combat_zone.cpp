/*********************************************************************
* title_name		: Combat Zone (Official Webzen 16.4)
* date_created		: 2017.05.21
* filename			: combat_zone.cpp
* author			: VegaS
* edit			    : Mr.Black
* version_actual	: Version 0.2.0
*/

#include "stdafx.h"
#include "desc.h"
#include "utils.h"
#include "config.h"
#include "char.h"
#include "item.h"
#include "char_manager.h"
#include "affect.h"
#include "start_position.h"
#include "p2p.h"
#include "db.h"
#include "skill.h"
#include "dungeon.h"
#include "castle.h"
#include <string>
#include <boost/algorithm/string/replace.hpp>
#include "desc_manager.h"
#include "buffer_manager.h"
#include "dev_log.h"
#include <fstream>
#include <algorithm>
#include <iostream>
#include "constants.h"
#include "questmanager.h"
#include "desc_client.h"
#include "sectree_manager.h"
#include "regen.h"
#include <boost/format.hpp>
#include "item_manager.h"
#include "combat_zone.h"
#include "target.h"
#include "party.h"
#define ON_SUCCES_RESTART(ch) ch->ChatPacket(CHAT_TYPE_COMMAND, "CloseRestartWindow"); ch->GetDesc()->SetPhase(PHASE_GAME); ch->SetPosition(POS_STANDING); ch->StartRecoveryEvent();

std::map<std::string, DWORD> m_kMapCombatZoneTargetSign;

DWORD m_pCombatZoneDateTime[DAY_MAX_NUM][8] = {
    /**
        @parameters
        @days
        @datetimeHM
		@explanation
    */
	// Official opening times (de-wiki Kampfzone, "taeglichen Oeffnungszeiten"), server local time:
	// Mon 18-21, Tue 18-21, Wed 19-22, Thu 19-22, Fri 19-22, Sat 22-23, Sun 22-23.
	{ 18, 0, 21, 0 },	// Monday
	{ 18, 0, 21, 0 },	// Tuesday
	{ 19, 0, 22, 0 },	// Wednesday
	{ 19, 0, 22, 0 },	// Thursday
	{ 19, 0, 22, 0 },	// Friday
	{ 22, 0, 23, 0 },	// Saturday
	{ 22, 0, 23, 0 }	// Sunday
};

SCombatZoneRespawnData objectPos[COMBAT_ZONE_MAX_POS_TELEPORT] =
{
	{ 710100, 26600 },
	{ 724300, 30400 },
	{ 720300, 21500 },
	{ 724300, 31400 },
	{ 719300, 31900 },
	{ 713700, 20000 },
	{ 711200, 20000 },
	{ 711200, 19000 },
	{ 708200, 27700 },
	{ 713500, 29600 }
};

EVENTINFO(TCombatZoneWarpEventInfo)
{
	DynamicCharacterPtr ch;
	DWORD bType, bSeconds;
	TCombatZoneWarpEventInfo() : ch(), bType(0), bSeconds(0) {}
};

EVENTINFO(TCombatZoneLeaveEventInfo)
{
	DynamicCharacterPtr ch;
	DWORD bSeconds;
	TCombatZoneLeaveEventInfo() : ch(), bSeconds(0){}
};

EVENTINFO(TCombatZoneEventInfo)
{
	CCombatZoneManager *pInstanceManager;

	TCombatZoneEventInfo()
	: pInstanceManager(0)
	{
	}
};

EVENTFUNC(combat_zone_warp_event)
{
	TCombatZoneWarpEventInfo* info = dynamic_cast<TCombatZoneWarpEventInfo*>(event->info);
	if (!info)
		return 0;

	LPCHARACTER	ch = info->ch;
	if (!ch || !ch->GetDesc())
		return 0;
	
	if (info->bSeconds > 0) 
	{
		switch (info->bType)
		{
			case COMBAT_ZONE_ACTION_LEAVE:
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Leaving the Combat Zone in %d seconds"), info->bSeconds);
				break;
				
			case COMBAT_ZONE_ACTION_PARTICIPATE:
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Entering the Combat Zone in %d seconds"), info->bSeconds);
				break;
		}

		--info->bSeconds;
		return PASSES_PER_SEC(1);
	}
	
	switch (info->bType)
	{
		case COMBAT_ZONE_ACTION_LEAVE:
			ch->SetQuestFlag(COMBAT_ZONE_FLAG_WAIT_TIME_JOIN, get_global_time() + COMBAT_ZONE_WAIT_TIME_TO_PARTICIPATE);
			CCombatZoneManager::instance().RemoveAffect(ch);
			ch->WarpSet(EMPIRE_START_X(ch->GetEmpire()), EMPIRE_START_Y(ch->GetEmpire()));
			break;
				
		case COMBAT_ZONE_ACTION_PARTICIPATE:
		{
			if (ch->GetParty())
			{
				LPPARTY pParty = ch->GetParty();

				if (pParty->GetMemberCount() == 2)
					CPartyManager::instance().DeleteParty(pParty);
				else
					pParty->Quit(ch->GetPlayerID());
			}
			
			DWORD dwIndex = number(0, COMBAT_ZONE_MAX_POS_TELEPORT - 1);
			ch->SetQuestFlag(COMBAT_ZONE_FLAG_WAIT_TIME_JOIN, get_global_time() + COMBAT_ZONE_WAIT_TIME_TO_PARTICIPATE);
			ch->WarpSet(objectPos[dwIndex].x, objectPos[dwIndex].y);
		}
		break;
	}

	ch->m_pkCombatZoneWarpEvent = NULL;
	return 0;
}

void WarpSetByTime(LPCHARACTER ch, DWORD bType, DWORD bSeconds)
{
	TCombatZoneWarpEventInfo* info = AllocEventInfo<TCombatZoneWarpEventInfo>();
	info->ch = ch;
	info->bType = bType;
	info->bSeconds = bSeconds;
	ch->m_pkCombatZoneWarpEvent = event_create(combat_zone_warp_event, info, 1);
}

EVENTFUNC(combat_zone_leave_event)
{
	TCombatZoneLeaveEventInfo* info = dynamic_cast<TCombatZoneLeaveEventInfo*>(event->info);
	if (!info)
		return 0;

	LPCHARACTER	ch = info->ch;
	if (!ch || !ch->GetDesc())
		return 0;
	
	if (ch->IsDead())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You cannot leave the Combat Zone when you are dead"));
		m_kMapCombatZoneTargetSign.erase(ch->GetName());
		ch->m_pkCombatZoneLeaveEvent = NULL;
		return 0;
	}
	
	if (info->bSeconds > 0) 
	{
		if (info->bSeconds <= COMBAT_ZONE_LEAVE_WITH_TARGET_COUNTDOWN_WARP_SECONDS)
			ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Leaving the Combat Zone in %d seconds"), info->bSeconds);

		--info->bSeconds;
		return PASSES_PER_SEC(1);
	}

	ch->UpdateCombatZoneRankings(ch->GetName(), ch->GetEmpire(), ch->GetCombatZonePoints()); // Update ranking with the points what he was collected this time.
	ch->SetRealCombatZonePoints(ch->GetRealCombatZonePoints() + ch->GetCombatZonePoints());
	ch->SetQuestFlag(COMBAT_ZONE_FLAG_WAIT_TIME_JOIN, get_global_time() + COMBAT_ZONE_WAIT_TIME_TO_PARTICIPATE);
	CCombatZoneManager::instance().RemoveAffect(ch);
	ch->WarpSet(EMPIRE_START_X(ch->GetEmpire()), EMPIRE_START_Y(ch->GetEmpire()));
	ch->m_pkCombatZoneLeaveEvent = NULL;
	return 0;
}

void CCombatZoneManager::OnResetRanking()
{
	// Official: the weekly ranking is reset every seven days at midnight. The original code sent
	// HEADER_GD_COMBAT_ZONE_RESET_RANKING to the db cache; that header and struct do not exist in
	// either source tree, so the reset runs as a direct query instead of an invented protocol number.
	// Official: the weekly ranking resets at Sunday 24:00, i.e. when the ISO week changes.
	static int s_lastWeek = -1;
	time_t now = time(NULL);
	struct tm tmv;
	localtime_r(&now, &tmv);

	char szWeek[8];
	strftime(szWeek, sizeof(szWeek), "%Y%W", &tmv);
	const int iWeek = atoi(szWeek);

	if (s_lastWeek == iWeek)
		return;

	// Hand the rank out to the top three of the week that is ending, then clear the table.
	UpdateTopRank();

	DBManager::instance().DirectQuery("DELETE FROM player.combat_zone_ranking_weekly");
	sys_log(0, "CombatZone: weekly ranking table reset");
	s_lastWeek = iWeek;
}

void CCombatZoneManager::UpdateTopRank()
{
	// Official: the top three of the weekly ranking carry their rank as a symbol above the head
	// until the next ranking. The rank travels to the client in the player packet
	// (combat_zone_rank); drawing the symbol itself is a client job.
	DBManager::instance().DirectQuery("UPDATE player.player SET combat_zone_rank = 0");

	for (int i = 1; i <= COMBAT_ZONE_MAX_TOP_RANK; ++i)
	{
		char szQuery[512];
		snprintf(szQuery, sizeof(szQuery),
				"UPDATE player.player p INNER JOIN (SELECT memberName FROM player.combat_zone_ranking_weekly "
				"ORDER BY memberPoints DESC LIMIT %d, 1) t ON p.name = t.memberName SET p.combat_zone_rank = %d",
				i - 1, i);

		DBManager::instance().DirectQuery(szQuery);
	}

	sys_log(0, "CombatZone: top %d weekly ranks assigned", COMBAT_ZONE_MAX_TOP_RANK);
}

void CCombatZoneManager::ProcessDailyReset()
{
	// Official: the score amassed is renewed daily at midnight.
	static int s_lastDay = -1;
	time_t now = time(NULL);
	struct tm tmv;
	localtime_r(&now, &tmv);

	if (s_lastDay == tmv.tm_yday)
		return;

	if (s_lastDay != -1)
	{
		DBManager::instance().DirectQuery("UPDATE player.player SET combat_zone_points = 0");
		sys_log(0, "CombatZone: daily battle points reset");
	}

	s_lastDay = tmv.tm_yday;
}

EVENTFUNC(combat_zone_event)
{
	if (!event || !event->info)
		return 0;

	TCombatZoneEventInfo* info = dynamic_cast<TCombatZoneEventInfo*>(event->info);

	if (!info)
		return 0;
	
	CCombatZoneManager* pInstanceManager = info->pInstanceManager;

	if (!pInstanceManager)
		return 0;
	
	if (pInstanceManager->AnalyzeTimeZone(COMBAT_ZONE_CAN_START, pInstanceManager->GetCurrentDay()))
	{
		pInstanceManager->SetStatus(STATE_OPENED);
		return PASSES_PER_SEC(25);
	}
			
	else if (pInstanceManager->AnalyzeTimeZone(COMBAT_ZONE_CAN_FINISH, pInstanceManager->GetCurrentDay()))
	{
		pInstanceManager->SetStatus(STATE_CLOSED);
		return PASSES_PER_SEC(25);
	}
	
	if (pInstanceManager->IsRunning())
		pInstanceManager->Flash();
	
	pInstanceManager->ProcessDailyReset();

	if (pInstanceManager->GetIsWeekend())
	{
		pInstanceManager->OnResetRanking();
		return PASSES_PER_SEC(5);
	}
	
	return PASSES_PER_SEC(1);
}

bool CCombatZoneManager::Initialize()
{
	m_pkCombatZoneEvent = NULL;
	CheckEventStatus();
	
	if (g_bChannel == COMBAT_ZONE_NEED_CHANNEL)
	{
		TCombatZoneEventInfo* info = AllocEventInfo<TCombatZoneEventInfo>();
		info->pInstanceManager = this;
		m_pkCombatZoneEvent = event_create(combat_zone_event, info, PASSES_PER_SEC(40));

		if (!m_pkCombatZoneEvent)
		{
			sys_err("CombatZone: event_create failed");
			return false;
		}
	}

	sys_log(0, "CombatZone: Initialize() done channel=%d event=%p", g_bChannel, get_pointer(m_pkCombatZoneEvent));
	return true;
}

void CCombatZoneManager::Destroy()
{
	CheckEventStatus();
}

std::vector<DWORD> parse_array(DWORD arg1 = 0, DWORD arg2 = 0, DWORD arg3 = 0, DWORD arg4 = 0)
{
	std::vector<DWORD> m_vec_infoData;
	m_vec_infoData.push_back(arg1);
	m_vec_infoData.push_back(arg2);
	m_vec_infoData.push_back(arg3);
	m_vec_infoData.push_back(arg4);
	return m_vec_infoData;
}

void CCombatZoneManager::SendCombatZoneInfoPacket(LPCHARACTER pkTarget, DWORD sub_header, std::vector<DWORD> m_vec_infoData)
{
	if (!pkTarget)
		return;	
	
	DWORD m_pDataArray[COMBAT_ZONE_MAX_ARGS] = {m_vec_infoData[0], m_vec_infoData[1], m_vec_infoData[2], m_vec_infoData[3]};

	TPacketGCSendCombatZone pack;
	pack.header = HEADER_GC_SEND_COMBAT_ZONE;
	pack.sub_header = sub_header;
	pack.isRunning = IsRunning();
	thecore_memcpy(&pack.m_pInfoData, m_pDataArray, sizeof(pack.m_pInfoData));

	switch (sub_header)
	{
		case COMBAT_ZONE_SUB_HEADER_OPEN_RANKING:
			thecore_memcpy(&pack.m_pDataDays, m_pCombatZoneDateTime, sizeof(pack.m_pDataDays));
			break;
		default:
			memset(&pack.m_pDataDays, 0, sizeof(pack.m_pDataDays));
			break;
	}

	pkTarget->GetDesc()->Packet(&pack, sizeof(TPacketGCSendCombatZone));
}

struct FCombatZoneSendLeavingTargetSign
{
	LPCHARACTER pkLeaver;
	DWORD stateType;
	FCombatZoneSendLeavingTargetSign(LPCHARACTER ch, DWORD state) : pkLeaver(ch), stateType(state) {}

	void operator() (LPENTITY ent)
	{
		if (ent->IsType(ENTITY_CHARACTER))
		{
			LPCHARACTER ch = static_cast<LPCHARACTER>(ent);
			if (ch && ch->IsPC())
			{
				switch (stateType)
				{
					case COMBAT_ZONE_ADD_LEAVING_TARGET:
					{
						TargetInfo * pInfo = CTargetManager::instance().GetTargetInfo(ch->GetPlayerID(), TARGET_TYPE_COMBAT_ZONE, pkLeaver->GetVID());
						if (!pInfo)
							CTargetManager::Instance().CreateTarget(ch->GetPlayerID(), COMBAT_ZONE_INDEX_TARGET, pkLeaver->GetName(), TARGET_TYPE_COMBAT_ZONE, pkLeaver->GetVID(), 0, ch->GetMapIndex(), "1");
					}
					break;

					case COMBAT_ZONE_REMOVE_LEAVING_TARGET:
						CTargetManager::instance().DeleteTarget(ch->GetPlayerID(), COMBAT_ZONE_INDEX_TARGET, pkLeaver->GetName());
						break;
				}
			}
		}
	}
};

struct FCombatZoneWarpToHome
{
	void operator() (LPENTITY ent)
	{
		if (ent->IsType(ENTITY_CHARACTER))
		{
			LPCHARACTER ch = static_cast<LPCHARACTER>(ent);
			if (ch && ch->IsPC())
			{
				ch->SetQuestFlag(COMBAT_ZONE_FLAG_WAIT_TIME_JOIN, get_global_time() + COMBAT_ZONE_WAIT_TIME_TO_PARTICIPATE);
				CCombatZoneManager::instance().RemoveAffect(ch);
				ch->WarpSet(EMPIRE_START_X(ch->GetEmpire()), EMPIRE_START_Y(ch->GetEmpire()));
			}
		}
	}
};

void CCombatZoneManager::SendLeavingTargetSign(LPCHARACTER ch, DWORD dwType)
{
	LPSECTREE_MAP pkSectreeMap = SECTREE_MANAGER::instance().GetMap(COMBAT_ZONE_MAP_INDEX);
	if (pkSectreeMap)
	{
		FCombatZoneSendLeavingTargetSign f(ch, dwType);
		pkSectreeMap->for_each(f);
	}
}

void CCombatZoneManager::RefreshLeavingTargetSign(LPCHARACTER ch)
{
	for (std::map<std::string, DWORD>::const_iterator it = m_kMapCombatZoneTargetSign.begin(); it != m_kMapCombatZoneTargetSign.end(); ++it)
	{
		TargetInfo * pInfo = CTargetManager::instance().GetTargetInfo(ch->GetPlayerID(), TARGET_TYPE_COMBAT_ZONE, it->second);
		if (!pInfo)
			CTargetManager::Instance().CreateTarget(ch->GetPlayerID(), COMBAT_ZONE_INDEX_TARGET, it->first.c_str(), TARGET_TYPE_COMBAT_ZONE, it->second, 0, ch->GetMapIndex(), "1");
	}
}

bool CCombatZoneManager::CanUseAction(LPCHARACTER ch, DWORD bType)
{
	DWORD iTimeElapsed = ch->GetQuestFlag((bType == COMBAT_ZONE_ACTION_PARTICIPATE) ? COMBAT_ZONE_FLAG_WAIT_TIME_JOIN : COMBAT_ZONE_FLAG_WAIT_TIME_REQUEST_POTION);
	if (iTimeElapsed && (get_global_time() < iTimeElapsed))
	{	
		DWORD iAmount = (iTimeElapsed - get_global_time());
		DWORD iSec = iAmount % 60;
			iAmount /= 60;
		DWORD iMin = iAmount % 60;
			iAmount /= 60;
		DWORD iHour = iAmount % 24;
		DWORD iDay = iAmount / 24;
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You have to wait [%d Day's] [%d Hour's] [%d Min] [%d Sec] to do that"), iDay, iHour, iMin, iSec);
		return false;
	}
	
	return true;
}

bool CCombatZoneManager::CanJoin(LPCHARACTER ch)
{
	if (!CCombatZoneManager::instance().IsRunning())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You cannot enter the Combat Zone at the moment"));
		return false;
	}
	
	if (g_bChannel != COMBAT_ZONE_NEED_CHANNEL)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Is available only on channel %d"), COMBAT_ZONE_NEED_CHANNEL);
		return false;
	}
	
	if (ch->GetLevel() < COMBAT_ZONE_MIN_LEVEL)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You must be level %d to enter the Combat Zone"), COMBAT_ZONE_MIN_LEVEL);
		return false;	
	}
	
	if (!CCombatZoneManager::instance().CanUseAction(ch, COMBAT_ZONE_ACTION_PARTICIPATE))
		return false;
	
	return true;
}

void CCombatZoneManager::RequestPotion(LPCHARACTER ch)
{
	if (!ch)
		return;
	
	if (!CCombatZoneManager::instance().CanUseAction(ch, COMBAT_ZONE_ACTION_REQUEST_POTION))
		return;
	
	// Official: the potion is a mission taken from the Combat Zone Overseer, once every six hours.
	// There is no monster-kill requirement.
	ch->AutoGiveItem(ITEM_COMBAT_ZONE_BATTLE_POTION, ITEM_COMBAT_ZONE_BATTLE_POTION_COUNT);
	ch->SetQuestFlag(COMBAT_ZONE_FLAG_WAIT_TIME_REQUEST_POTION, get_global_time() + COMBAT_ZONE_WAIT_TIME_TO_REQUEST_POTION);
	ch->SetQuestFlag(COMBAT_ZONE_FLAG_MONSTERS_KILLED, 0);
	CCombatZoneManager::instance().SendCombatZoneInfoPacket(ch, COMBAT_ZONE_SUB_HEADER_OPEN_RANKING, parse_array(ch->GetRealCombatZonePoints(), (ch->GetQuestFlag(COMBAT_ZONE_FLAG_WAIT_TIME_REQUEST_POTION) > 0) ? ch->GetQuestFlag(COMBAT_ZONE_FLAG_WAIT_TIME_REQUEST_POTION) - get_global_time() : 0, ch->GetQuestFlag(COMBAT_ZONE_FLAG_MONSTERS_KILLED), COMBAT_ZONE_MONSTER_KILL_MAX_LIMIT));
}

void CCombatZoneManager::Leave(LPCHARACTER ch)
{
	if (!ch)
		return;
	
	DWORD iCombatZonePoints = ch->GetCombatZonePoints();
	
	if (iCombatZonePoints == 0)
	{
		WarpSetByTime(ch, COMBAT_ZONE_ACTION_LEAVE, COMBAT_ZONE_LEAVE_REGULAR_COUNTDOWN_WARP_SECONDS);
		return;
	}
	
	if (ch->IsDead() && (iCombatZonePoints < COMBAT_ZONE_REQUIRED_POINTS_TO_LEAVING_WHEN_DEAD && iCombatZonePoints != 0))
	{
		ch->SetRealCombatZonePoints(ch->GetRealCombatZonePoints() + ch->GetCombatZonePoints());
		WarpSetByTime(ch, COMBAT_ZONE_ACTION_LEAVE, COMBAT_ZONE_LEAVE_WHEN_DEAD_UNDER_MIN_POINTS);
		return;
	}
	
	if (iCombatZonePoints < COMBAT_ZONE_REQUIRED_POINTS_TO_LEAVING)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can't announce your withdrawal if you not have more then %d points"), COMBAT_ZONE_REQUIRED_POINTS_TO_LEAVING);
		return;
	}
	
	if (ch->IsDead())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You cannot leave the Combat Zone when you are dead"));
		return;
	}
	
	itertype(m_kMapCombatZoneTargetSign) it = m_kMapCombatZoneTargetSign.find(ch->GetName());
	bool isAttachedTargetSign = it != m_kMapCombatZoneTargetSign.end();

	if (isAttachedTargetSign)
	{
		//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("cz_already_announced_withdrawal"));
		return;
	}
	
	TCombatZoneLeaveEventInfo* info = AllocEventInfo<TCombatZoneLeaveEventInfo>();
	info->ch = ch;
	info->bSeconds = COMBAT_ZONE_TARGET_NEED_TO_STAY_ALIVE;
	ch->m_pkCombatZoneLeaveEvent = event_create(combat_zone_leave_event, info, 1);

	ch->AddAffect(AFFECT_COMBAT_ZONE_MOVEMENT, 0, 0, 0, INFINITE_AFFECT_DURATION, 0, false); // Player will suffer a reduction in its Movement Speed	
	ch->SetPoint(POINT_MOV_SPEED, 100);
	ch->ComputePoints();
	ch->UpdatePacket();
	
	ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You have announced your withdrawal from the Combat Zone and can leave in %d minutes"), (COMBAT_ZONE_TARGET_NEED_TO_STAY_ALIVE / 60));

	CCombatZoneManager::instance().ActTargetSignMap(ch, COMBAT_ZONE_ADD_LEAVING_TARGET);
	CCombatZoneManager::instance().SendLeavingTargetSign(ch, COMBAT_ZONE_ADD_LEAVING_TARGET);
	CCombatZoneManager::instance().Announcement(LC_TEXT("A player has announced their withdrawal. Kill them to earn more points"));
}

void CCombatZoneManager::Join(LPCHARACTER ch)
{
	if (!ch)
		return;

	if (!CCombatZoneManager::instance().CanJoin(ch))
		return;

	WarpSetByTime(ch, COMBAT_ZONE_ACTION_PARTICIPATE, COMBAT_ZONE_JOIN_WARP_SECOND);
}

void CCombatZoneManager::SetStatus(DWORD bStatus)
{
	switch (bStatus)
	{
		case STATE_CLOSED:
		{
			CCombatZoneManager::instance().Announcement(LC_TEXT("The Combat Zone is now closed"));

			LPSECTREE_MAP pkSectreeMap = SECTREE_MANAGER::instance().GetMap(COMBAT_ZONE_MAP_INDEX);
			if (pkSectreeMap)
			{
				struct FCombatZoneWarpToHome f;
				pkSectreeMap->for_each(f);
			}
		}
		break;
	}

	quest::CQuestManager::instance().RequestSetEventFlag("combat_zone_event", bStatus);	
}

bool CCombatZoneManager::IsRunning()
{
	return quest::CQuestManager::instance().GetEventFlag("combat_zone_event");
}

bool CCombatZoneManager::AnalyzeTimeZone(DWORD searchType, DWORD searchDay)
{
	time_t ct = get_global_time();
	struct tm tm = *localtime(&ct);
	const int cur   = tm.tm_hour * 60 + tm.tm_min;
	const int start = m_pCombatZoneDateTime[searchDay][0] * 60 + m_pCombatZoneDateTime[searchDay][1];
	const int end   = m_pCombatZoneDateTime[searchDay][2] * 60 + m_pCombatZoneDateTime[searchDay][3];

	switch (searchType)
	{
		case COMBAT_ZONE_CAN_START:
			// open for the whole window, so a restart inside it re-opens the zone
			return (cur >= start && cur < end);

		case COMBAT_ZONE_CAN_FINISH:
			// close once when the window ends, not on every tick
			return (cur >= end && CCombatZoneManager::instance().IsRunning());
	}

	return false;
}

void CCombatZoneManager::CheckEventStatus()
{
	m_kMapCombatZoneTargetSign.clear();
	SetStatus(STATE_CLOSED);

	if (m_pkCombatZoneEvent)
	{
		event_cancel(&m_pkCombatZoneEvent);
		m_pkCombatZoneEvent = NULL;
	}
}

struct FuncFlash
{
	FuncFlash()
	{}

	void operator () (LPDESC d)
	{
		if (d->GetCharacter() && !CCombatZoneManager::instance().IsCombatZoneMap(d->GetCharacter()->GetMapIndex()))
			CCombatZoneManager::instance().SendCombatZoneInfoPacket(d->GetCharacter(), COMBAT_ZONE_SUB_HEADER_FLASH_ON_MINIMAP, parse_array());	
	}
};

void CCombatZoneManager::Flash()
{
	const DESC_MANAGER::DESC_SET & f = DESC_MANAGER::instance().GetClientSet();
	std::for_each(f.begin(), f.end(), FuncFlash());
}

void CCombatZoneManager::CalculatePointsByKiller(LPCHARACTER ch, bool isAttachedTargetSign)
{
	ch->SetCombatZonePoints(ch->GetCombatZonePoints() + (isAttachedTargetSign ? COMBAT_ZONE_ADD_POINTS_TARGET_KILLING : COMBAT_ZONE_ADD_POINTS_NORMAL_KILLING));
	ch->UpdatePacket();
}

void CCombatZoneManager::ActTargetSignMap(LPCHARACTER ch, DWORD bType)
{
	switch (bType)
	{
		case COMBAT_ZONE_ADD_LEAVING_TARGET:
			m_kMapCombatZoneTargetSign.insert(std::make_pair(ch->GetName(), ch->GetVID()));
			break;
		case COMBAT_ZONE_REMOVE_LEAVING_TARGET:
			m_kMapCombatZoneTargetSign.erase(ch->GetName());
			break;	
	}
}

void CCombatZoneManager::OnDead(LPCHARACTER pkKiller, LPCHARACTER pkVictim)
{
	if (!pkKiller || !pkVictim || !pkKiller->IsPC())
		return;

	if (!pkVictim->IsPC())
	{
		DWORD iMonstersKilled = pkKiller->GetQuestFlag(COMBAT_ZONE_FLAG_MONSTERS_KILLED);
		if (iMonstersKilled < COMBAT_ZONE_MONSTER_KILL_MAX_LIMIT)
		{
			iMonstersKilled += 1;
			pkKiller->SetQuestFlag(COMBAT_ZONE_FLAG_MONSTERS_KILLED, iMonstersKilled);
			//pkKiller->ChatPacket(CHAT_TYPE_NOTICE, LC_TEXT("cz_current_monsters_killed_chat"), iMonstersKilled, COMBAT_ZONE_MONSTER_KILL_MAX_LIMIT);
			return;
		}
	}

	if (CCombatZoneManager::instance().IsCombatZoneMap(pkKiller->GetMapIndex()))
	{
		if (!IsCombatZoneMap(pkVictim->GetMapIndex()))
			return;
		
		char c_pszTime[128];
		snprintf(c_pszTime, sizeof(c_pszTime), COMBAT_ZONE_FLAG_KILL_LAST_TIME, pkVictim->GetPlayerID());
		int dwKillLastTime = pkKiller->GetQuestFlag(c_pszTime);
		
		CCombatZoneManager::instance().RemoveAffect(pkVictim);
		
		itertype(m_kMapCombatZoneTargetSign) it = m_kMapCombatZoneTargetSign.find(pkVictim->GetName());
		bool isAttachedTargetSign = it != m_kMapCombatZoneTargetSign.end();
		
		if (isAttachedTargetSign)
			CCombatZoneManager::instance().ActTargetSignMap(pkVictim, COMBAT_ZONE_REMOVE_LEAVING_TARGET);
		
		if (get_global_time() < dwKillLastTime)
		{
			pkKiller->ChatPacket(CHAT_TYPE_NOTICE, LC_TEXT("You don't receive any points for this player. wait for %d minutes"), (COMBAT_ZONE_WAIT_TIME_KILL_AGAIN_PLAYER / 60));
		}
		else
		{
			CCombatZoneManager::instance().CalculatePointsByKiller(pkKiller, isAttachedTargetSign);
			pkKiller->ChatPacket(CHAT_TYPE_NOTICE, LC_TEXT("You currently have %d point(s). Your total score is %d"), (isAttachedTargetSign ? COMBAT_ZONE_ADD_POINTS_TARGET_KILLING : COMBAT_ZONE_ADD_POINTS_NORMAL_KILLING), pkKiller->GetCombatZonePoints());
			pkKiller->SetQuestFlag(c_pszTime, get_global_time() + COMBAT_ZONE_WAIT_TIME_KILL_AGAIN_PLAYER);	
		}

		pkVictim->SetCombatZoneDeaths(pkVictim->GetCombatZoneDeaths() + COMBAT_ZONE_ADD_DEATHS_POINTS);
		pkVictim->SetCombatZonePoints(pkVictim->GetCombatZonePoints() / COMBAT_ZONE_DIVIDE_NUM_POINTS);
		pkVictim->UpdatePacket();

		if (pkVictim->GetCombatZonePoints())
			pkVictim->ChatPacket(CHAT_TYPE_NOTICE, LC_TEXT("You have lost %d points"), pkVictim->GetCombatZonePoints());
	}
}

void CCombatZoneManager::RemoveAffect(LPCHARACTER ch)
{
	if (!ch)
		return;
	
	const DWORD m_pkAffectCombatZone[3] = {
		AFFECT_COMBAT_ZONE_MOVEMENT, 
		AFFECT_COMBAT_ZONE_POTION, 
		AFFECT_COMBAT_ZONE_DEFENSE
	};
	
	for (int i=0; i<_countof(m_pkAffectCombatZone); i++)
	{
		// the battle potion adds two affects of the same type (POINT_MAX_HP and
		// POINT_ATT_GRADE_BONUS), so remove every affect of the type, not only the
		// first one FindAffect() returns
		const CAffect* pAffect;
		int iGuard = 8;

		while (iGuard-- > 0 && (pAffect = ch->FindAffect(m_pkAffectCombatZone[i])) != NULL)
			ch->RemoveAffect(const_cast<CAffect*>(pAffect));
	}
			
	if (ch->FindAffect(AFFECT_MOUNT))
	{
		ch->RemoveAffect(AFFECT_MOUNT);
		ch->RemoveAffect(AFFECT_MOUNT_BONUS);
		ch->MountVnum(0);
	}
		
	if (ch->IsPolymorphed())
	{
		ch->SetPolymorph(0);
		ch->RemoveAffect(AFFECT_POLYMORPH);
	}
			
	if (ch->IsHorseRiding())
		ch->StopRiding();
}

void CCombatZoneManager::OnLogout(LPCHARACTER ch)
{
	if (!ch)
		return;

	if (CCombatZoneManager::instance().IsCombatZoneMap(ch->GetMapIndex()))
	{
		CCombatZoneManager::instance().RemoveAffect(ch);

		CCombatZoneManager::instance().ActTargetSignMap(ch, COMBAT_ZONE_REMOVE_LEAVING_TARGET);
		ch->SetCombatZoneDeaths(0);
		ch->SetCombatZonePoints(0);
	}
}

void CCombatZoneManager::OnLogin(LPCHARACTER ch)
{
	if (!ch)
		return;
	
	if (CCombatZoneManager::instance().IsCombatZoneMap(ch->GetMapIndex()))
	{
		CCombatZoneManager::instance().RemoveAffect(ch);

		if (!CCombatZoneManager::instance().IsRunning() || g_bChannel != COMBAT_ZONE_NEED_CHANNEL)
		{
			ch->WarpSet(EMPIRE_START_X(ch->GetEmpire()), EMPIRE_START_Y(ch->GetEmpire()));
			return;
		}

		LPITEM pCostumeMount = ch->GetWear(WEAR_COSTUME_MOUNT);
		if (pCostumeMount != NULL)
			ch->UnequipItem(pCostumeMount);
		
		CCombatZoneManager::instance().ActTargetSignMap(ch, COMBAT_ZONE_REMOVE_LEAVING_TARGET);
		CCombatZoneManager::instance().RefreshLeavingTargetSign(ch);
#if defined(COMBAT_ZONE_SET_SKILL_PERFECT)
		CCombatZoneManager::instance().AppendSkillCache(ch); // All players' skills are set to 'Perfect Master',
#endif		

		DWORD ADDED_DEFENSE = (DEF_ADDED_BONUS - (DEF_MULTIPLIER * (ch->GetLevel() - COMBAT_ZONE_MIN_LEVEL)) - (ch->GetLevel() - COMBAT_ZONE_MIN_LEVEL));
		ch->AddAffect(AFFECT_COMBAT_ZONE_DEFENSE, POINT_DEF_GRADE, (ADDED_DEFENSE < 0 ? 0 : ADDED_DEFENSE), AFF_NONE, INFINITE_AFFECT_DURATION, 0, false, false);
		ch->UpdatePacket();
	}
	else
	{
		// stale combat zone affects saved in the database before the character left
		// the zone: the character is on a normal map now, so drop them at login
		if (ch->FindAffect(AFFECT_COMBAT_ZONE_MOVEMENT) ||
			ch->FindAffect(AFFECT_COMBAT_ZONE_DEFENSE) ||
			ch->FindAffect(AFFECT_COMBAT_ZONE_POTION))
			CCombatZoneManager::instance().RemoveAffect(ch);
	}

	if (ch->GetQuestFlag("event_battle_field.is_in") == 1 && !IsCombatZoneMap(ch->GetMapIndex()))
	{
		ch->SetQuestFlag("event_battle_field.is_in", 0);
		ch->SetQuestFlag("event_battle_field.skill_levels_cached", 0);
		SetSkill(ch, COMBAT_ZONE_GET_SKILL_BACK_BY_CACHE);
	}
}

const DWORD * CCombatZoneManager::GetSkillList(LPCHARACTER ch)
{
	static const DWORD matrixArraySkill[JOB_MAX_NUM][SKILL_GROUP_MAX_NUM][SKILL_COUNT_INDEX] =
	{
		{ {	1,	2,	3,	4,	5,	6	}, {	16,	17,	18,	19,	20,	21	} }, // WARRIOR
		{ {	31,	32,	33,	34,	35,	36	}, {	46,	47,	48,	49,	50,	51	} }, // ASSASSIN
		{ {	61,	62,	63,	64,	65,	66	}, {	76,	77,	78,	79,	80,	81	} }, // SURA
		{ {	91,	92,	93,	94,	95,	96	}, {	106,107,108,109,110,111	} }, // SHAMAN
#if defined(ENABLE_WOLFMAN_CHARACTER)
		{ { 170,171,172,173,174,175 }, {	170,171,172,173,174,175 } } // WOLFMAN
#endif
	};
	return matrixArraySkill[ch->GetJob()][ch->GetSkillGroup() - 1];
}

void CCombatZoneManager::AppendSkillCache(LPCHARACTER ch)
{
	if (ch->GetSkillGroup() == 0)
		return;

	const DWORD * matrixArraySkill = CCombatZoneManager::instance().GetSkillList(ch);
	
	if (ch->GetQuestFlag("event_battle_field.skill_levels_cached") == 0)
	{
		char szFlagName[32 + 1];
		for (BYTE i = 0; i < SKILL_COUNT_INDEX; ++i)
		{
			snprintf(szFlagName, sizeof(szFlagName), "event_battle_field.skill_level%d", i);
			ch->SetQuestFlag(szFlagName, ch->GetSkillLevel(matrixArraySkill[i]));
		}

		ch->SetQuestFlag("event_battle_field.skill_levels_cached", 1);
	}

	ch->SetQuestFlag("event_battle_field.is_in", 1);

	CCombatZoneManager::instance().SetSkill(ch, COMBAT_ZONE_SET_SKILL_MAX_LEVEL);
}

void CCombatZoneManager::SetSkill(LPCHARACTER ch, DWORD bState)
{
	if (ch->GetSkillGroup() == 0)
		return;

	const DWORD * matrixArraySkill = CCombatZoneManager::instance().GetSkillList(ch);
	switch (bState)
	{
		case COMBAT_ZONE_SET_SKILL_MAX_LEVEL:
		{
			for (int i = 0; i < SKILL_COUNT_INDEX; ++i)
				ch->SetSkillLevel(matrixArraySkill[i], SKILL_MAX_LEVEL);	
		}
		break;

		case COMBAT_ZONE_GET_SKILL_BACK_BY_CACHE:
		{
			char szFlagName[32 + 1];
			for (BYTE i = 0; i < SKILL_COUNT_INDEX; ++i)
			{
				snprintf(szFlagName, sizeof(szFlagName), "event_battle_field.skill_level%d", i);
				int iSkillLevel = ch->GetQuestFlag(szFlagName);
				ch->SetSkillLevel(matrixArraySkill[i], iSkillLevel);
			}
		}
		break;
	}

	ch->ComputePoints();
	ch->SkillLevelPacket();
}

void CCombatZoneManager::OnRestart(LPCHARACTER ch, int subcmd)
{
	if (!ch)
		return;
	
	if (ch->GetCombatZoneDeaths() == COMBAT_ZONE_MAX_DEATHS_TO_INCREASE_TIMER_RESTART - 1)
		ch->SetCombatZoneDeaths(0);

	int iTimeToDead = (event_time(ch->m_pkDeadEvent) / passes_per_sec);
	int iSecondsRequestToWait = 170 - (ch->GetCombatZoneDeaths() * COMBAT_ZONE_INCREASE_SECONDS_RESTART);

	switch (subcmd)
	{
		case SCMD_RESTART_HERE:
		{
			if (iTimeToDead > iSecondsRequestToWait)
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You cannot restart yet. Please wait another %d seconds"), (iTimeToDead - iSecondsRequestToWait));
				return;
			}

			ON_SUCCES_RESTART(ch);
			ch->RestartAtSamePos();
			ch->PointChange(POINT_HP, (ch->GetMaxHP() / 2) - ch->GetHP()); // 50%
			ch->ReviveInvisible(3);
		}
		break;

		case SCMD_RESTART_TOWN:
		{
			if (iTimeToDead > iSecondsRequestToWait)
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You cannot restart Town yet. Please wait another %d seconds"), (iTimeToDead - iSecondsRequestToWait));
				return;
			}

			DWORD dwIndex = GetRandomPos();

			ON_SUCCES_RESTART(ch);
			ch->PointChange(POINT_HP, (ch->GetMaxHP() - ch->GetHP())); // 100%
			ch->Show(COMBAT_ZONE_MAP_INDEX, objectPos[dwIndex].x, objectPos[dwIndex].y, 0);
			ch->Stop();
			ch->UpdatePacket();
		}
		break;
			
		case SCMD_RESTART_COMBAT_ZONE:
		{
			if (!CCombatZoneManager::instance().IsCombatZoneMap(ch->GetMapIndex()))
				return;
			
			if (!ch->CountSpecifyItem(ITEM_COMBAT_ZONE_REINCARNATION))
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You need a %s to revive instantly"), ITEM_MANAGER::instance().GetTable(ITEM_COMBAT_ZONE_REINCARNATION)->szLocaleName);
				return;
			}
			
			ON_SUCCES_RESTART(ch);
			ch->RemoveSpecifyItem(ITEM_COMBAT_ZONE_REINCARNATION, 1);
			ch->RestartAtSamePos();
			ch->PointChange(POINT_HP, (ch->GetMaxHP() - ch->GetHP())); // 100%
			ch->ReviveInvisible(3);
		}
		break;
	}
}

void CCombatZoneManager::ShowCurrentTimeZone(LPCHARACTER ch)
{
	if (!ch)
		return;

	time_t currentTime;
	struct tm *localTime;
	time(&currentTime);
	localTime = localtime(&currentTime);
	
	//ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("Current local timezone on server: %s"), asctime(localTime));
}

/************************************************************************/
/* MEMBER ACTION														*/
/************************************************************************/
void CCombatZoneManager::RequestAction(LPCHARACTER ch, const char* c_pData)
{
	TPacketCGCombatZoneRequestAction * p = (TPacketCGCombatZoneRequestAction *)c_pData;
	
	if (!ch)
		return;
	
	switch (p->action)
	{
		case COMBAT_ZONE_ACTION_OPEN_RANKING:
#if defined(COMBAT_ZONE_SHOW_SERVER_TIME_ZONE_ON_CHAT)
			ShowCurrentTimeZone(ch);
#endif
			CCombatZoneManager::instance().SendCombatZoneInfoPacket(ch, COMBAT_ZONE_SUB_HEADER_OPEN_RANKING, parse_array(ch->GetRealCombatZonePoints(), (ch->GetQuestFlag(COMBAT_ZONE_FLAG_WAIT_TIME_REQUEST_POTION) > 0) ? ch->GetQuestFlag(COMBAT_ZONE_FLAG_WAIT_TIME_REQUEST_POTION) - get_global_time() : 0, ch->GetQuestFlag(COMBAT_ZONE_FLAG_MONSTERS_KILLED), COMBAT_ZONE_MONSTER_KILL_MAX_LIMIT));
			CCombatZoneManager::instance().RequestRanking(ch, COMBAT_ZONE_TYPE_RANKING_WEEKLY);
			return;
			
		case COMBAT_ZONE_ACTION_CHANGE_PAGE_RANKING:
		{
			switch (p->value)
			{
				case COMBAT_ZONE_TYPE_RANKING_WEEKLY: 
					CCombatZoneManager::instance().RequestRanking(ch, COMBAT_ZONE_TYPE_RANKING_WEEKLY);
					return;

				case COMBAT_ZONE_TYPE_RANKING_ALL: 
					CCombatZoneManager::instance().RequestRanking(ch, COMBAT_ZONE_TYPE_RANKING_ALL); 
					return;

				default:
					return;
			}
		}
			
		case COMBAT_ZONE_ACTION_PARTICIPATE:
			CCombatZoneManager::instance().Join(ch);
			return;
		
		case COMBAT_ZONE_ACTION_LEAVE:
			CCombatZoneManager::instance().Leave(ch);
			return;
			
		case COMBAT_ZONE_ACTION_REQUEST_POTION:
			CCombatZoneManager::instance().RequestPotion(ch);
			return;

		default:
			return;
	}
}

void CCombatZoneManager::Announcement(const char * format, ...)
{
	if (!format)
		return;

	char szBuf[CHAT_MAX_LEN + 1];
	va_list args;

	va_start(args, format);
	vsnprintf(szBuf, sizeof(szBuf), format, args);
	va_end(args);
	SendNoticeMap(szBuf, COMBAT_ZONE_MAP_INDEX, true);
}

bool CCombatZoneManager::IsCombatZoneMap(int iMapIndex)
{
	if (iMapIndex == COMBAT_ZONE_MAP_INDEX)
		return true;
		
	return false;
}

/************************************************************************/
/* GUI RANKING IN-GAME													*/
/************************************************************************/
void CCombatZoneManager::RequestRanking(LPCHARACTER ch, DWORD bType)
{
	char szQuery[QUERY_MAX_LEN + 1];
	switch (bType)
	{
		case COMBAT_ZONE_TYPE_RANKING_WEEKLY:
			snprintf(szQuery, sizeof(szQuery), "player.combat_zone_ranking_weekly");		
			break;
		case COMBAT_ZONE_TYPE_RANKING_ALL:
			snprintf(szQuery, sizeof(szQuery), "player.combat_zone_ranking_general");
			break;
	}

	std::unique_ptr<SQLMsg> pMsg(DBManager::instance().DirectQuery("SELECT * FROM %s ORDER BY memberPoints DESC LIMIT %d", szQuery, COMBAT_ZONE_MAX_ROWS_RANKING));
	if (pMsg->uiSQLErrno != 0)
		return;
	
	MYSQL_ROW row;
	DWORD i = 0;
	
	TPacketGCCombatZoneRankingData p;
	p.header = HEADER_GC_RANKING_COMBAT_ZONE;

	while ((row = mysql_fetch_row(pMsg->Get()->pSQLResult)))
	{
		p.rankingData[i] = TPacketGCCombatZoneRanking();;
		p.rankingData[i].rank = i;
		strncpy(p.rankingData[i].name, row[0], sizeof(p.rankingData[i].name));
		str_to_number(p.rankingData[i].empire, row[1]);		
		str_to_number(p.rankingData[i].points, row[2]);	
		i++;
	}

	if (pMsg->Get()->uiNumRows < COMBAT_ZONE_MAX_ROWS_RANKING)
	{
		while (i < COMBAT_ZONE_MAX_ROWS_RANKING)
		{
			p.rankingData[i] = TPacketGCCombatZoneRanking();
			p.rankingData[i].rank = COMBAT_ZONE_EMPTY_VALUE_ROW;
			strncpy(p.rankingData[i].name, "", sizeof(p.rankingData[i].name));
			p.rankingData[i].empire = COMBAT_ZONE_EMPTY_VALUE_ROW;
			p.rankingData[i].points = COMBAT_ZONE_EMPTY_VALUE_ROW;
			i++;
		}
	}
	
	std::unique_ptr<SQLMsg> pFindSQL(DBManager::instance().DirectQuery(
		"SELECT memberName, memberEmpire, memberPoints, "
		"FIND_IN_SET (memberPoints, (SELECT GROUP_CONCAT(memberPoints ORDER BY memberPoints DESC) "
			"FROM %s)) AS rank "
		"FROM %s WHERE memberName = '%s'", szQuery, szQuery, ch->GetName()
	));
	
	BYTE bLastSlot = COMBAT_ZONE_MAX_ROWS_RANKING;
	if (pFindSQL->Get()->uiNumRows > 0)
	{
		MYSQL_ROW rows = mysql_fetch_row(pFindSQL->Get()->pSQLResult);
		
		p.rankingData[bLastSlot] = TPacketGCCombatZoneRanking();;
		str_to_number(p.rankingData[bLastSlot].rank, rows[3]);	
		strncpy(p.rankingData[bLastSlot].name, rows[0], sizeof(p.rankingData[bLastSlot].name));
		str_to_number(p.rankingData[bLastSlot].empire, rows[1]);		
		str_to_number(p.rankingData[bLastSlot].points, rows[2]);	
	}
	else
	{
		p.rankingData[bLastSlot] = TPacketGCCombatZoneRanking();
		p.rankingData[bLastSlot].rank = COMBAT_ZONE_EMPTY_VALUE_ROW;
		strncpy(p.rankingData[bLastSlot].name, "", sizeof(p.rankingData[bLastSlot].name));
		p.rankingData[bLastSlot].empire = COMBAT_ZONE_EMPTY_VALUE_ROW;
		p.rankingData[bLastSlot].points = COMBAT_ZONE_EMPTY_VALUE_ROW;
	}

	ch->GetDesc()->Packet(&p, sizeof(p));
}

std::string GetRowMysqlString(DWORD bState)
{
	switch(bState) 
	{
		case COMBAT_ZONE_GET_POINTS:
			return "combat_zone_points"; 
		case COMBAT_ZONE_GET_RANK:
			return "combat_zone_rank";
	}

	return "";
}

DWORD CCombatZoneManager::GetValueByType(LPCHARACTER ch, int bState)
{
	if (ch->GetDesc() != NULL)
	{
		std::unique_ptr<SQLMsg> pMsg(DBManager::instance().DirectQuery("SELECT %s FROM player.player WHERE id = %d", GetRowMysqlString(bState).c_str(), ch->GetPlayerID()));
		if (!pMsg->Get()->uiNumRows)
			return 0;

		return atoi(mysql_fetch_row(pMsg->Get()->pSQLResult)[0]);
	}

	return 0;
}

bool CCombatZoneManager::GetIsWeekend()
{
	time_t ct = get_global_time();
	struct tm tm = *localtime(&ct);
	int dwArray[4] = { 0, 23, 59, 58 };
	return (tm.tm_wday == dwArray[PAD_DAY] && tm.tm_hour == dwArray[PAD_HOUR] && tm.tm_min == dwArray[PAD_MIN] && (tm.tm_sec == dwArray[PAD_SEC] || tm.tm_sec == 59));
}

// NOTE: despite the name this does not only check. For the battle potion it applies
// the affects AND consumes the item, then returns false so the generic use path in
// CHARACTER::UseItem() stops. There is exactly one call site (char_item.cpp).
bool CCombatZoneManager::CanUseItem(LPCHARACTER ch, LPITEM item)
{
	if (!ch || !item)
		return false;

	switch (item->GetVnum())
	{
		case ITEM_COMBAT_ZONE_BATTLE_POTION:
		{
			if (!CCombatZoneManager::instance().IsCombatZoneMap(ch->GetMapIndex()))
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You can only use this item in the Combat Zone"));
				return false;
			}

			if (!CCombatZoneManager::instance().IsRunning())
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("You cannot use this item while the Combat Zone is closed"));
				return false;
			}
			
			if (ch->FindAffect(AFFECT_COMBAT_ZONE_POTION))
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("The effect is still active"));
				return false;
			}
			
			ch->AddAffect(AFFECT_COMBAT_ZONE_POTION, POINT_MAX_HP, BATTLE_POTION_MAX_HP, AFF_NONE, INFINITE_AFFECT_DURATION, 0, 0, true);
			ch->AddAffect(AFFECT_COMBAT_ZONE_POTION, POINT_ATT_GRADE_BONUS, BATTLE_POTION_MAX_ATT, AFF_NONE, INFINITE_AFFECT_DURATION, 0, 0, false);
			// consume the stack the player actually used: RemoveSpecifyItem() takes the
			// first inventory cell with this vnum, which can be a different stack
			if (item->GetCount() > 1)
				item->SetCount(item->GetCount() - 1);
			else
				ITEM_MANAGER::instance().RemoveItem(item);
#if defined(COMBAT_ZONE_SHOW_EFFECT_POTION)
			// PORT NOTE: SE_COMBAT_ZONE_POTION is not defined in either tree (it lived in GForge's common headers).
			//ch->EffectPacket(SE_COMBAT_ZONE_POTION);
#endif

			// the potion has already been applied and consumed here: returning true would
			// let UseItemEx run the generic USE_POTION branch and eat a second potion
			return false;
		}

/* 		case ITEM_COMBAT_ZONE_FIELD_BOX_1:
		case ITEM_COMBAT_ZONE_FIELD_BOX_2:
		case ITEM_COMBAT_ZONE_WOODEN_CHEST:
		{
			std::vector <DWORD> dwVnums;
			std::vector <DWORD> dwCounts;
			std::vector <LPITEM> item_gets(NULL);
			int count = 0;
			
			if (ch->GiveItemFromSpecialItemGroup(item->GetVnum(), dwVnums, dwCounts, item_gets, count))
			{
				item->SetSocket(0, item->GetSocket(0) + 1);

				if (item->GetSocket(0) >= COMBAT_ZONE_CHEST_MAX_OPENED)
				{
					ITEM_MANAGER::instance().RemoveItem(item, "REMOVE (COMBAT_ZONE_ITEM_CHEST)");
					return false;
				}
			}
			else
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_TEXT("There are no items in this box"));
				return false;
			}
		}
		break; */
	}
	
	return true;
}

DWORD CCombatZoneManager::GetFirstDayHour()
{
	time_t time_now = time(NULL);
	tm * time_struct = localtime(&time_now);
	time_struct->tm_hour = 0;
	time_struct->tm_min = 0;
	time_struct->tm_sec = 0;

	time_t time_stamp_hour = mktime(time_struct);
    return time_stamp_hour;
}

DWORD CCombatZoneManager::GetCurrentDay()
{
	time_t ct = get_global_time();
	struct tm tm = *localtime(&ct);
	
	switch (tm.tm_wday)
	{
		case 0:
			return DAY_SUNDAY;
		case 1:
			return DAY_MONDAY;
		case 2:
			return DAY_TUESDAY;
		case 3:
			return DAY_WEDNESDAY;
		case 4:
			return DAY_THURSDAY;
		case 5:
			return DAY_FRIDAY;
		case 6:
			return DAY_SATURDAY;
	}

	return 0;
}
