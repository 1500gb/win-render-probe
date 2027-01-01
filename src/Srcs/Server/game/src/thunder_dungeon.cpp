/**
* Filename: thunder_dungeon.cpp
* Author: Owsap
**/

#include "stdafx.h"

#if defined(__THUNDER_DUNGEON__)
#include "thunder_dungeon.h"

#include "char.h"
#include "char_manager.h"
#include "sectree_manager.h"

#include "config.h"
#include "utils.h"

EVENTINFO(THDungeonEventInfo)
{
	CThunderDungeon* pTHDungeon;
	THDungeonEventInfo()
		:pTHDungeon(nullptr)
	{
	}
};

EVENTFUNC(THDungeonGuardianEvent)
{
	THDungeonEventInfo* pInfo = dynamic_cast<THDungeonEventInfo*>(event->info);
	if (!pInfo)
	{
		sys_err("THDungeonGuardianEvent: <Factor> NULL Pointer");
		return 0;
	}

	CThunderDungeon* pTHDungeon = pInfo->pTHDungeon;
	pTHDungeon->SpawnGuardian();

	return PASSES_PER_SEC(CThunderDungeon::GUARDIAN_MOVE_SEC);
}

EVENTFUNC(THDungeonPortalEvent)
{
	THDungeonEventInfo* pInfo = dynamic_cast<THDungeonEventInfo*>(event->info);
	if (!pInfo)
	{
		sys_err("THDungeonPortalEvent: <Factor> NULL Pointer");
		return 0;
	}

	CThunderDungeon* pTHDungeon = pInfo->pTHDungeon;
	DWORD dwPortalVID = pTHDungeon->GetPortalVID();

	if (dwPortalVID != 0)
	{
		if (LPCHARACTER pPortal = CHARACTER_MANAGER::Instance().Find(dwPortalVID))
		{
			M2_DESTROY_CHARACTER(pPortal);

			if (test_server)
			{
				char szBuf[256] = {};
				snprintf(szBuf, sizeof(szBuf), "<Thunder Dungeon> %s vanished!", LC_MOB(CThunderDungeon::PORTAL_VNUM));
				SendNoticeMap(szBuf, MAP_MT_TH_DUNGEON_01, false);
			}
		}
	}

	pTHDungeon->BeginGuardianEvent();
	return 0;
}

CThunderDungeon::CThunderDungeon()
{
	m_vGuardianPos.clear();

	m_dwGuardianVID = 0;
	m_dwPortalVID = 0;

	m_pGuardianEvent = nullptr;
	m_pPortalEvent = nullptr;
}

CThunderDungeon::~CThunderDungeon()
{
	Destroy();
}

void CThunderDungeon::Initialize()
{
	LPSECTREE_MAP pSectree = SECTREE_MANAGER::Instance().GetMap(MAP_MT_TH_DUNGEON_01);
	if (!pSectree)
		return;

	const int iBaseX = pSectree->m_setting.iBaseX;
	const int iBaseY = pSectree->m_setting.iBaseY;

	m_vGuardianPos.reserve(MAP_ROOMS);
	for (const PIXEL_POSITION& rkPos : MAP_ROOM_POS)
	{
		m_vGuardianPos.emplace_back(PIXEL_POSITION
			{ iBaseX + rkPos.x * 100, iBaseY + rkPos.y * 100, 0 }
		);
	}

	SpawnGuardian();
	BeginGuardianEvent();
}

void CThunderDungeon::Destroy()
{
	m_vGuardianPos.clear();

	m_dwGuardianVID = 0;
	m_dwPortalVID = 0;

	SetGuardianEvent(nullptr);
	SetPortalEvent(nullptr);
}

void CThunderDungeon::BeginGuardianEvent()
{
	THDungeonEventInfo* pEventInfo = AllocEventInfo<THDungeonEventInfo>();
	pEventInfo->pTHDungeon = this;
	SetGuardianEvent(event_create(THDungeonGuardianEvent, pEventInfo, PASSES_PER_SEC(PORTAL_OPEN_SEC)));
}

void CThunderDungeon::SpawnGuardian()
{
	if (m_vGuardianPos.empty())
	{
		sys_err("No valid positions for guardian.");
		return;
	}

	if (m_dwGuardianVID != 0)
	{
		if (LPCHARACTER pGuardian = CHARACTER_MANAGER::instance().Find(m_dwGuardianVID))
		{
			M2_DESTROY_CHARACTER(pGuardian);

			if (test_server)
			{
				char szBuf[256];
				snprintf(szBuf, sizeof(szBuf), "<Thunder Dungeon> %s is moving again!", LC_MOB(GUARDIAN_VNUM));
				SendNoticeMap(szBuf, MAP_MT_TH_DUNGEON_01, false);
			}
		}
	}

	static std::mt19937 rng(std::random_device{}());
	std::uniform_int_distribution<size_t> dist(0, m_vGuardianPos.size() - 1);
	const PIXEL_POSITION& rkPos = m_vGuardianPos[dist(rng)];

	LPCHARACTER pGuardian = CHARACTER_MANAGER::instance().SpawnMob(GUARDIAN_VNUM, MAP_MT_TH_DUNGEON_01, rkPos.x, rkPos.y, rkPos.z);
	if (!pGuardian)
	{
		sys_err("Failed to spawn guardian (%u) at %d, %d", GUARDIAN_VNUM, rkPos.x, rkPos.y);
		return;
	}

	if (test_server)
	{
		char szBuf[256];
		snprintf(szBuf, sizeof(szBuf), "<Thunder Dungeon> %s spawned at (%d, %d)", LC_MOB(pGuardian->GetRaceNum()), rkPos.x, rkPos.y);
		SendNoticeMap(szBuf, MAP_MT_TH_DUNGEON_01, false);
	}

	pGuardian->SetLastAttacked(0);
	m_dwGuardianVID = pGuardian->GetVID();
}

void CThunderDungeon::SpawnPortal(LPCHARACTER pGuardian)
{
	if (!pGuardian)
		return;

	if (pGuardian->GetVID() != m_dwGuardianVID)
		return;

	const PIXEL_POSITION kPos = { pGuardian->GetX(), pGuardian->GetY(), pGuardian->GetZ() };

	LPCHARACTER pPortal = CHARACTER_MANAGER::instance().SpawnMob(PORTAL_VNUM, MAP_MT_TH_DUNGEON_01, kPos.x, kPos.y, kPos.z);
	if (!pPortal)
	{
		sys_err("Failed to spawn portal %u at %d, %d", PORTAL_VNUM, kPos.x, kPos.y);
		return;
	}

	if (test_server)
	{
		char szBuf[256];
		snprintf(szBuf, sizeof(szBuf), "<Thunder Dungeon> %s spawned at (%d, %d)", LC_MOB(PORTAL_VNUM), kPos.x, kPos.y);
		SendNoticeMap(szBuf, MAP_MT_TH_DUNGEON_01, false);
	}

	SetGuardianEvent(nullptr);

	m_dwPortalVID = pPortal->GetVID();

	THDungeonEventInfo* pEventInfo = AllocEventInfo<THDungeonEventInfo>();
	pEventInfo->pTHDungeon = this;
	SetPortalEvent(event_create(THDungeonPortalEvent, pEventInfo, PASSES_PER_SEC(PORTAL_OPEN_SEC)));
}

void CThunderDungeon::SetGuardianEvent(LPEVENT pEvent)
{
	if (m_pGuardianEvent)
		event_cancel(&m_pGuardianEvent);

	m_pGuardianEvent = pEvent;
}

void CThunderDungeon::SetPortalEvent(LPEVENT pEvent)
{
	if (m_pPortalEvent)
		event_cancel(&m_pPortalEvent);

	m_pPortalEvent = pEvent;
}
#endif
