#include "stdafx.h"
#include "utils.h"
#include "config.h"
#include "char.h"
#include "packet.h"
#include "desc_client.h"
#include "buffer_manager.h"
#include "char_manager.h"
#include "db.h"
#include "guild.h"
#include "guild_manager.h"
#include "affect.h"
#include "p2p.h"
#include "questmanager.h"
#include "building.h"
#include "locale_service.h"
#include "log.h"
#include "questmanager.h"
#if defined(__GUILDRENEWAL_SYSTEM__)
#	include "sectree_manager.h"
#	include "item.h"
#endif

SGuildMember::SGuildMember(LPCHARACTER ch, BYTE grade, DWORD offer_exp
#if defined(__GUILD_DONATE_ATTENDANCE__)
	, DWORD join_time
	, DWORD attendance_time
	, DWORD donate_time
	, BYTE donate_count
#endif
)
	: pid(ch->GetPlayerID())
	, grade(grade)
	, is_general(0)
	, job(ch->GetJob())
	, level(ch->GetLevel())
	, offer_exp(offer_exp)
	, name(ch->GetName())
#if defined(__GUILD_DONATE_ATTENDANCE__)
	, join_time(join_time)
	, attendance_time(attendance_time)
	, donate_time(donate_time)
	, donate_count(donate_count)
#endif
{
}

SGuildMember::SGuildMember(DWORD pid, BYTE grade, BYTE is_general, BYTE job, BYTE level, DWORD offer_exp, char* name
#if defined(__GUILD_DONATE_ATTENDANCE__)
	, DWORD join_time
	, DWORD attendance_time
	, DWORD donate_time
	, BYTE donate_count
#endif
)
	: pid(pid)
	, grade(grade)
	, is_general(is_general)
	, job(job), level(level)
	, offer_exp(offer_exp)
	, name(name)
#if defined(__GUILD_DONATE_ATTENDANCE__)
	, join_time(join_time)
	, attendance_time(attendance_time)
	, donate_time(donate_time)
	, donate_count(donate_count)
#endif
{
}

namespace
{
	struct FGuildNameSender
	{
		FGuildNameSender(DWORD id, const char* guild_name) : id(id), name(guild_name)
		{
			p.header = HEADER_GC_GUILD;
			p.subheader = GUILD_SUBHEADER_GC_GUILD_NAME;
			p.size = sizeof(p) + sizeof(DWORD) + GUILD_NAME_MAX_LEN;
		}

		void operator() (LPCHARACTER ch)
		{
			LPDESC d = ch->GetDesc();

			if (d)
			{
				d->BufferedPacket(&p, sizeof(p));
				d->BufferedPacket(&id, sizeof(id));
				d->Packet(name, GUILD_NAME_MAX_LEN);
			}
		}

		DWORD id;
		const char* name;
		TPacketGCGuild p;
	};
}

CGuild::CGuild(TGuildCreateParameter& cp)
{
	Initialize();

	m_general_count = 0;

	m_iMemberCountBonus = 0;

	strlcpy(m_data.name, cp.name, sizeof(m_data.name));
	m_data.master_pid = cp.master->GetPlayerID();
#if defined(__GUILD_RANKING__)
	m_data.empire = cp.master->GetEmpire();
#endif
	strlcpy(m_data.grade_array[0].grade_name, LC_STRING("길드장"), sizeof(m_data.grade_array[0].grade_name));
#if defined(__GUILDRENEWAL_SYSTEM__)
	m_data.grade_array[0].auth_flag = GUILD_AUTH_ADD_MEMBER | GUILD_AUTH_REMOVE_MEMBER | GUILD_AUTH_NOTICE | GUILD_AUTH_USE_SKILL | GUILD_AUTH_WAR | GUILD_AUTH_BANK;
#else
	m_data.grade_array[0].auth_flag = GUILD_AUTH_ADD_MEMBER | GUILD_AUTH_REMOVE_MEMBER | GUILD_AUTH_NOTICE | GUILD_AUTH_USE_SKILL;
#endif

	for (int i = 1; i < GUILD_GRADE_COUNT; ++i)
	{
		strlcpy(m_data.grade_array[i].grade_name, LC_STRING("길드원"), sizeof(m_data.grade_array[i].grade_name));
		m_data.grade_array[i].auth_flag = 0;
	}

	std::unique_ptr<SQLMsg> pmsg(DBManager::instance().DirectQuery(
		"INSERT INTO `guild%s` (`name`, `master`"
#if defined(__GUILD_RANKING__)
		", `empire`"
#endif
		", `sp`, `level`, `exp`, `skill_point`, `skill`)"
		" VALUES('%s', %u"
#if defined(__GUILD_RANKING__)
		", %u"
#endif
		", 1000, 1, 0, 0, '\\0\\0\\0\\0\\0\\0\\0\\0\\0\\0\\0\\0')",
		get_table_postfix(), m_data.name, m_data.master_pid
#if defined(__GUILD_RANKING__)
		, m_data.empire
#endif
	));

	// TODO if error occur?
	m_data.guild_id = pmsg->Get()->uiInsertID;

	char grade_name[GUILD_GRADE_NAME_MAX_LEN * 2 + 1];
	for (int i = 0; i < GUILD_GRADE_COUNT; ++i)
	{
		DBManager::instance().EscapeString(grade_name, sizeof(grade_name),
			m_data.grade_array[i].grade_name, strlen(m_data.grade_array[i].grade_name));

		DBManager::instance().Query("INSERT INTO `guild_grade%s` VALUES(%u, %d, '%s', %d)",
			get_table_postfix(),
			m_data.guild_id,
			i + 1,
			grade_name,
			m_data.grade_array[i].auth_flag);
	}

	ComputeGuildPoints();
	m_data.power = m_data.max_power;
	m_data.ladder_point = 0;
	db_clientdesc->DBPacket(HEADER_GD_GUILD_CREATE, 0, &m_data.guild_id, sizeof(DWORD));

	TPacketGuildSkillUpdate guild_skill;
	guild_skill.guild_id = m_data.guild_id;
	guild_skill.amount = 0;
	guild_skill.skill_point = 0;
	memset(guild_skill.skill_levels, 0, GUILD_SKILL_COUNT);

	db_clientdesc->DBPacket(HEADER_GD_GUILD_SKILL_UPDATE, 0, &guild_skill, sizeof(guild_skill));

	// TODO GUILD_NAME
	CHARACTER_MANAGER::instance().for_each_pc(FGuildNameSender(GetID(), GetName()));
	/*
	TPacketDGGuildMember p;
	memset(&p, 0, sizeof(p));
	p.dwPID = cp.master->GetPlayerID();
	p.bGrade = 15;
	AddMember(&p);
	*/
	RequestAddMember(cp.master, GUILD_LEADER_GRADE);
}

void CGuild::Initialize()
{
	memset(&m_data, 0, sizeof(m_data));
	m_data.level = 1;

	for (int i = 0; i < GUILD_SKILL_COUNT; ++i)
		abSkillUsable[i] = true;

	m_iMemberCountBonus = 0;
}

CGuild::~CGuild()
{
}

void CGuild::RequestAddMember(LPCHARACTER ch, int grade)
{
	if (ch->GetGuild())
		return;

	TPacketGDGuildAddMember gd;

	if (m_member.find(ch->GetPlayerID()) != m_member.end())
	{
		sys_err("Already a member in guild %s[%d]", ch->GetName(), ch->GetPlayerID());
		return;
	}

	gd.dwPID = ch->GetPlayerID();
	gd.dwGuild = GetID();
	gd.bGrade = grade;

	db_clientdesc->DBPacket(HEADER_GD_GUILD_ADD_MEMBER, 0, &gd, sizeof(TPacketGDGuildAddMember));
}

void CGuild::AddMember(TPacketDGGuildMember* p)
{
	TGuildMemberContainer::iterator it;

	if ((it = m_member.find(p->dwPID)) == m_member.end())
	{
		m_member.insert(std::make_pair(p->dwPID, TGuildMember(p->dwPID, p->bGrade, p->isGeneral, p->bJob, p->bLevel, p->dwOffer, p->szName
#if defined(__GUILD_DONATE_ATTENDANCE__)
			, p->dwJoinTime
			, p->dwAttendanceTime
			, p->dwDonateTime
			, p->bDonateCount
#endif
		)));
	}
	else
	{
		TGuildMember& r_gm = it->second;
		r_gm.pid = p->dwPID;
		r_gm.grade = p->bGrade;
		r_gm.job = p->bJob;
		r_gm.offer_exp = p->dwOffer;
		r_gm.is_general = p->isGeneral;
#if defined(__GUILD_DONATE_ATTENDANCE__)
		r_gm.join_time = p->dwJoinTime;
		r_gm.attendance_time = p->dwAttendanceTime;
		r_gm.donate_time = p->dwDonateTime;
		r_gm.donate_count = p->bDonateCount;
#endif
	}

	CGuildManager::instance().Link(p->dwPID, this);

	SendListOneToAll(p->dwPID);

	LPCHARACTER ch = CHARACTER_MANAGER::instance().FindByPID(p->dwPID);

	sys_log(0, "GUILD: AddMember PID %u, grade %u, job %u, level %u, offer %u, name %s ptr %p",
		p->dwPID, p->bGrade, p->bJob, p->bLevel, p->dwOffer, p->szName, get_pointer(ch));

	if (ch)
		LoginMember(ch);
	else
		P2PLoginMember(p->dwPID);
}

bool CGuild::RequestRemoveMember(DWORD pid)
{
	TGuildMemberContainer::iterator it;

	if ((it = m_member.find(pid)) == m_member.end())
		return false;

	if (it->second.grade == GUILD_LEADER_GRADE)
		return false;

	TPacketGuild gd_guild;

	gd_guild.dwGuild = GetID();
	gd_guild.dwInfo = pid;

	db_clientdesc->DBPacket(HEADER_GD_GUILD_REMOVE_MEMBER, 0, &gd_guild, sizeof(TPacketGuild));
	return true;
}

bool CGuild::RemoveMember(DWORD pid)
{
	sys_log(0, "Receive Guild P2P RemoveMember");
	TGuildMemberContainer::iterator it;

	if ((it = m_member.find(pid)) == m_member.end())
		return false;

	if (it->second.grade == GUILD_LEADER_GRADE)
		return false;

	if (it->second.is_general)
		m_general_count--;

	m_member.erase(it);
	SendOnlineRemoveOnePacket(pid);

	CGuildManager::instance().Unlink(pid);

	LPCHARACTER ch = CHARACTER_MANAGER::instance().FindByPID(pid);

	if (ch)
	{
		//GuildRemoveAffect(ch);
		m_memberOnline.erase(ch);
		ch->SetGuild(NULL);
	}

	if (LC_IsBrazil() == true)
	{
		DBManager::instance().Query("REPLACE INTO guild_invite_limit VALUES(%d, %d)", GetID(), get_global_time());
	}

	return true;
}

void CGuild::P2PLoginMember(DWORD pid)
{
	if (m_member.find(pid) == m_member.end())
	{
		sys_err("GUILD [%d] is not a memeber of guild.", pid);
		return;
	}

	m_memberP2POnline.insert(pid);

	// Login event occur + Send List
	TGuildMemberOnlineContainer::iterator it;

	for (it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
		SendLoginPacket(*it, pid);
}

void CGuild::LoginMember(LPCHARACTER ch)
{
	if (m_member.find(ch->GetPlayerID()) == m_member.end())
	{
		sys_err("GUILD %s[%d] is not a memeber of guild.", ch->GetName(), ch->GetPlayerID());
		return;
	}

	ch->SetGuild(this);

	// Login event occur + Send List
	TGuildMemberOnlineContainer::iterator it;
	for (it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
		SendLoginPacket(*it, ch);

	m_memberOnline.insert(ch);

	SendAllGradePacket(ch);
	SendGuildInfoPacket(ch);
	SendListPacket(ch);
	SendSkillInfoPacket(ch);
	SendEnemyGuild(ch);

#if defined(__GUILDRENEWAL_SYSTEM__)
	SendLandInfoPacket(ch);
#endif

	//GuildUpdateAffect(ch);
}

void CGuild::P2PLogoutMember(DWORD pid)
{
	if (m_member.find(pid) == m_member.end())
	{
		sys_err("GUILD [%d] is not a memeber of guild.", pid);
		return;
	}

	m_memberP2POnline.erase(pid);

	// Logout event occur
	TGuildMemberOnlineContainer::iterator it;
	for (it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		SendLogoutPacket(*it, pid);
	}
}

void CGuild::LogoutMember(LPCHARACTER ch)
{
	if (m_member.find(ch->GetPlayerID()) == m_member.end())
	{
		sys_err("GUILD %s[%d] is not a memeber of guild.", ch->GetName(), ch->GetPlayerID());
		return;
	}

	//GuildRemoveAffect(ch);

	//ch->SetGuild(NULL);
	m_memberOnline.erase(ch);

	// Logout event occur
	TGuildMemberOnlineContainer::iterator it;
	for (it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		SendLogoutPacket(*it, ch);
	}
}

void CGuild::SendOnlineRemoveOnePacket(DWORD pid)
{
	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(pack) + 4;
	pack.subheader = GUILD_SUBHEADER_GC_REMOVE;

	TEMP_BUFFER buf;
	buf.write(&pack, sizeof(pack));
	buf.write(&pid, sizeof(pid));

	TGuildMemberOnlineContainer::iterator it;

	for (it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		LPDESC d = (*it)->GetDesc();

		if (d)
			d->Packet(buf.read_peek(), buf.size());
	}
}

void CGuild::SendAllGradePacket(LPCHARACTER ch)
{
	LPDESC d = ch->GetDesc();
	if (!d)
		return;

	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(pack) + 1 + GUILD_GRADE_COUNT * (sizeof(TGuildGrade) + 1);
	pack.subheader = GUILD_SUBHEADER_GC_GRADE;

	TEMP_BUFFER buf;

	buf.write(&pack, sizeof(pack));
	BYTE n = 15;
	buf.write(&n, 1);

	for (int i = 0; i < GUILD_GRADE_COUNT; i++)
	{
		BYTE j = i + 1;
		buf.write(&j, 1);
		buf.write(&m_data.grade_array[i], sizeof(TGuildGrade));
	}

	d->Packet(buf.read_peek(), buf.size());
}

void CGuild::SendListOneToAll(LPCHARACTER ch)
{
	SendListOneToAll(ch->GetPlayerID());
}

void CGuild::SendListOneToAll(DWORD pid)
{
	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(TPacketGCGuild);
	pack.subheader = GUILD_SUBHEADER_GC_LIST;

#if defined(__GUILD_DONATE_ATTENDANCE__)
	pack.size += sizeof(TGuildMemberPacketData) + sizeof(TGuildMemberNamePacket);
#else
	pack.size += sizeof(TGuildMemberPacketData);
#endif

	char c[CHARACTER_NAME_MAX_LEN + 1];
	memset(c, 0, sizeof(c));

	TGuildMemberContainer::iterator cit = m_member.find(pid);
	if (cit == m_member.end())
		return;

	TEMP_BUFFER buf;

	for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		LPDESC d = (*it)->GetDesc();
		if (!d)
			continue;


		buf.write(&pack, sizeof(pack));

		cit->second.name_flag = 1;

#if defined(__GUILD_DONATE_ATTENDANCE__)
		cit->second.attendance = __GetMemberAttendance(cit->second);
		cit->second.donate_count = __GetMemberDonateCount(cit->second);

		buf.write(&(cit->second), sizeof(TGuildMemberPacketData));
#else
		buf.write(&(cit->second), sizeof(DWORD) * 3 + 1);
#endif
		buf.write(cit->second.name.c_str(), cit->second.name.length());
		buf.write(c, CHARACTER_NAME_MAX_LEN + 1 - cit->second.name.length());
		d->Packet(buf.read_peek(), buf.size());
	}
}

void CGuild::SendListPacket(LPCHARACTER ch)
{
	/*
	List Packet

	Header
	Count (byte)
	[
		...
		name_flag 1 - 이름을 보내느냐 안보내느냐
		name CHARACTER_NAME_MAX_LEN+1
	] * Count
	*/

	LPDESC d;
	if (!(d = ch->GetDesc()))
		return;

	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(TPacketGCGuild);
	pack.subheader = GUILD_SUBHEADER_GC_LIST;

#if defined(__GUILD_DONATE_ATTENDANCE__)
	pack.size += (sizeof(TGuildMemberPacketData) + sizeof(TGuildMemberNamePacket)) * m_member.size();
#else
	pack.size += sizeof(TGuildMemberPacketData) * m_member.size();
#endif

	TEMP_BUFFER buf;

	buf.write(&pack, sizeof(pack));

	char c[CHARACTER_NAME_MAX_LEN + 1];

	for (TGuildMemberContainer::iterator it = m_member.begin(); it != m_member.end(); ++it)
	{
		it->second.name_flag = 1;

#if defined(__GUILD_DONATE_ATTENDANCE__)
		it->second.attendance = __GetMemberAttendance(it->second);
		it->second.donate_count = __GetMemberDonateCount(it->second);

		buf.write(&(it->second), sizeof(TGuildMemberPacketData));
#else
		buf.write(&(it->second), sizeof(DWORD) * 3 + 1);
#endif
		strlcpy(c, it->second.name.c_str(), MIN(sizeof(c), it->second.name.length() + 1));

		buf.write(c, CHARACTER_NAME_MAX_LEN + 1);

		if (test_server)
			sys_log(0, "name %s job %d", it->second.name.c_str(), it->second.job);
	}

	d->Packet(buf.read_peek(), buf.size());

	for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		SendLoginPacket(ch, *it);
	}

	for (TGuildMemberP2POnlineContainer::iterator it = m_memberP2POnline.begin(); it != m_memberP2POnline.end(); ++it)
	{
		SendLoginPacket(ch, *it);
	}
}

void CGuild::SendLoginPacket(LPCHARACTER ch, LPCHARACTER chLogin)
{
	SendLoginPacket(ch, chLogin->GetPlayerID());
}

void CGuild::SendLoginPacket(LPCHARACTER ch, DWORD pid)
{
	/*
	Login Packet
	header 4
	pid 4
	*/
	if (!ch->GetDesc())
		return;

	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(pack) + 4;
	pack.subheader = GUILD_SUBHEADER_GC_LOGIN;

	TEMP_BUFFER buf;

	buf.write(&pack, sizeof(pack));

	buf.write(&pid, 4);

	ch->GetDesc()->Packet(buf.read_peek(), buf.size());
}

void CGuild::SendLogoutPacket(LPCHARACTER ch, LPCHARACTER chLogout)
{
	SendLogoutPacket(ch, chLogout->GetPlayerID());
}

void CGuild::SendLogoutPacket(LPCHARACTER ch, DWORD pid)
{
	/*
	Logout Packet
	header 4
	pid 4
	*/
	if (!ch->GetDesc())
		return;

	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(pack) + 4;
	pack.subheader = GUILD_SUBHEADER_GC_LOGOUT;

	TEMP_BUFFER buf;

	buf.write(&pack, sizeof(pack));
	buf.write(&pid, 4);

	ch->GetDesc()->Packet(buf.read_peek(), buf.size());
}

void CGuild::LoadGuildMemberData(SQLMsg* pmsg)
{
	if (pmsg->Get()->uiNumRows == 0)
		return;

	m_general_count = 0;

	m_member.clear();

	for (uint i = 0; i < pmsg->Get()->uiNumRows; ++i)
	{
		int col = 0;
		MYSQL_ROW row = mysql_fetch_row(pmsg->Get()->pSQLResult);

		DWORD pid = strtoul(row[col++], (char**)NULL, 10);
		BYTE grade = (BYTE)strtoul(row[col++], (char**)NULL, 10);
#if defined(__GUILDRENEWAL_SYSTEM__)
		BYTE is_general = (BYTE)strtoul(row[col++], (char**)NULL, 10);
#else
		BYTE is_general = 0;

		col++;
		if (row[col] && *row[col] == '1')
			is_general = 1;
#endif

		DWORD offer = strtoul(row[col++], (char**)NULL, 10);
#if defined(__GUILD_DONATE_ATTENDANCE__)
		DWORD join_time = (row[col] && *row[col]) ? strtoul(row[col], (char**)NULL, 10) : 0; col++;
		DWORD attendance_time = (row[col] && *row[col]) ? strtoul(row[col], (char**)NULL, 10) : 0; col++;
		DWORD donate_time = (row[col] && *row[col]) ? strtoul(row[col], (char**)NULL, 10) : 0; col++;
		BYTE donate_count = (BYTE)strtoul(row[col++], (char**)NULL, 10);
#endif
		BYTE level = (BYTE)strtoul(row[col++], (char**)NULL, 10);
		BYTE job = (BYTE)strtoul(row[col++], (char**)NULL, 10);
		char* name = row[col++];

		if (is_general)
			m_general_count++;

		m_member.insert(std::make_pair(pid, TGuildMember(pid, grade, is_general, job, level, offer, name
#if defined(__GUILD_DONATE_ATTENDANCE__)
			, join_time, attendance_time, donate_time, donate_count
#endif
		)));
		CGuildManager::instance().Link(pid, this);
	}
}

void CGuild::LoadGuildGradeData(SQLMsg* pmsg)
{
	/*
	// 15개 아닐 가능성 존재
	if (pmsg->Get()->iNumRows != 15)
	{
		sys_err("Query failed: getting guild grade data. GuildID(%d)", GetID());
		return;
	}
	*/
	for (uint i = 0; i < pmsg->Get()->uiNumRows; ++i)
	{
		MYSQL_ROW row = mysql_fetch_row(pmsg->Get()->pSQLResult);
		BYTE grade = 0;
		str_to_number(grade, row[0]);
		char* name = row[1];
		DWORD auth = strtoul(row[2], NULL, 10);

		if (grade >= 1 && grade <= 15)
		{
			//sys_log(0, "GuildGradeLoad %s", name);
			strlcpy(m_data.grade_array[grade - 1].grade_name, name, sizeof(m_data.grade_array[grade - 1].grade_name));
			m_data.grade_array[grade - 1].auth_flag = auth;
		}
	}
}

void CGuild::LoadGuildData(SQLMsg* pmsg)
{
	if (pmsg->Get()->uiNumRows == 0)
	{
		sys_err("Query failed: getting guild data %s", pmsg->stQuery.c_str());
		return;
	}

	int col = 0;
	MYSQL_ROW row = mysql_fetch_row(pmsg->Get()->pSQLResult);
	m_data.master_pid = strtoul(row[col++], (char**)NULL, 10);
#if defined(__GUILD_RANKING__)
	m_data.empire = (BYTE)strtoul(row[col++], (char**)NULL, 10);
#endif
	m_data.level = (BYTE)strtoul(row[col++], (char**)NULL, 10);
	m_data.exp = strtoul(row[col++], (char**)NULL, 10);
	strlcpy(m_data.name, row[col++], sizeof(m_data.name));

	m_data.skill_point = (BYTE)strtoul(row[col++], (char**)NULL, 10);
	if (row[col])
		thecore_memcpy(m_data.abySkill, row[col++], sizeof(BYTE) * GUILD_SKILL_COUNT);
	else
		memset(m_data.abySkill, 0, sizeof(BYTE) * GUILD_SKILL_COUNT);

	m_data.power = MAX(0, strtoul(row[col++], (char**)NULL, 10));

	str_to_number(m_data.ladder_point, row[col++]);

	if (m_data.ladder_point < 0)
		m_data.ladder_point = 0;

#if defined(__GUILD_WAR_EXTEND__)
	for (BYTE bWarType = 0; bWarType < GUILD_WAR_TYPE_MAX_NUM; ++bWarType)
	{
		str_to_number(m_data.win[bWarType], row[col++]);
		str_to_number(m_data.draw[bWarType], row[col++]);
		str_to_number(m_data.loss[bWarType], row[col++]);
	}
#else
	str_to_number(m_data.win, row[col++]);
	str_to_number(m_data.draw, row[col++]);
	str_to_number(m_data.loss, row[col++]);
#endif
	str_to_number(m_data.gold, row[col++]);
#if defined(__GUILDRENEWAL_SYSTEM__) && defined(__GUILD_BANK_INFO__)
	strlcpy(m_data.last_gold_withdrawer, row[col++], sizeof(m_data.last_gold_withdrawer));
	strlcpy(m_data.last_bank_withdrawer, row[col++], sizeof(m_data.last_bank_withdrawer));
#endif

	ComputeGuildPoints();
}

void CGuild::Load(DWORD guild_id)
{
	Initialize();

	m_data.guild_id = guild_id;

	DBManager::instance().FuncQuery(std::bind(&CGuild::LoadGuildData, this, std::placeholders::_1),
		"SELECT `master`"
#if defined(__GUILD_RANKING__)
		", `empire`"
#endif
		", `level`, `exp`, `name`, `skill_point`, `skill`, `sp`, `ladder_point`"
#if defined(__GUILD_WAR_EXTEND__)
		", `win_field`, `draw_field`, `loss_field`"
		", `win_battle`, `draw_battle`, `loss_battle`"
		", `win_flag`, `draw_flag`, `loss_flag`"
		", `win_tiger`, `draw_tiger`, `loss_tiger`"
		", `win_time`, `draw_time`, `loss_time`"
		", `win_defense`, `draw_defense`, `loss_defense`"
#else
		", `win`, `draw`, `loss`"
#endif
		", `gold`"
#if defined(__GUILDRENEWAL_SYSTEM__) && defined(__GUILD_BANK_INFO__)
		", `last_gold_withdrawer`, `last_bank_withdrawer`"
#endif
		" FROM `guild%s` WHERE `id` = %u", get_table_postfix(), m_data.guild_id);

	sys_log(0, "GUILD: loading guild id %12s %u", m_data.name, guild_id);

	DBManager::instance().FuncQuery(std::bind(&CGuild::LoadGuildGradeData, this, std::placeholders::_1),
		"SELECT `grade`, `name`, `auth`+0 FROM `guild_grade%s` WHERE `guild_id` = %u", get_table_postfix(), m_data.guild_id);

	DBManager::instance().FuncQuery(std::bind(&CGuild::LoadGuildMemberData, this, std::placeholders::_1),
		"SELECT `pid`, `grade`, `is_general`, `offer`"
#if defined(__GUILD_DONATE_ATTENDANCE__)
		", UNIX_TIMESTAMP(`join_time`) AS `join_time`"
		", UNIX_TIMESTAMP(`attendance_time`) AS `attendance_time`"
		", UNIX_TIMESTAMP(`donate_time`) AS `donate_time`"
		", `donate_count`"
#endif
		", `level`, `job`, `name`"
		" FROM `guild_member%s`, `player%s` WHERE `guild_id` = %u AND `pid` = `id`"
		, get_table_postfix(), get_table_postfix(), guild_id);
}

void CGuild::SaveLevel()
{
	DBManager::instance().Query("UPDATE `guild%s` SET `level` = %d, `exp` = %u, `skill_point` = %d WHERE `id` = %u", get_table_postfix(), m_data.level, m_data.exp, m_data.skill_point, m_data.guild_id);
}

void CGuild::SendDBSkillUpdate(int amount)
{
	TPacketGuildSkillUpdate guild_skill;
	guild_skill.guild_id = m_data.guild_id;
	guild_skill.amount = amount;
	guild_skill.skill_point = m_data.skill_point;
	thecore_memcpy(guild_skill.skill_levels, m_data.abySkill, sizeof(BYTE) * GUILD_SKILL_COUNT);

	db_clientdesc->DBPacket(HEADER_GD_GUILD_SKILL_UPDATE, 0, &guild_skill, sizeof(guild_skill));
}

void CGuild::SaveSkill()
{
	char text[GUILD_SKILL_COUNT * 2 + 1];

	DBManager::instance().EscapeString(text, sizeof(text), (const char*)m_data.abySkill, sizeof(m_data.abySkill));
	DBManager::instance().Query("UPDATE guild%s SET sp = %d, skill_point=%d, skill='%s' WHERE id = %u",
		get_table_postfix(), m_data.power, m_data.skill_point, text, m_data.guild_id);
}

TGuildMember* CGuild::GetMember(DWORD pid)
{
	TGuildMemberContainer::iterator it = m_member.find(pid);
	if (it == m_member.end())
		return NULL;

	return &it->second;
}

DWORD CGuild::GetMemberPID(const std::string& strName)
{
	for (TGuildMemberContainer::iterator iter = m_member.begin(); iter != m_member.end(); iter++)
	{
		if (iter->second.name == strName) return iter->first;
	}

	return 0;
}

#if defined(__GUILD_LEADER_GRADE_NAME__)
BYTE CGuild::GetGeneralPID(DWORD pid)
{
	for (TGuildMemberContainer::iterator iter = m_member.begin(); iter != m_member.end(); iter++)
	{
		if (iter->first == pid)
			return iter->second.is_general;
	}

	return 0;
}
#endif

void CGuild::__P2PUpdateGrade(SQLMsg* pmsg)
{
	if (pmsg->Get()->uiNumRows)
	{
		MYSQL_ROW row = mysql_fetch_row(pmsg->Get()->pSQLResult);

		int grade = 0;
		const char* name = row[1];
		int auth = 0;

		str_to_number(grade, row[0]);
		str_to_number(auth, row[2]);

		if (grade <= 0)
			return;

		grade--;

		// 등급 명칭이 현재와 다르다면 업데이트
		if (0 != strcmp(m_data.grade_array[grade].grade_name, name))
		{
			strlcpy(m_data.grade_array[grade].grade_name, name, sizeof(m_data.grade_array[grade].grade_name));

			TPacketGCGuild pack;

			pack.header = HEADER_GC_GUILD;
			pack.size = sizeof(pack);
			pack.subheader = GUILD_SUBHEADER_GC_GRADE_NAME;

			TOneGradeNamePacket pack2;

			pack.size += sizeof(pack2);
			pack2.grade = grade + 1;
			strlcpy(pack2.grade_name, name, sizeof(pack2.grade_name));

			TEMP_BUFFER buf;

			buf.write(&pack, sizeof(pack));
			buf.write(&pack2, sizeof(pack2));

			for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
			{
				LPDESC d = (*it)->GetDesc();

				if (d)
					d->Packet(buf.read_peek(), buf.size());
			}
		}

		if (m_data.grade_array[grade].auth_flag != auth)
		{
			m_data.grade_array[grade].auth_flag = auth;

			TPacketGCGuild pack;
			pack.header = HEADER_GC_GUILD;
			pack.size = sizeof(pack);
			pack.subheader = GUILD_SUBHEADER_GC_GRADE_AUTH;

			TOneGradeAuthPacket pack2;
			pack.size += sizeof(pack2);
			pack2.grade = grade + 1;
			pack2.auth = auth;

			TEMP_BUFFER buf;
			buf.write(&pack, sizeof(pack));
			buf.write(&pack2, sizeof(pack2));

			for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
			{
				LPDESC d = (*it)->GetDesc();
				if (d)
				{
					d->Packet(buf.read_peek(), buf.size());
				}
			}
		}
	}
}

void CGuild::P2PChangeGrade(BYTE grade)
{
	DBManager::instance().FuncQuery(std::bind(&CGuild::__P2PUpdateGrade, this, std::placeholders::_1),
		"SELECT grade, name, auth+0 FROM guild_grade%s WHERE guild_id = %u and grade = %d", get_table_postfix(), m_data.guild_id, grade);
}

namespace
{
	struct FSendChangeGrade
	{
		BYTE grade;
		TPacketGuild p;

		FSendChangeGrade(DWORD guild_id, BYTE grade) : grade(grade)
		{
			p.dwGuild = guild_id;
			p.dwInfo = grade;
		}

		void operator()()
		{
			db_clientdesc->DBPacket(HEADER_GD_GUILD_CHANGE_GRADE, 0, &p, sizeof(p));
		}
	};
}

void SendChangeGrade(DWORD guild_id, BYTE grade)
{
	TPacketGuild p;
	p.dwGuild = guild_id;
	p.dwInfo = grade;

	db_clientdesc->DBPacket(HEADER_GD_GUILD_CHANGE_GRADE, 0, &p, sizeof(p));
}

void CGuild::ChangeGradeName(BYTE grade, const char* grade_name)
{
	if (grade == 1)
		return;

	if (grade < 1 || grade > 15)
	{
		sys_err("Wrong guild grade value %d", grade);
		return;
	}

	if (strlen(grade_name) > GUILD_NAME_MAX_LEN)
		return;

	if (!*grade_name)
		return;

	char text[GUILD_NAME_MAX_LEN * 2 + 1];

	DBManager::instance().EscapeString(text, sizeof(text), grade_name, strlen(grade_name));
	DBManager::instance().FuncAfterQuery(std::bind(&SendChangeGrade, GetID(), grade), "UPDATE guild_grade%s SET name = '%s' where guild_id = %u and grade = %d", get_table_postfix(), text, m_data.guild_id, grade);

	grade--;
	strlcpy(m_data.grade_array[grade].grade_name, grade_name, sizeof(m_data.grade_array[grade].grade_name));

	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(pack);
	pack.subheader = GUILD_SUBHEADER_GC_GRADE_NAME;

	TOneGradeNamePacket pack2;
	pack.size += sizeof(pack2);
	pack2.grade = grade + 1;
	strlcpy(pack2.grade_name, grade_name, sizeof(pack2.grade_name));

	TEMP_BUFFER buf;
	buf.write(&pack, sizeof(pack));
	buf.write(&pack2, sizeof(pack2));

	for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		LPDESC d = (*it)->GetDesc();

		if (d)
			d->Packet(buf.read_peek(), buf.size());
	}
}

void CGuild::ChangeGradeAuth(BYTE grade, BYTE auth)
{
	if (grade == 1)
		return;

	if (grade < 1 || grade > 15)
	{
		sys_err("Wrong guild grade value %d", grade);
		return;
	}

	DBManager::instance().FuncAfterQuery(std::bind(&SendChangeGrade, GetID(), grade), "UPDATE guild_grade%s SET auth = %d where guild_id = %u and grade = %d", get_table_postfix(), auth, m_data.guild_id, grade);

	grade--;

	m_data.grade_array[grade].auth_flag = auth;

	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(pack);
	pack.subheader = GUILD_SUBHEADER_GC_GRADE_AUTH;

	TOneGradeAuthPacket pack2;
	pack.size += sizeof(pack2);
	pack2.grade = grade + 1;
	pack2.auth = auth;

	TEMP_BUFFER buf;
	buf.write(&pack, sizeof(pack));
	buf.write(&pack2, sizeof(pack2));

	for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		LPDESC d = (*it)->GetDesc();

		if (d)
			d->Packet(buf.read_peek(), buf.size());
	}
}

void CGuild::SendGuildInfoPacket(LPCHARACTER ch)
{
	LPDESC d = ch->GetDesc();
	if (!d)
		return;

	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(TPacketGCGuild) + sizeof(TPacketGCGuildInfo);
	pack.subheader = GUILD_SUBHEADER_GC_INFO;

	TPacketGCGuildInfo pack_sub;

	memset(&pack_sub, 0, sizeof(TPacketGCGuildInfo));
	pack_sub.member_count = GetMemberCount();
	pack_sub.max_member_count = GetMaxMemberCount();
	pack_sub.guild_id = m_data.guild_id;
	pack_sub.master_pid = m_data.master_pid;
	pack_sub.exp = m_data.exp;
	pack_sub.level = m_data.level;
	strlcpy(pack_sub.name, m_data.name, sizeof(pack_sub.name));
	pack_sub.gold = m_data.gold;
	pack_sub.has_land = HasLand();

	sys_log(0, "GMC guild_name %s", m_data.name);
	sys_log(0, "GMC master %d", m_data.master_pid);

	d->BufferedPacket(&pack, sizeof(TPacketGCGuild));
	d->Packet(&pack_sub, sizeof(TPacketGCGuildInfo));
}

bool CGuild::OfferExp(LPCHARACTER ch, int amount)
{
	TGuildMemberContainer::iterator cit = m_member.find(ch->GetPlayerID());

	if (cit == m_member.end())
		return false;

	if (m_data.exp + amount < m_data.exp)
		return false;

	if (amount < 0)
		return false;

	if (ch->GetExp() < (DWORD)amount)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 제공하고자 하는 경험치가 남은 경험치보다 많습니다."));
		return false;
	}

	if (ch->GetExp() - (DWORD)amount > ch->GetExp())
	{
		sys_err("Wrong guild offer amount %d by %s[%u]", amount, ch->GetName(), ch->GetPlayerID());
		return false;
	}

	ch->PointChange(POINT_EXP, -amount);

	TPacketGuildExpUpdate guild_exp;
	guild_exp.guild_id = GetID();
	guild_exp.amount = amount / 100;
	db_clientdesc->DBPacket(HEADER_GD_GUILD_EXP_UPDATE, 0, &guild_exp, sizeof(guild_exp));

#if defined(__GUILDRENEWAL_SYSTEM__)
	if (m_data.level >= GUILD_BONUS_LEVEL_OFFER_EXP)
		GuildPointChange(POINT_EXP, ((amount / 100) * 105) / 100, true);
	else
		GuildPointChange(POINT_EXP, amount / 100, true);
#else
	GuildPointChange(POINT_EXP, amount / 100, true);
#endif

	cit->second.offer_exp += amount / 100;
	cit->second.name_flag = 0;
#if defined(__GUILD_DONATE_ATTENDANCE__)
	cit->second.attendance = __GetMemberAttendance(cit->second);
	cit->second.donate_count = __GetMemberDonateCount(cit->second);
#endif

	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;

	for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		LPDESC d = (*it)->GetDesc();
		if (d)
		{
			pack.subheader = GUILD_SUBHEADER_GC_LIST;
#if defined(__GUILD_DONATE_ATTENDANCE__)
			pack.size = sizeof(pack) + sizeof(TGuildMemberPacketData);
			d->BufferedPacket(&pack, sizeof(pack));
			d->Packet(&(cit->second), sizeof(TGuildMemberPacketData));
#else
			pack.size = sizeof(pack) + 13;
			d->BufferedPacket(&pack, sizeof(pack));
			d->Packet(&(cit->second), sizeof(DWORD) * 3 + 1);
#endif
		}
	}

	SaveMember(ch->GetPlayerID());

	TPacketGuildChangeMemberData gd_guild;

	gd_guild.guild_id = GetID();
	gd_guild.pid = ch->GetPlayerID();
	gd_guild.offer = cit->second.offer_exp;
	gd_guild.level = ch->GetLevel();
	gd_guild.grade = cit->second.grade;
#if defined(__GUILD_DONATE_ATTENDANCE__)
	gd_guild.join_time = cit->second.join_time;
	gd_guild.attendance_time = cit->second.attendance_time;
	gd_guild.donate_time = cit->second.donate_time;
	gd_guild.donate_count = cit->second.donate_count;
#endif

	db_clientdesc->DBPacket(HEADER_GD_GUILD_CHANGE_MEMBER_DATA, 0, &gd_guild, sizeof(gd_guild));
	return true;
}

void CGuild::Disband()
{
	sys_log(0, "GUILD: Disband %s:%u", GetName(), GetID());

	// building::CLand* pLand = building::CManager::instance().FindLandByGuild(GetID());
	// if (pLand)
		// pLand->SetOwner(0);

	for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		LPCHARACTER ch = *it;
		ch->SetGuild(NULL);
		SendOnlineRemoveOnePacket(ch->GetPlayerID());
		ch->SetQuestFlag("guild_manage.new_disband_time", get_global_time());
	}

	for (TGuildMemberContainer::iterator it = m_member.begin(); it != m_member.end(); ++it)
	{
		CGuildManager::instance().Unlink(it->first);
	}
}

void CGuild::RequestDisband(DWORD pid)
{
	if (m_data.master_pid != pid)
		return;

	TPacketGuild gd_guild;
	gd_guild.dwGuild = GetID();
	gd_guild.dwInfo = 0;
	db_clientdesc->DBPacket(HEADER_GD_GUILD_DISBAND, 0, &gd_guild, sizeof(TPacketGuild));

	// LAND_CLEAR
	building::CManager::instance().ClearLandByGuildID(GetID());
	// END_LAND_CLEAR
}

void CGuild::AddComment(LPCHARACTER ch, const std::string& str)
{
	if (str.length() == 0)
		return;

	if (str.length() > GUILD_COMMENT_MAX_LEN)
	{
		sys_err("POST_COMMENT: %s comment too long (length: %u)", ch->GetName(), str.length());
		return;
	}

	if (m_guildPostCommentPulse > thecore_pulse() && !ch->IsGM())
	{
		int iDeltaSecs = ((m_guildPostCommentPulse / PASSES_PER_SEC(1)) - (thecore_pulse() / PASSES_PER_SEC(1)));
		int iMin = iDeltaSecs / 60;
		int iSec = (iDeltaSecs - (iMin * 60));

		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("You can post a new comment in %02d minutes and %02d seconds!", iMin, iSec));
		return;
	}

	char text[GUILD_COMMENT_MAX_LEN * 2 + 1];
	DBManager::instance().EscapeString(text, sizeof(text), str.c_str(), str.length());

	DBManager::instance().FuncAfterQuery(std::bind(&CGuild::RefreshCommentForce, this, ch->GetPlayerID()),
		"INSERT INTO guild_comment%s(guild_id, name, notice, content, time) VALUES(%u, '%s', %d, '%s', NOW())",
		get_table_postfix(), m_data.guild_id, ch->GetName(), (str[0] == '!') ? 1 : 0, text);

	m_guildPostCommentPulse = thecore_pulse() + PASSES_PER_SEC(10 * 60);
}

void CGuild::DeleteComment(LPCHARACTER ch, DWORD comment_id)
{
	SQLMsg* pmsg;

	if (GetMember(ch->GetPlayerID())->grade == GUILD_LEADER_GRADE)
		pmsg = DBManager::instance().DirectQuery("DELETE FROM guild_comment%s WHERE id = %u AND guild_id = %u", get_table_postfix(), comment_id, m_data.guild_id);
	else
		pmsg = DBManager::instance().DirectQuery("DELETE FROM guild_comment%s WHERE id = %u AND guild_id = %u AND name = '%s'", get_table_postfix(), comment_id, m_data.guild_id, ch->GetName());

	if (pmsg->Get()->uiAffectedRows == 0 || pmsg->Get()->uiAffectedRows == (uint32_t)-1)
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 삭제할 수 없는 글입니다."));
	else
		RefreshCommentForce(ch->GetPlayerID());

	M2_DELETE(pmsg);
}

void CGuild::RefreshComment(LPCHARACTER ch)
{
	RefreshCommentForce(ch->GetPlayerID());
}

void CGuild::RefreshCommentForce(DWORD player_id)
{
	LPCHARACTER ch = CHARACTER_MANAGER::instance().FindByPID(player_id);
	if (ch == NULL)
		return;

	std::unique_ptr<SQLMsg> pmsg(DBManager::instance().DirectQuery("SELECT id, name, content FROM guild_comment%s WHERE guild_id = %u ORDER BY notice DESC, id DESC LIMIT %d", get_table_postfix(), m_data.guild_id, GUILD_COMMENT_MAX_COUNT));

	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(pack) + 1;
	pack.subheader = GUILD_SUBHEADER_GC_COMMENTS;

	BYTE count = pmsg->Get()->uiNumRows;

	LPDESC d = ch->GetDesc();

	if (!d)
		return;

	pack.size += (sizeof(DWORD) + CHARACTER_NAME_MAX_LEN + 1 + GUILD_COMMENT_MAX_LEN + 1) * (WORD)count;
	d->BufferedPacket(&pack, sizeof(pack));
	d->BufferedPacket(&count, 1);
	char szName[CHARACTER_NAME_MAX_LEN + 1];
	char szContent[GUILD_COMMENT_MAX_LEN + 1];
	memset(szName, 0, sizeof(szName));
	memset(szContent, 0, sizeof(szContent));

	for (uint i = 0; i < pmsg->Get()->uiNumRows; i++)
	{
		MYSQL_ROW row = mysql_fetch_row(pmsg->Get()->pSQLResult);
		DWORD id = strtoul(row[0], NULL, 10);

		strlcpy(szName, row[1], sizeof(szName));
		strlcpy(szContent, row[2], sizeof(szContent));

		d->BufferedPacket(&id, sizeof(id));
		d->BufferedPacket(szName, sizeof(szName));

		if (i == pmsg->Get()->uiNumRows - 1)
			d->Packet(szContent, sizeof(szContent)); // 마지막 줄이면 보내기
		else
			d->BufferedPacket(szContent, sizeof(szContent));
	}
}

bool CGuild::ChangeMemberGeneral(DWORD pid, BYTE is_general)
{
#if !defined(__GUILDRENEWAL_SYSTEM__) && !defined(__GUILD_DRAGONLAIR_SYSTEM__)
	if (is_general && GetGeneralCount() >= GetMaxGeneralCount())
		return false;
#endif

	TGuildMemberContainer::iterator it = m_member.find(pid);
	if (it == m_member.end())
		return true;

	is_general = is_general ? 1 : 0;

	if (it->second.is_general == is_general)
		return true;

	if (is_general)
		++m_general_count;
	else
		--m_general_count;

	it->second.is_general = is_general;

	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(pack) + 5;
	pack.subheader = GUILD_SUBHEADER_GC_CHANGE_MEMBER_GENERAL;

	for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		LPDESC d = (*it)->GetDesc();
		if (!d)
			continue;

		d->BufferedPacket(&pack, sizeof(pack));
		d->BufferedPacket(&pid, sizeof(pid));
		d->Packet(&is_general, sizeof(is_general));
	}

	SaveMember(pid);

#if defined(__GUILDRENEWAL_SYSTEM__)
	TPacketGuildChangeMemberData gd_guild;
	gd_guild.guild_id = GetID();
	gd_guild.pid = pid;
	gd_guild.offer = it->second.offer_exp;
	gd_guild.level = it->second.level;
	gd_guild.grade = it->second.grade;
	gd_guild.is_general = it->second.is_general;
#if defined(__GUILD_DONATE_ATTENDANCE__)
	gd_guild.join_time = it->second.join_time;
	gd_guild.attendance_time = it->second.attendance_time;
	gd_guild.donate_time = it->second.donate_time;
	gd_guild.donate_count = it->second.donate_count;
#endif
	db_clientdesc->DBPacket(HEADER_GD_GUILD_CHANGE_MEMBER_DATA, 0, &gd_guild, sizeof(gd_guild));
#endif

	return true;
}

#if defined(__GUILDRENEWAL_SYSTEM__) || defined(__GUILD_DRAGONLAIR_SYSTEM__)
BYTE CGuild::IsGeneralMember(DWORD pid)
{
	TGuildMemberContainer::iterator it = m_member.find(pid);
	if (it != m_member.end())
		return it->second.is_general;

	return 0;
}

BYTE CGuild::IsLeaderMember(DWORD pid)
{
	TGuildMemberContainer::iterator it = m_member.find(pid);
	if (it != m_member.end() && it->second.grade == GUILD_LEADER_GRADE)
		return 1;
	return 0;
}
#endif

void CGuild::ChangeMemberGrade(DWORD pid, BYTE grade)
{
	if (grade == 1)
		return;

	TGuildMemberContainer::iterator it = m_member.find(pid);

	if (it == m_member.end())
		return;

	it->second.grade = grade;

	TGuildMemberOnlineContainer::iterator itOnline = m_memberOnline.begin();

	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(pack) + 5;
	pack.subheader = GUILD_SUBHEADER_GC_CHANGE_MEMBER_GRADE;

	while (itOnline != m_memberOnline.end())
	{
		LPDESC d = (*(itOnline++))->GetDesc();

		if (!d)
			continue;

		d->BufferedPacket(&pack, sizeof(pack));
		d->BufferedPacket(&pid, sizeof(pid));
		d->Packet(&grade, sizeof(grade));
	}

	SaveMember(pid);

	TPacketGuildChangeMemberData gd_guild;

	gd_guild.guild_id = GetID();
	gd_guild.pid = pid;
	gd_guild.offer = it->second.offer_exp;
	gd_guild.level = it->second.level;
	gd_guild.grade = grade;
#if defined(__GUILD_DONATE_ATTENDANCE__)
	gd_guild.join_time = it->second.join_time;
	gd_guild.attendance_time = it->second.attendance_time;
	gd_guild.donate_time = it->second.donate_time;
	gd_guild.donate_count = it->second.donate_count;
#endif

	db_clientdesc->DBPacket(HEADER_GD_GUILD_CHANGE_MEMBER_DATA, 0, &gd_guild, sizeof(gd_guild));
}

void CGuild::SkillLevelUp(DWORD dwVnum)
{
	DWORD dwRealVnum = dwVnum - GUILD_SKILL_START;

	if (dwRealVnum >= GUILD_SKILL_COUNT)
		return;

	CSkillProto* pkSk = CSkillManager::instance().Get(dwVnum);

	if (!pkSk)
	{
		sys_err("There is no such guild skill by number %u", dwVnum);
		return;
	}

	if (m_data.abySkill[dwRealVnum] >= pkSk->bMaxLevel)
		return;

	if (m_data.skill_point <= 0)
		return;
	m_data.skill_point--;

	m_data.abySkill[dwRealVnum]++;

	ComputeGuildPoints();
	SaveSkill();
	SendDBSkillUpdate();

	/*
	switch (dwVnum)
	{
	case GUILD_SKILL_GAHO:
	{
		TGuildMemberOnlineContainer::iterator it;

		for (it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
			(*it)->PointChange(POINT_DEF_GRADE, 1);
	}
	break;
	case GUILD_SKILL_HIM:
	{
		TGuildMemberOnlineContainer::iterator it;

		for (it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
			(*it)->PointChange(POINT_ATT_GRADE, 1);
	}
	break;
	}
	*/

	std::for_each(m_memberOnline.begin(), m_memberOnline.end(), std::bind(&CGuild::SendSkillInfoPacket, this, std::placeholders::_1));

	sys_log(0, "Guild SkillUp: %s %d level %d type %u", GetName(), pkSk->dwVnum, m_data.abySkill[dwRealVnum], pkSk->dwType);
}

void CGuild::UseSkill(DWORD dwVnum, LPCHARACTER ch, DWORD pid)
{
	LPCHARACTER victim = NULL;

	if (!GetMember(ch->GetPlayerID()) || !HasGradeAuth(GetMember(ch->GetPlayerID())->grade, GUILD_AUTH_USE_SKILL))
		return;

	sys_log(0, "GUILD_USE_SKILL : cname(%s), skill(%d)", ch ? ch->GetName() : "", dwVnum);

	DWORD dwRealVnum = dwVnum - GUILD_SKILL_START;

	if (ch && !ch->CanMove())
		return;

	if (dwRealVnum >= GUILD_SKILL_COUNT)
		return;

	CSkillProto* pkSk = CSkillManager::instance().Get(dwVnum);

	if (!pkSk)
	{
		sys_err("There is no such guild skill by number %u", dwVnum);
		return;
	}

	if (m_data.abySkill[dwRealVnum] == 0)
		return;

	if ((pkSk->dwFlag & SKILL_FLAG_SELFONLY))
	{
		// 이미 걸려 있으므로 사용하지 않음.
		if (ch && ch->FindAffect(pkSk->dwVnum))
			return;

		victim = ch;
	}

	if ((pkSk->dwFlag & SKILL_FLAG_PARTY))
	{
		if (ch && ch->FindAffect(pkSk->dwVnum))
			return;

		victim = ch;
	}

	if (ch && ch->IsAffectFlag(AFF_REVIVE_INVISIBLE))
		ch->RemoveAffect(AFFECT_REVIVE_INVISIBLE);

	if (ch && ch->IsAffectFlag(AFF_EUNHYUNG))
		ch->RemoveAffect(SKILL_EUNHYUNG);

	double k = 1.0 * m_data.abySkill[dwRealVnum] / pkSk->bMaxLevel;
	pkSk->kSPCostPoly.SetVar("k", k);
	int iNeededSP = (int)pkSk->kSPCostPoly.Eval();

	if (GetSP() < iNeededSP)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 용신력이 부족합니다. (%d, %d)", GetSP(), iNeededSP));
		return;
	}

	pkSk->kCooldownPoly.SetVar("k", k);
	int iCooltime = (int)pkSk->kCooldownPoly.Eval();

	if (!abSkillUsable[dwRealVnum])
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 쿨타임이 끝나지 않아 길드 스킬을 사용할 수 없습니다."));
		return;
	}

	{
		TPacketGuildUseSkill p;
		p.dwGuild = GetID();
		p.dwSkillVnum = pkSk->dwVnum;
		p.dwCooltime = iCooltime;
		db_clientdesc->DBPacket(HEADER_GD_GUILD_USE_SKILL, 0, &p, sizeof(p));
	}
	abSkillUsable[dwRealVnum] = false;
	//abSkillUsed[dwRealVnum] = true;
	//adwSkillNextUseTime[dwRealVnum] = get_dword_time() + iCooltime * 1000;

	//PointChange(POINT_SP, -iNeededSP);
	//GuildPointChange(POINT_SP, -iNeededSP);

	if (test_server)
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> %d 스킬을 사용함 (%d, %d) to %u", dwVnum, GetSP(), iNeededSP, pid));

	switch (dwVnum)
	{
		case GUILD_SKILL_TELEPORT:
		{
			// 현재 서버에 있는 사람을 먼저 시도.
			SendDBSkillUpdate(-iNeededSP);
			if ((victim = (CHARACTER_MANAGER::instance().FindByPID(pid))))
				ch->WarpSet(victim->GetX(), victim->GetY());
			else
			{
				if (m_memberP2POnline.find(pid) != m_memberP2POnline.end())
				{
					// 다른 서버에 로그인된 사람이 있음 -> 메시지 보내 좌표를 받아오자
					// 1. A.pid, B.pid 를 뿌림
					// 2. B.pid를 가진 서버가 뿌린서버에게 A.pid, 좌표 를 보냄
					// 3. 워프
					CCI* pcci = P2P_MANAGER::instance().FindByPID(pid);

					if (pcci->bChannel != g_bChannel)
					{
						ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 상대가 %d 채널에 있습니다. (현재 채널 %d)", pcci->bChannel, g_bChannel));
					}
					else
					{
						TPacketGGFindPosition p;
						p.header = HEADER_GG_FIND_POSITION;
						p.dwFromPID = ch ? ch->GetPlayerID() : 0;
						p.dwTargetPID = pid;
						p.bIsGM = ch->IsGM();
						pcci->pkDesc->Packet(&p, sizeof(TPacketGGFindPosition));
						if (test_server) ch->ChatPacket(CHAT_TYPE_PARTY, "sent find position packet for guild teleport");
					}
				}
				else
					ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 상대가 온라인 상태가 아닙니다."));
			}
		}
		break;

		/*
		case GUILD_SKILL_ACCEL:
			ch->RemoveAffect(dwVnum);
			ch->AddAffect(dwVnum, POINT_MOV_SPEED, m_data.abySkill[dwRealVnum] * 3, pkSk->dwAffectFlag, (int)pkSk->kDurationPoly.Eval(), 0, false);
			ch->AddAffect(dwVnum, POINT_ATT_SPEED, m_data.abySkill[dwRealVnum] * 3, pkSk->dwAffectFlag, (int)pkSk->kDurationPoly.Eval(), 0, false);
			break;
		*/

		default:
		{
			/*
			if (ch->GetPlayerID() != GetMasterPID())
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 길드장만 길드 스킬을 사용할 수 있습니다."));
				return;
			}
			*/

			if (!UnderAnyWar())
			{
				ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 길드 스킬은 길드전 중에만 사용할 수 있습니다."));
				return;
			}

			SendDBSkillUpdate(-iNeededSP);

			for (auto it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
			{
				LPCHARACTER victim = *it;
				victim->RemoveAffect(dwVnum);
				ch->ComputeSkill(dwVnum, victim, m_data.abySkill[dwRealVnum]);
			}
		}
		break;

		/*
		if (!victim)
			return;

		ch->ComputeSkill(dwVnum, victim, m_data.abySkill[dwRealVnum]);
		*/
	}
}

void CGuild::SendSkillInfoPacket(LPCHARACTER ch) const
{
	LPDESC d = ch->GetDesc();

	if (!d)
		return;

	TPacketGCGuild pack;

	pack.header = HEADER_GC_GUILD;
	pack.size = sizeof(pack) + 6 + GUILD_SKILL_COUNT;
	pack.subheader = GUILD_SUBHEADER_GC_SKILL_INFO;

	d->BufferedPacket(&pack, sizeof(pack));
	d->BufferedPacket(&m_data.skill_point, 1);
	d->BufferedPacket(&m_data.abySkill, GUILD_SKILL_COUNT);
	d->BufferedPacket(&m_data.power, 2);
	d->Packet(&m_data.max_power, 2);
}

void CGuild::ComputeGuildPoints()
{
	m_data.max_power = GUILD_BASE_POWER + (m_data.level - 1) * GUILD_POWER_PER_LEVEL;

	m_data.power = MINMAX(0, m_data.power, m_data.max_power);
}

int CGuild::GetSkillLevel(DWORD vnum)
{
	DWORD dwRealVnum = vnum - GUILD_SKILL_START;

	if (dwRealVnum >= GUILD_SKILL_COUNT)
		return 0;

	return m_data.abySkill[dwRealVnum];
}

/*
void CGuild::GuildUpdateAffect(LPCHARACTER ch)
{
	if (GetSkillLevel(GUILD_SKILL_GAHO))
		ch->PointChange(POINT_DEF_GRADE, GetSkillLevel(GUILD_SKILL_GAHO));

	if (GetSkillLevel(GUILD_SKILL_HIM))
		ch->PointChange(POINT_ATT_GRADE, GetSkillLevel(GUILD_SKILL_HIM));
}
*/

/*
void CGuild::GuildRemoveAffect(LPCHARACTER ch)
{
	if (GetSkillLevel(GUILD_SKILL_GAHO))
		ch->PointChange(POINT_DEF_GRADE, -(int)GetSkillLevel(GUILD_SKILL_GAHO));

	if (GetSkillLevel(GUILD_SKILL_HIM))
		ch->PointChange(POINT_ATT_GRADE, -(int)GetSkillLevel(GUILD_SKILL_HIM));
}
*/

void CGuild::UpdateSkill(BYTE skill_point, BYTE* skill_levels)
{
	//int iDefMoreBonus = 0;
	//int iAttMoreBonus = 0;

	m_data.skill_point = skill_point;
	/*
	if (skill_levels[GUILD_SKILL_GAHO - GUILD_SKILL_START] != GetSkillLevel(GUILD_SKILL_GAHO))
	{
		iDefMoreBonus = skill_levels[GUILD_SKILL_GAHO - GUILD_SKILL_START] - GetSkillLevel(GUILD_SKILL_GAHO);
	}
	if (skill_levels[GUILD_SKILL_HIM - GUILD_SKILL_START] != GetSkillLevel(GUILD_SKILL_HIM))
	{
		iAttMoreBonus = skill_levels[GUILD_SKILL_HIM - GUILD_SKILL_START] - GetSkillLevel(GUILD_SKILL_HIM);
	}

	if (iDefMoreBonus || iAttMoreBonus)
	{
		for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
		{
			(*it)->PointChange(POINT_ATT_GRADE, iAttMoreBonus);
			(*it)->PointChange(POINT_DEF_GRADE, iDefMoreBonus);
		}
	}
	*/

	thecore_memcpy(m_data.abySkill, skill_levels, sizeof(BYTE) * GUILD_SKILL_COUNT);
	ComputeGuildPoints();
}

static DWORD __guild_levelup_exp(int level)
{
	if (LC_IsYMIR())
	{
		return guild_exp_table[level];
	}
	else
	{
		return guild_exp_table2[level];
	}
}

void CGuild::GuildPointChange(BYTE type, int amount, bool save)
{
	switch (type)
	{
		case POINT_SP:
		{
			m_data.power += amount;

			m_data.power = MINMAX(0, m_data.power, m_data.max_power);

			if (save)
			{
				SaveSkill();
			}

			for_each(m_memberOnline.begin(), m_memberOnline.end(), std::bind(&CGuild::SendSkillInfoPacket, this, std::placeholders::_1));
		}
		break;

		case POINT_EXP:
		{
			if (amount < 0 && m_data.exp < (DWORD)-amount)
			{
				m_data.exp = 0;
			}
			else
			{
				m_data.exp += amount;

				while (m_data.exp >= __guild_levelup_exp(m_data.level))
				{
					if (m_data.level < GUILD_MAX_LEVEL)
					{
						m_data.exp -= __guild_levelup_exp(m_data.level);
						++m_data.level;
						++m_data.skill_point;

						if (m_data.level > GUILD_MAX_LEVEL)
							m_data.level = GUILD_MAX_LEVEL;

						ComputeGuildPoints();
						GuildPointChange(POINT_SP, m_data.max_power - m_data.power);

						if (save)
							ChangeLadderPoint(GUILD_LADDER_POINT_PER_LEVEL);

						// NOTIFY_GUILD_EXP_CHANGE
						for_each(m_memberOnline.begin(), m_memberOnline.end(), std::bind(&CGuild::SendGuildInfoPacket, this, std::placeholders::_1));
						// END_OF_NOTIFY_GUILD_EXP_CHANGE
					}

#if defined(__GUILD_DONATE_ATTENDANCE__)
					if (m_data.level == GUILD_EXP_DONATE_LEVEL)
#else
					if (m_data.level == GUILD_MAX_LEVEL)
#endif
					{
						m_data.exp = 0;
					}
				}
			}

			TPacketGCGuild pack;
			pack.header = HEADER_GC_GUILD;
			pack.size = sizeof(pack) + 5;
			pack.subheader = GUILD_SUBHEADER_GC_CHANGE_EXP;

			TEMP_BUFFER buf;
			buf.write(&pack, sizeof(pack));
			buf.write(&m_data.level, 1);
			buf.write(&m_data.exp, 4);

			for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
			{
				LPDESC d = (*it)->GetDesc();

				if (d)
					d->Packet(buf.read_peek(), buf.size());
			}

			if (save)
				SaveLevel();
		}
		break;
	}
}

void CGuild::SkillRecharge()
{
	//GuildPointChange(POINT_SP, m_data.max_power / 2);
	//GuildPointChange(POINT_SP, 10);
}

void CGuild::SaveMember(DWORD pid)
{
	TGuildMemberContainer::iterator it = m_member.find(pid);

	if (it == m_member.end())
		return;

	DBManager::instance().Query(
		"UPDATE `guild_member%s` SET `grade` = %d, `offer` = %u, `is_general` = %d"
#if defined(__GUILD_DONATE_ATTENDANCE__)
		", `join_time` = FROM_UNIXTIME(%u)"
		", `attendance_time` = FROM_UNIXTIME(%u)"
		", `donate_time` = FROM_UNIXTIME(%u)"
		", `donate_count` = %u"
#endif
		" WHERE `pid` = %u AND `guild_id` = %u"
		, get_table_postfix()
		, it->second.grade
		, it->second.offer_exp
		, it->second.is_general
#if defined(__GUILD_DONATE_ATTENDANCE__)
		, it->second.join_time
		, it->second.attendance_time
		, it->second.donate_time
		, it->second.donate_count
#endif
		, pid
		, m_data.guild_id
	);
}

void CGuild::LevelChange(DWORD pid, BYTE level)
{
	TGuildMemberContainer::iterator cit = m_member.find(pid);

	if (cit == m_member.end())
		return;

	cit->second.level = level;

	TPacketGuildChangeMemberData gd_guild;

	gd_guild.guild_id = GetID();
	gd_guild.pid = pid;
	gd_guild.offer = cit->second.offer_exp;
	gd_guild.grade = cit->second.grade;
	gd_guild.level = level;
#if defined(__GUILD_DONATE_ATTENDANCE__)
	gd_guild.join_time = cit->second.join_time;
	gd_guild.attendance_time = cit->second.attendance_time;
	gd_guild.donate_time = cit->second.donate_time;
	gd_guild.donate_count = cit->second.donate_count;
#endif

	db_clientdesc->DBPacket(HEADER_GD_GUILD_CHANGE_MEMBER_DATA, 0, &gd_guild, sizeof(gd_guild));

	TPacketGCGuild pack;
	pack.header = HEADER_GC_GUILD;
	cit->second.name_flag = 0;
#if defined(__GUILD_DONATE_ATTENDANCE__)
	cit->second.attendance = __GetMemberAttendance(cit->second);
	cit->second.donate_count = __GetMemberDonateCount(cit->second);
#endif

	for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		LPDESC d = (*it)->GetDesc();

		if (d)
		{
			pack.subheader = GUILD_SUBHEADER_GC_LIST;
#if defined(__GUILD_DONATE_ATTENDANCE__)
			pack.size = sizeof(pack) + sizeof(TGuildMemberPacketData);
			d->BufferedPacket(&pack, sizeof(pack));
			d->Packet(&(cit->second), sizeof(TGuildMemberPacketData));
#else
			pack.size = sizeof(pack) + 13;
			d->BufferedPacket(&pack, sizeof(pack));
			d->Packet(&(cit->second), sizeof(DWORD) * 3 + 1);
#endif
		}
	}
}

void CGuild::ChangeMemberData(DWORD pid, DWORD offer, BYTE level, BYTE grade
#if defined(__GUILDRENEWAL_SYSTEM__)
	, BYTE is_general
#endif
#if defined(__GUILD_DONATE_ATTENDANCE__)
	, DWORD join_time
	, DWORD attendance_time
	, DWORD donate_time
	, BYTE donate_count
#endif
)
{
	TGuildMemberContainer::iterator cit = m_member.find(pid);
	if (cit == m_member.end())
		return;

	cit->second.offer_exp = offer;
	cit->second.level = level;
	cit->second.grade = grade;
	cit->second.name_flag = 0;
#if defined(__GUILDRENEWAL_SYSTEM__)
	cit->second.is_general = is_general;
#endif
#if defined(__GUILD_DONATE_ATTENDANCE__)
	cit->second.join_time = join_time;
	cit->second.attendance_time = attendance_time;
	cit->second.donate_time = donate_time;
	cit->second.donate_count = donate_count;
#endif

	TPacketGCGuild pack;
	memset(&pack, 0, sizeof(pack));
	pack.header = HEADER_GC_GUILD;

	for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		LPDESC d = (*it)->GetDesc();
		if (d)
		{
			pack.subheader = GUILD_SUBHEADER_GC_LIST;
#if defined(__GUILD_DONATE_ATTENDANCE__)
			pack.size = sizeof(pack) + sizeof(TGuildMemberPacketData);
			d->BufferedPacket(&pack, sizeof(pack));
			d->Packet(&(cit->second), sizeof(TGuildMemberPacketData));
#else
			pack.size = sizeof(pack) + 13;
			d->BufferedPacket(&pack, sizeof(pack));
			d->Packet(&(cit->second), sizeof(DWORD) * 3 + 1);
#endif
		}
	}
}

namespace
{
	struct FGuildChat
	{
		const char* c_pszText;

		FGuildChat(const char* c_pszText)
			: c_pszText(c_pszText)
		{
		}

		void operator()(LPCHARACTER ch)
		{
			ch->ChatPacket(CHAT_TYPE_GUILD, "%s", c_pszText);
		}
	};
}

void CGuild::P2PChat(const char* c_pszText)
{
	std::for_each(m_memberOnline.begin(), m_memberOnline.end(), FGuildChat(c_pszText));
}

void CGuild::Chat(const char* c_pszText)
{
	std::for_each(m_memberOnline.begin(), m_memberOnline.end(), FGuildChat(c_pszText));

	TPacketGGGuild p1;
	TPacketGGGuildChat p2;

	p1.bHeader = HEADER_GG_GUILD;
	p1.bSubHeader = GUILD_SUBHEADER_GG_CHAT;
	p1.dwGuild = GetID();
	strlcpy(p2.szText, c_pszText, sizeof(p2.szText));

	P2P_MANAGER::instance().Send(&p1, sizeof(TPacketGGGuild));
	P2P_MANAGER::instance().Send(&p2, sizeof(TPacketGGGuildChat));
}

LPCHARACTER CGuild::GetMasterCharacter()
{
	return CHARACTER_MANAGER::instance().FindByPID(GetMasterPID());
}

void CGuild::Packet(const void* buf, int size)
{
	for (auto it = m_memberOnline.begin(); it != m_memberOnline.end();++it)
	{
		LPDESC d = (*it)->GetDesc();

		if (d)
			d->Packet(buf, size);
	}
}

int CGuild::GetTotalLevel() const
{
	int total = 0;

	for (auto it = m_member.begin(); it != m_member.end(); ++it)
	{
		total += it->second.level;
	}

	return total;
}

bool CGuild::ChargeSP(LPCHARACTER ch, int iSP)
{
	int gold_pct = 100;

#if defined(__GUILDRENEWAL_SYSTEM__)
	if (m_data.level >= GUILD_BONUS_LEVEL_CHARGE_SP)
		gold_pct = 90;
#endif

	int gold = iSP * gold_pct;

	if (gold < iSP || ch->GetGold() < gold)
		return false;

	int iRemainSP = m_data.max_power - m_data.power;

	if (iSP > iRemainSP)
	{
		iSP = iRemainSP;
		gold = iSP * gold_pct;
	}

	ch->PointChange(POINT_GOLD, -gold);
	DBManager::instance().SendMoneyLog(MONEY_LOG_GUILD, 1, -gold);

#if defined(__GUILD_BANK_INFO__)
	LogManager::Instance().GuildBankLog(m_data.guild_id, ch->GetPlayerID(), gold, 0, GUILD_GOLD_TYPE_DRAGON_SP_RECOVER, 1);
#endif

	SendDBSkillUpdate(iSP);
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> %u의 용신력을 회복하였습니다.", iSP));
	}
	return true;
}

void CGuild::SkillUsableChange(DWORD dwSkillVnum, bool bUsable)
{
	DWORD dwRealVnum = dwSkillVnum - GUILD_SKILL_START;

	if (dwRealVnum >= GUILD_SKILL_COUNT)
		return;

	abSkillUsable[dwRealVnum] = bUsable;

	// GUILD_SKILL_COOLTIME_BUG_FIX
	sys_log(0, "CGuild::SkillUsableChange(guild=%s, skill=%d, usable=%d)", GetName(), dwSkillVnum, bUsable);
	// END_OF_GUILD_SKILL_COOLTIME_BUG_FIX
}

// GUILD_MEMBER_COUNT_BONUS
void CGuild::SetMemberCountBonus(int iBonus)
{
	m_iMemberCountBonus = iBonus;
	sys_log(0, "GUILD_IS_FULL_BUG : Bonus set to %d(val:%d)", iBonus, m_iMemberCountBonus);
}

void CGuild::BroadcastMemberCountBonus()
{
	TPacketGGGuild p1;

	p1.bHeader = HEADER_GG_GUILD;
	p1.bSubHeader = GUILD_SUBHEADER_GG_SET_MEMBER_COUNT_BONUS;
	p1.dwGuild = GetID();

	P2P_MANAGER::instance().Send(&p1, sizeof(TPacketGGGuild));
	P2P_MANAGER::instance().Send(&m_iMemberCountBonus, sizeof(int));
}

#if defined(__GUILDRENEWAL_SYSTEM__) || defined(__GUILD_DRAGONLAIR_SYSTEM__)
int CGuild::GetNearMemberCount(LPCHARACTER ch)
{
	int count = 0;

	TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin();;
	for (; it != m_memberOnline.end(); ++it)
	{
		LPCHARACTER member = *it;
		if (member == NULL)
			continue;

		if (ch->GetMapIndex() != member->GetMapIndex())
			continue;

		if (DISTANCE_APPROX(ch->GetX() - member->GetX(), ch->GetY() - member->GetY()) < 1000)
			++count;
	}

	return count;
}
#endif

int CGuild::GetMaxMemberCount()
{
	// GUILD_IS_FULL_BUG_FIX
	if (m_iMemberCountBonus < 0 || m_iMemberCountBonus > GUILD_MEMBER_COUNT_LARGE)
		m_iMemberCountBonus = 0;
	// END_GUILD_IS_FULL_BUG_FIX

	if (LC_IsHongKong() == true)
	{
		quest::PC* pPC = quest::CQuestManager::instance().GetPC(GetMasterPID());

		if (pPC != NULL)
		{
			if (pPC->GetFlag("guild.is_unlimit_member") == 1)
			{
				return INT_MAX;
			}
		}
	}

#if defined(__GUILDRENEWAL_SYSTEM__)
	return MIN(GUILD_MEMBER_MAX_NUM, 32 + 2 * (m_data.level - 1) + m_iMemberCountBonus);
#else
	return 32 + 2 * (m_data.level - 1) + m_iMemberCountBonus;
#endif
}
// END_OF_GUILD_MEMBER_COUNT_BONUS

void CGuild::AdvanceLevel(int iLevel)
{
	if (m_data.level == iLevel)
		return;

	m_data.level = MIN(GUILD_MAX_LEVEL, iLevel);
}

#if defined(__GUILDRENEWAL_SYSTEM__)
void CGuild::SetExp(int iExp)
{
	if (iExp >= __guild_levelup_exp(m_data.level))
	{
		m_data.exp = 0;
		AdvanceLevel(m_data.level + 1);
	}
	else
	{
		m_data.exp = iExp;
	}

	SaveLevel();
}

void CGuild::GiveExp(int iAmount)
{
	if (m_data.exp + iAmount < m_data.exp)
		return;

	if (iAmount < 0)
		return;

	TPacketGuildExpUpdate guild_exp;
	guild_exp.guild_id = GetID();
	guild_exp.amount = iAmount / 100;
	db_clientdesc->DBPacket(HEADER_GD_GUILD_EXP_UPDATE, 0, &guild_exp, sizeof(guild_exp));

	GuildPointChange(POINT_EXP, iAmount / 100, true);
}
#endif

void CGuild::RequestDepositMoney(LPCHARACTER ch, int iGold)
{
#if defined(__GUILDRENEWAL_SYSTEM__)
	if (iGold <= 0 || !GetMember(ch->GetPlayerID()) || !HasGradeAuth(GetMember(ch->GetPlayerID())->grade, GUILD_AUTH_BANK))
		return;

	if (!ch->CanDeposit())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("[Guild] You can only make one transaction every 10 seconds."));
		return;
	}

	const int64_t nTotalGold = static_cast<int64_t>(m_data.gold) + static_cast<int64_t>(iGold);
	if (nTotalGold >= GOLD_MAX)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("You cannot exchange as this would exceed the maximum amount of Yang."));
		return;
	}

	ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("[Guild] Deposited: %d Yang", iGold));
#else
	if (!ch->CanDeposit())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 잠시후에 이용해주십시오"));
		return;
	}
#endif

	if (ch->GetGold() < iGold)
		return;

	ch->PointChange(POINT_GOLD, -iGold);

	TPacketGDGuildMoney p;
	p.dwGuild = GetID();
	p.iGold = iGold;
	db_clientdesc->DBPacket(HEADER_GD_GUILD_DEPOSIT_MONEY, 0, &p, sizeof(p));

#if defined(__GUILD_BANK_INFO__)
	LogManager::Instance().GuildBankLog(m_data.guild_id, ch->GetPlayerID(), iGold, 0, GUILD_GOLD_TYPE_IN, 1);
#else
	char buf[64 + 1];
	snprintf(buf, sizeof(buf), "%u %s", GetID(), GetName());
	LogManager::instance().CharLog(ch, iGold, "GUILD_DEPOSIT", buf);

#endif

	ch->UpdateDepositPulse();

	sys_log(0, "GUILD: DEPOSIT %s:%u player %s[%u] gold %d",
		GetName(), GetID(), ch->GetName(), ch->GetPlayerID(), iGold);
}

void CGuild::RequestWithdrawMoney(LPCHARACTER ch, int iGold
#if defined(__GUILD_BANK_GOLD__)
	, bool bTax
	, bool bBuilding
#endif
)
{
#if defined(__GUILD_BANK_GOLD__)
	if (iGold <= 0 || !GetMember(ch->GetPlayerID()) || !HasGradeAuth(GetMember(ch->GetPlayerID())->grade, GUILD_AUTH_BANK))
		return;

	if (!bBuilding)
	{
		if (!ch->CanDeposit())
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("[Guild] You can only make one transaction every 10 seconds."));
			return;
		}

		const int64_t nTotalGold = static_cast<int64_t>(ch->GetGold()) + static_cast<int64_t>(iGold);
		if (nTotalGold >= GOLD_MAX)
		{
			ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("You cannot exchange as this would exceed the maximum amount of Yang."));
			return;
		}
	}
#else
	if (!ch->CanDeposit())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 잠시후에 이용해주십시오"));
		return;
	}

	if (ch->GetPlayerID() != GetMasterPID())
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 길드 금고에선 길드장만 출금할 수 있습니다."));
		return;
	}
#endif

	if (m_data.gold < iGold)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 가지고 있는 돈이 부족합니다."));
		return;
	}

#if defined(__GUILD_BANK_GOLD__)
	if (!bBuilding)
	{
		if (bTax && m_data.level < GUILD_BONUS_LEVEL_BANK_WITHDRAW_TAX)
		{
			int tax = quest::CQuestManager::instance().GetEventFlag("guildbank_withdraw_tax");
			if (tax <= 0 || tax > 100)
				tax = GUILD_BANK_GOLD_WITHDRAW_TAX;

			int deduct_gold = iGold - (iGold * tax / 100);
			ch->PointChange(POINT_GOLD, deduct_gold);
			ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("[Guild] After deduction of %d%% taxes you receive %d Yang.", tax, deduct_gold));
		}
		else
		{
			ch->PointChange(POINT_GOLD, iGold);
			ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("[Guild] Withdrawn: %d Yang", iGold));
		}

		LogManager::Instance().GuildBankLog(m_data.guild_id, ch->GetPlayerID(), iGold, 0, GUILD_GOLD_TYPE_OUT, 1);

		SetLastBankGoldUse(ch->GetName(), false);
	}
#endif

	TPacketGDGuildMoney p;
	p.dwGuild = GetID();
	p.iGold = iGold;
	db_clientdesc->DBPacket(HEADER_GD_GUILD_WITHDRAW_MONEY, 0, &p, sizeof(p));

	ch->UpdateDepositPulse();
}

void CGuild::RecvMoneyChange(int iGold)
{
	m_data.gold = iGold;

	TPacketGCGuild p;
	p.header = HEADER_GC_GUILD;
	p.size = sizeof(p) + sizeof(int);
	p.subheader = GUILD_SUBHEADER_GC_MONEY_CHANGE;

	for (auto it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		LPCHARACTER ch = *it;
		LPDESC d = ch->GetDesc();
		d->BufferedPacket(&p, sizeof(p));
		d->Packet(&iGold, sizeof(int));
	}
}

#if !defined(__GUILD_BANK_GOLD__)
void CGuild::RecvWithdrawMoneyGive(int iChangeGold)
{
	LPCHARACTER ch = GetMasterCharacter();

	if (ch)
	{
		ch->PointChange(POINT_GOLD, iChangeGold);
		sys_log(0, "GUILD: WITHDRAW %s:%u player %s[%u] gold %d", GetName(), GetID(), ch->GetName(), ch->GetPlayerID(), iChangeGold);
	}

	TPacketGDGuildMoneyWithdrawGiveReply p;
	p.dwGuild = GetID();
	p.iChangeGold = iChangeGold;
	p.bGiveSuccess = ch ? 1 : 0;
	db_clientdesc->DBPacket(HEADER_GD_GUILD_WITHDRAW_MONEY_GIVE_REPLY, 0, &p, sizeof(p));
}
#endif

bool CGuild::HasLand()
{
	return building::CManager::instance().FindLandByGuild(GetID()) != NULL;
}

// GUILD_JOIN_BUG_FIX
/// 길드 초대 event 정보
EVENTINFO(TInviteGuildEventInfo)
{
	DWORD dwInviteePID; ///< 초대받은 character 의 PID
	DWORD dwGuildID; ///< 초대한 Guild 의 ID

	TInviteGuildEventInfo()
		: dwInviteePID(0)
		, dwGuildID(0)
	{
	}
};

/**
 * 길드 초대 event callback 함수.
 * event 가 발동하면 초대 거절로 처리한다.
 */
EVENTFUNC(GuildInviteEvent)
{
	TInviteGuildEventInfo* pInfo = dynamic_cast<TInviteGuildEventInfo*>(event->info);

	if (pInfo == NULL)
	{
		sys_err("GuildInviteEvent> <Factor> Null pointer");
		return 0;
	}

	CGuild* pGuild = CGuildManager::instance().FindGuild(pInfo->dwGuildID);

	if (pGuild)
	{
		sys_log(0, "GuildInviteEvent %s", pGuild->GetName());
		pGuild->InviteDeny(pInfo->dwInviteePID);
	}

	return 0;
}

void CGuild::Invite(LPCHARACTER pchInviter, LPCHARACTER pchInvitee)
{
	if (quest::CQuestManager::instance().GetPCForce(pchInviter->GetPlayerID())->IsRunning() == true)
	{
		pchInviter->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 상대방이 초대 신청을 받을 수 없는 상태입니다."));
		return;
	}

	if (quest::CQuestManager::instance().GetPCForce(pchInvitee->GetPlayerID())->IsRunning() == true)
		return;

	if (pchInvitee->IsBlockMode(BLOCK_GUILD_INVITE))
	{
		pchInviter->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 상대방이 길드 초대 거부 상태입니다."));
		return;
	}
	else if (!HasGradeAuth(GetMember(pchInviter->GetPlayerID())->grade, GUILD_AUTH_ADD_MEMBER))
	{
		pchInviter->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 길드원을 초대할 권한이 없습니다."));
		return;
	}
	else if (pchInvitee->GetEmpire() != pchInviter->GetEmpire())
	{
		pchInviter->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 다른 제국 사람을 길드에 초대할 수 없습니다."));
		return;
	}

	GuildJoinErrCode errcode = VerifyGuildJoinableCondition(pchInvitee);
	switch (errcode)
	{
		case GERR_NONE: break;
		case GERR_WITHDRAWPENALTY:
			pchInviter->ChatPacket(CHAT_TYPE_INFO,
				LC_STRING("<길드> 탈퇴한 후 %d일이 지나지 않은 사람은 길드에 초대할 수 없습니다.",
					quest::CQuestManager::instance().GetEventFlag("guild_withdraw_delay")));
			return;
		case GERR_COMMISSIONPENALTY:
			pchInviter->ChatPacket(CHAT_TYPE_INFO,
				LC_STRING("<길드> 길드를 해산한 지 %d일이 지나지 않은 사람은 길드에 초대할 수 없습니다.",
					quest::CQuestManager::instance().GetEventFlag("guild_disband_delay")));
			return;
		case GERR_ALREADYJOIN: pchInviter->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 상대방이 이미 다른 길드에 속해있습니다.")); return;
		case GERR_GUILDISFULL: pchInviter->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 최대 길드원 수를 초과했습니다.")); return;
		case GERR_GUILD_IS_IN_WAR: pchInviter->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 현재 길드가 전쟁 중 입니다.")); return;
		case GERR_INVITE_LIMIT: pchInviter->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 현재 신규 가입 제한 상태 입니다.")); return;

		default: sys_err("ignore guild join error(%d)", errcode); return;
	}

	if (m_GuildInviteEventMap.end() != m_GuildInviteEventMap.find(pchInvitee->GetPlayerID()))
		return;

	//
	// 이벤트 생성
	// 
	TInviteGuildEventInfo* pInfo = AllocEventInfo<TInviteGuildEventInfo>();
	pInfo->dwInviteePID = pchInvitee->GetPlayerID();
	pInfo->dwGuildID = GetID();

	m_GuildInviteEventMap.insert(EventMap::value_type(pchInvitee->GetPlayerID(), event_create(GuildInviteEvent, pInfo, PASSES_PER_SEC(10))));

	//
	// 초대 받는 character 에게 초대 패킷 전송
	// 

	DWORD gid = GetID();

	TPacketGCGuild p;
	p.header = HEADER_GC_GUILD;
	p.size = sizeof(p) + sizeof(DWORD) + GUILD_NAME_MAX_LEN;
	p.subheader = GUILD_SUBHEADER_GC_GUILD_INVITE;

	TEMP_BUFFER buf;
	buf.write(&p, sizeof(p));
	buf.write(&gid, sizeof(DWORD));
	buf.write(GetName(), GUILD_NAME_MAX_LEN);

	pchInvitee->GetDesc()->Packet(buf.read_peek(), buf.size());
}

void CGuild::InviteAccept(LPCHARACTER pchInvitee)
{
	EventMap::iterator itFind = m_GuildInviteEventMap.find(pchInvitee->GetPlayerID());
	if (itFind == m_GuildInviteEventMap.end())
	{
		sys_log(0, "GuildInviteAccept from not invited character(invite guild: %s, invitee: %s)", GetName(), pchInvitee->GetName());
		return;
	}

	event_cancel(&itFind->second);
	m_GuildInviteEventMap.erase(itFind);

	GuildJoinErrCode errcode = VerifyGuildJoinableCondition(pchInvitee);
	switch (errcode)
	{
		case GERR_NONE: break;
		case GERR_WITHDRAWPENALTY:
			pchInvitee->ChatPacket(CHAT_TYPE_INFO,
				LC_STRING("<길드> 탈퇴한 후 %d일이 지나지 않은 사람은 길드에 초대할 수 없습니다.",
					quest::CQuestManager::instance().GetEventFlag("guild_withdraw_delay")));
			return;
		case GERR_COMMISSIONPENALTY:
			pchInvitee->ChatPacket(CHAT_TYPE_INFO,
				LC_STRING("<길드> 길드를 해산한 지 %d일이 지나지 않은 사람은 길드에 초대할 수 없습니다.",
					quest::CQuestManager::instance().GetEventFlag("guild_disband_delay")));
			return;
		case GERR_ALREADYJOIN: pchInvitee->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 상대방이 이미 다른 길드에 속해있습니다.")); return;
		case GERR_GUILDISFULL: pchInvitee->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 최대 길드원 수를 초과했습니다.")); return;
		case GERR_GUILD_IS_IN_WAR: pchInvitee->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 현재 길드가 전쟁 중 입니다.")); return;
		case GERR_INVITE_LIMIT: pchInvitee->ChatPacket(CHAT_TYPE_INFO, LC_STRING("<길드> 현재 신규 가입 제한 상태 입니다.")); return;

		default: sys_err("ignore guild join error(%d)", errcode); return;
	}

	RequestAddMember(pchInvitee, 15);
}

void CGuild::InviteDeny(DWORD dwPID)
{
	EventMap::iterator itFind = m_GuildInviteEventMap.find(dwPID);
	if (itFind == m_GuildInviteEventMap.end())
	{
		sys_log(0, "GuildInviteDeny from not invited character(invite guild: %s, invitee PID: %d)", GetName(), dwPID);
		return;
	}

	event_cancel(&itFind->second);
	m_GuildInviteEventMap.erase(itFind);
}

CGuild::GuildJoinErrCode CGuild::VerifyGuildJoinableCondition(const LPCHARACTER pchInvitee)
{
	if (get_global_time() - pchInvitee->GetQuestFlag("guild_manage.new_withdraw_time")
		< CGuildManager::instance().GetWithdrawDelay())
		return GERR_WITHDRAWPENALTY;
	else if (get_global_time() - pchInvitee->GetQuestFlag("guild_manage.new_disband_time")
		< CGuildManager::instance().GetDisbandDelay())
		return GERR_COMMISSIONPENALTY;
	else if (pchInvitee->GetGuild())
		return GERR_ALREADYJOIN;
	else if (GetMemberCount() >= GetMaxMemberCount())
	{
		sys_log(1, "GuildName = %s, GetMemberCount() = %d, GetMaxMemberCount() = %d (32 + MAX(level(%d)-10, 0) * 2 + bonus(%d)",
			GetName(), GetMemberCount(), GetMaxMemberCount(), m_data.level, m_iMemberCountBonus);
		return GERR_GUILDISFULL;
	}
	else if (UnderAnyWar() != 0)
	{
		return GERR_GUILD_IS_IN_WAR;
	}
	else if (LC_IsBrazil())
	{
		std::unique_ptr<SQLMsg> pMsg(DBManager::instance().DirectQuery("SELECT value FROM guild_invite_limit WHERE id=%d", GetID()));

		if (pMsg->Get()->uiNumRows > 0)
		{
			MYSQL_ROW row = mysql_fetch_row(pMsg->Get()->pSQLResult);
			time_t limit_time = 0;
			str_to_number(limit_time, row[0]);

			if (test_server)
			{
				limit_time += quest::CQuestManager::instance().GetEventFlag("guild_invite_limit") * 60;
			}
			else
			{
				limit_time += quest::CQuestManager::instance().GetEventFlag("guild_invite_limit") * 24 * 60 * 60;
			}

			if (get_global_time() < limit_time) return GERR_INVITE_LIMIT;
		}
	}

	return GERR_NONE;
}
// END_OF_GUILD_JOIN_BUG_FIX

bool CGuild::ChangeMasterTo(DWORD dwPID)
{
	if (GetMember(dwPID) == NULL) return false;

	TPacketChangeGuildMaster p;
	p.dwGuildID = GetID();
	p.idFrom = GetMasterPID();
	p.idTo = dwPID;

	db_clientdesc->DBPacket(HEADER_GD_REQ_CHANGE_GUILD_MASTER, 0, &p, sizeof(p));

	return true;
}

void CGuild::SendGuildDataUpdateToAllMember(SQLMsg* pmsg)
{
	TGuildMemberOnlineContainer::iterator iter = m_memberOnline.begin();
	for (; iter != m_memberOnline.end(); ++iter)
	{
		SendGuildInfoPacket(*iter);
		SendAllGradePacket(*iter);
	}
}

#if defined(__GUILDRENEWAL_SYSTEM__)
void CGuild::SendLandInfoPacket(LPCHARACTER ch)
{
	LPDESC d = ch->GetDesc();
	if (!d)
		return;

	using namespace building;

	CLand* land = CManager::instance().FindLandByGuild(m_data.guild_id);
	if (!land)
		return;

	DWORD map_index = land->GetMapIndex();
	const TMapRegion* mapRegion = SECTREE_MANAGER::instance().GetMapRegion(map_index);
	if (!mapRegion)
		return;

	DWORD bank_level = 0;
	const std::vector<LPOBJECT>& land_objects = land->GetObjects();

	TPacketGCGuild gc_guild;
	gc_guild.header = HEADER_GC_GUILD;
	gc_guild.subheader = GUILD_SUBHEADER_GC_BASE_INFO;
	gc_guild.size = sizeof(gc_guild) + sizeof(map_index) + sizeof(bank_level) + sizeof(TGuildBuildingInfo) * land_objects.size();

	TEMP_BUFFER buf;
	buf.write(&gc_guild, sizeof(gc_guild));
	buf.write(&map_index, sizeof(map_index));
	buf.write(&bank_level, sizeof(bank_level));

	for (const LPOBJECT& obj : land_objects)
	{
		if (!obj)
			continue;

		TGuildBuildingInfo info;
		info.vnum = obj->GetVnum();
		info.vid = obj->GetVID();
		info.x = obj->GetX() - mapRegion->sx;
		info.y = obj->GetY() - mapRegion->sy;
		info.angle = obj->GetZRotation();

		buf.write(&info, sizeof(info));
	}

	d->Packet(buf.read_peek(), buf.size());
}

void CGuild::P2PUpdateBaseInfo()
{
	using namespace building;

	CLand* land = CManager::instance().FindLandByGuild(m_data.guild_id);
	if (!land)
		return;

	DWORD map_index = land->GetMapIndex();
	const TMapRegion* mapRegion = SECTREE_MANAGER::instance().GetMapRegion(map_index);
	if (!mapRegion)
		return;

	DWORD bank_level = 0;
	const std::vector<LPOBJECT>& land_objects = land->GetObjects();

	TPacketGCGuild gc_guild;
	gc_guild.header = HEADER_GC_GUILD;
	gc_guild.subheader = GUILD_SUBHEADER_GC_BASE_INFO;
	gc_guild.size = sizeof(gc_guild) + sizeof(map_index) + sizeof(bank_level) + sizeof(TGuildBuildingInfo) * land_objects.size();

	TEMP_BUFFER buf;
	buf.write(&gc_guild, sizeof(gc_guild));
	buf.write(&map_index, sizeof(map_index));
	buf.write(&bank_level, sizeof(bank_level));

	for (const LPOBJECT& obj : land_objects)
	{
		if (!obj)
			continue;

		TGuildBuildingInfo info;
		info.vnum = obj->GetVnum();
		info.vid = obj->GetVID();
		info.x = obj->GetX() - mapRegion->sx;
		info.y = obj->GetY() - mapRegion->sy;
		info.angle = obj->GetZRotation();

		buf.write(&info, sizeof(info));
	}

	TGuildMemberOnlineContainer::iterator it;
	for (it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		LPDESC d = (*it)->GetDesc();
		if (d)
			d->Packet(buf.read_peek(), buf.size());
	}
}
#endif

#if defined(__GUILD_BANK_INFO__)
void CGuild::SendBankInfoPacket(LPCHARACTER ch)
{
	// todo :: add pulse
	LPDESC d = ch->GetDesc();
	if (!d)
		return;

	std::unique_ptr<SQLMsg> msg(DBManager::Instance().DirectQuery(
		"SELECT `name`, `vnum`, `inout`, `count`, `datatype`"
		" FROM `log`.`guildbank_log` JOIN `player`.`player%s` ON `pid` = `id`"
		" WHERE `gid` = %u ORDER BY `datetime` DESC LIMIT 100"
		, get_table_postfix(), m_data.guild_id));

	if (!msg || msg->Get()->uiNumRows == 0)
		return;

	TPacketGCGuild gc_guild;
	gc_guild.header = HEADER_GC_GUILD;
	gc_guild.size = sizeof(TPacketGCGuild) + sizeof(TGuildBankInfo) * msg->Get()->uiNumRows;
	gc_guild.subheader = GUILD_SUBHEADER_GC_BANK_INFO;

	TEMP_BUFFER buf;
	buf.write(&gc_guild, sizeof(gc_guild));

	MYSQL_ROW row;
	while ((row = mysql_fetch_row(msg->Get()->pSQLResult)))
	{
		int col = 0;

		TGuildBankInfo info;
		strlcpy(info.szName, row[col++], sizeof(info.szName));
		strlcpy(info.szItemName, row[col++], sizeof(info.szItemName));
		info.bItemInOut = static_cast<BYTE>(atoi(row[col++]));
		info.bItemCount = static_cast<BYTE>(atoi(row[col++]));
		info.bDataType = static_cast<BYTE>(atoi(row[col++]));

		if (info.bDataType == 0 && isnhdigit(*info.szItemName))
		{
			DWORD item_vnum = (DWORD)atoi(info.szItemName);
#if defined(__LOCALE_CLIENT__)
			strlcpy(info.szItemName, LC_ITEM(item_vnum), sizeof(info.szItemName));
#else
			const TItemTable* item_table = ITEM_MANAGER::instance().GetTable(item_vnum);
			strlcpy(info.szItemName, item_table ? item_table->szLocaleName : "NoNAme", sizeof(info.szItemName));
#endif
		}

		buf.write(&info, sizeof(info));
	}

	d->Packet(buf.read_peek(), buf.size());
}

void CGuild::SendBankGoldInfoPacket(LPCHARACTER ch)
{
	LPDESC d = ch->GetDesc();
	if (!d)
		return;

	TPacketGCGuild gc_guild;
	gc_guild.header = HEADER_GC_GUILD;
	gc_guild.size = sizeof(gc_guild) + sizeof(m_data.last_gold_withdrawer) + sizeof(m_data.last_bank_withdrawer);
	gc_guild.subheader = GUILD_SUBHEADER_GC_BASE_INFO_BANK_GOLD;

	TEMP_BUFFER buf;
	buf.write(&gc_guild, sizeof(gc_guild));
	buf.write(m_data.last_gold_withdrawer, sizeof(m_data.last_gold_withdrawer));
	buf.write(m_data.last_bank_withdrawer, sizeof(m_data.last_bank_withdrawer));

	d->Packet(buf.read_peek(), buf.size());
}

void SendLastWithdrawer(DWORD guild_id)
{
	db_clientdesc->DBPacket(HEADER_GD_GUILD_LAST_BANK_GOLD_USE, 0, &guild_id, sizeof(guild_id));
}

void CGuild::SetLastBankGoldUse(const char* last_withdrawer, bool is_bank_withdraw)
{
	if (is_bank_withdraw)
	{
		strlcpy(m_data.last_bank_withdrawer, last_withdrawer, CHARACTER_NAME_MAX_LEN + 1);
	}
	else
	{
		strlcpy(m_data.last_gold_withdrawer, last_withdrawer, CHARACTER_NAME_MAX_LEN + 1);
	}

	const char* column = is_bank_withdraw ? "last_bank_withdrawer" : "last_gold_withdrawer";
	DBManager::instance().FuncAfterQuery(std::bind(&SendLastWithdrawer, GetID()),
		"UPDATE `guild%s` SET `%s` = '%s' WHERE `id` = %u", get_table_postfix(), column, last_withdrawer, GetID());

	TPacketGCGuild gc_guild;
	gc_guild.header = HEADER_GC_GUILD;
	gc_guild.size = sizeof(gc_guild) + sizeof(m_data.last_gold_withdrawer) + sizeof(m_data.last_bank_withdrawer);
	gc_guild.subheader = GUILD_SUBHEADER_GC_BASE_INFO_BANK_GOLD;

	TEMP_BUFFER buf;
	buf.write(&gc_guild, sizeof(gc_guild));
	buf.write(m_data.last_gold_withdrawer, sizeof(m_data.last_gold_withdrawer));
	buf.write(m_data.last_bank_withdrawer, sizeof(m_data.last_bank_withdrawer));

	for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
	{
		LPDESC d = (*it)->GetDesc();
		if (d)
			d->Packet(buf.read_peek(), buf.size());
	}
}

void CGuild::P2PUpdateLastBankGoldUse()
{
	DBManager::instance().FuncQuery(std::bind(&CGuild::__P2PUpdateLastBankGoldUse, this, std::placeholders::_1),
		"SELECT `last_gold_withdrawer`, `last_bank_withdrawer` FROM `guild%s` WHERE `id` = %u",
		get_table_postfix(), m_data.guild_id);
}

void CGuild::__P2PUpdateLastBankGoldUse(SQLMsg* pmsg)
{
	if (pmsg->Get()->uiNumRows)
	{
		MYSQL_ROW row = mysql_fetch_row(pmsg->Get()->pSQLResult);

		strlcpy(m_data.last_gold_withdrawer, row[0], sizeof(m_data.last_gold_withdrawer));
		strlcpy(m_data.last_bank_withdrawer, row[1], sizeof(m_data.last_bank_withdrawer));

		TPacketGCGuild gc_guild;
		gc_guild.header = HEADER_GC_GUILD;
		gc_guild.size = sizeof(gc_guild) + sizeof(m_data.last_gold_withdrawer) + sizeof(m_data.last_bank_withdrawer);
		gc_guild.subheader = GUILD_SUBHEADER_GC_BASE_INFO_BANK_GOLD;

		TEMP_BUFFER buf;
		buf.write(&gc_guild, sizeof(gc_guild));
		buf.write(m_data.last_gold_withdrawer, sizeof(m_data.last_gold_withdrawer));
		buf.write(m_data.last_bank_withdrawer, sizeof(m_data.last_bank_withdrawer));

		for (TGuildMemberOnlineContainer::iterator it = m_memberOnline.begin(); it != m_memberOnline.end(); ++it)
		{
			LPDESC d = (*it)->GetDesc();
			if (d)
				d->Packet(buf.read_peek(), buf.size());
		}
	}
}
#endif

#if defined(__GUILD_WAR_EXTEND__)
void CGuild::SendWarInfoPacket(LPCHARACTER ch)
{
	__SendWarRecordInfoPacket(ch);
	__SendLadderRankingPacket(ch);
}

void CGuild::__SendWarRecordInfoPacket(LPCHARACTER ch)
{
	LPDESC d = ch->GetDesc();
	if (!d)
		return;

	TGuildWarRecordInfo info;
	memcpy(info.dwWin, m_data.win, sizeof(DWORD) * GUILD_WAR_TYPE_MAX_NUM);
	memcpy(info.dwDraw, m_data.draw, sizeof(DWORD) * GUILD_WAR_TYPE_MAX_NUM);
	memcpy(info.dwLoss, m_data.loss, sizeof(DWORD) * GUILD_WAR_TYPE_MAX_NUM);

	TPacketGCGuild gc_guild;
	gc_guild.header = HEADER_GC_GUILD;
	gc_guild.size = sizeof(gc_guild) + sizeof(info);
	gc_guild.subheader = GUILD_SUBHEADER_GC_WAR_INFO;

	d->BufferedPacket(&gc_guild, sizeof(gc_guild));
	d->Packet(&info, sizeof(info));
}

void CGuild::__SendLadderRankingPacket(LPCHARACTER ch)
{
	LPDESC d = ch->GetDesc();
	if (!d)
		return;

	TPacketGCGuild gc_guild;
	gc_guild.header = HEADER_GC_GUILD;
	gc_guild.size = sizeof(gc_guild) + sizeof(m_data.ladder_point);
	gc_guild.subheader = GUILD_SUBHEADER_GC_SCORE_INFO;

	int rank = CGuildManager::Instance().GetRank(this);
	gc_guild.size += sizeof(rank);

	d->BufferedPacket(&gc_guild, sizeof(gc_guild));
	d->BufferedPacket(&m_data.ladder_point, sizeof(m_data.ladder_point));
	d->Packet(&rank, sizeof(rank));
}
#endif

#if defined(__GUILD_DONATE_ATTENDANCE__)
void CGuild::SendAttendanceResultPacket(LPCHARACTER ch, BYTE result)
{
	LPDESC d = ch->GetDesc();
	if (!d)
		return;

	TPacketGCGuild gc_guild;
	gc_guild.header = HEADER_GC_GUILD;
	gc_guild.size = sizeof(gc_guild) + sizeof(BYTE);
	gc_guild.subheader = GUILD_SUBHEADER_GC_ATTENDANCE_RESULT;

	d->BufferedPacket(&gc_guild, sizeof(gc_guild));
	d->Packet(&result, sizeof(BYTE));
}

void CGuild::Attendance(LPCHARACTER ch)
{
	TGuildMember* m = GetMember(ch->GetPlayerID());
	if (!m)
		return;

	// Calculate the "reset point" of today based on epoch + offset.
	// This makes daily attendance independent of timezone/DST issues.
	const time_t now = get_global_time();
	const time_t reset_off = GUILD_ATTENDANCE_RESET_HOUR * 3600;
	const time_t today_reset = ((now - reset_off) / 86400) * 86400 + reset_off;

	// Block attendance if the member joined today.
	if (quest::CQuestManager::instance().GetEventFlag("guild_donate_delay") == 1)
	{
		if (m->join_time >= today_reset)
		{
			SendAttendanceResultPacket(ch, GUILD_ATTENDANCE_FAIL_JOIN_TIME);
			return;
		}
	}

	// Already attended today?
	if (m->attendance_time >= today_reset)
	{
		SendAttendanceResultPacket(ch, GUILD_ATTENDANCE_ALREADY);
		return;
	}

	// Mark attendance immediately and save to DB
	m->attendance_time = now;
	SaveMember(ch->GetPlayerID());

	// Broadcast the update to all game servers so attendance can't
	// be repeated when switching channels.
	TPacketGuildChangeMemberData gd_guild;
	gd_guild.guild_id = GetID();
	gd_guild.pid = ch->GetPlayerID();
	gd_guild.offer = m->offer_exp;
	gd_guild.level = ch->GetLevel();
	gd_guild.grade = m->grade;
	gd_guild.join_time = m->join_time;
	gd_guild.attendance_time = m->attendance_time;
	gd_guild.donate_time = m->donate_time;
	gd_guild.donate_count = m->donate_count;
	db_clientdesc->DBPacket(HEADER_GD_GUILD_CHANGE_MEMBER_DATA, 0, &gd_guild, sizeof(gd_guild));

	std::vector<DWORD> attenders;
	TGuildMemberContainer::iterator it = m_member.begin();
	for (; it != m_member.end(); ++it)
	{
		if (__GetMemberAttendance(it->second))
			attenders.push_back(it->first);
	}

	// Calculate medals based on attendance count.
	// Formula: for every 10 members attending, reward increases.
	// Example: 10 members = 1 medal, 20 = 3, 30 = 5 ... 70 = 12.
	int mh = MINMAX(1, (static_cast<int>(attenders.size()) / 10 - 1) * 2, m_member.size());
	ch->PointChange(POINT_MEDAL_OF_HONOR, mh, true);
}

bool CGuild::__GetMemberAttendance(TGuildMember& m)
{
	// Calculate today's reset point (e.g. 5:00 AM) using epoch math.
	// This avoids problems with timezones or daylight savings.
	const time_t now = get_global_time();
	const time_t reset_off = GUILD_ATTENDANCE_RESET_HOUR * 3600;
	const time_t today_reset = ((now - reset_off) / 86400) * 86400 + reset_off;

	// If attendance_time is after today's reset, member already attended today.
	return m.attendance_time >= today_reset;
}

void CGuild::SendDonateResultPacket(LPCHARACTER ch, BYTE result)
{
	LPDESC d = ch->GetDesc();
	if (!d)
		return;

	TPacketGCGuild gc_guild;
	gc_guild.header = HEADER_GC_GUILD;
	gc_guild.size = sizeof(gc_guild) + sizeof(BYTE);
	gc_guild.subheader = GUILD_SUBHEADER_GC_DONATE_RESULT;

	d->BufferedPacket(&gc_guild, sizeof(gc_guild));
	d->Packet(&result, sizeof(BYTE));
}

BYTE CGuild::__GetMemberDonateCount(TGuildMember& m)
{
	// Calculate the "reset point" of the current day in epoch time.
	// This defines when the daily donate count resets, based on GUILD_DONATE_RESET_HOUR.
	const time_t now = get_global_time();
	const time_t reset_off = GUILD_DONATE_RESET_HOUR * 3600;
	const time_t today_reset = ((now - reset_off) / 86400) * 86400 + reset_off;

	// If the member's last donate time was before today's reset point,
	// then it's a new day for this player, reset their donate count.
	if (m.donate_time < today_reset)
	{
		sys_log(0, "resetting donate count for %s (%d)", m.name.c_str(), m.pid);
		m.donate_count = GUILD_DONATE_MAX_COUNT_PER_DAY;
		SaveMember(m.pid);

		/*
		TPacketGuildChangeMemberData gd;
		gd.guild_id = GetID();
		gd.pid = m.pid;
		gd.offer = m.offer_exp;
		gd.level = m.level;
		gd.grade = m.grade;
		gd.join_time = m.join_time;
		gd.attendance_time = m.attendance_time;
		gd.donate_time = m.donate_time;
		gd.donate_count = m.donate_count;
		db_clientdesc->DBPacket(HEADER_GD_GUILD_CHANGE_MEMBER_DATA, 0, &gd, sizeof(gd));
		*/
	}

	return m.donate_count;
}

void CGuild::Donate(LPCHARACTER ch, BYTE type)
{
	if (type != GUILD_DONATE_TYPE_NORMAL &&
		type != GUILD_DONATE_TYPE_MIDDLE &&
		type != GUILD_DONATE_TYPE_HIGH)
	{
		sys_err("invalid donate type %u", type);
		return;
	}

	LPDESC d = ch->GetDesc();
	if (!d)
		return;

	TGuildMember* m = GetMember(ch->GetPlayerID());
	if (!m)
		return;

	if (!ch->GetGuildDonate())
		return;

	if (ch->GetLevel() < GUILD_DONATE_LEVEL)
	{
		SendDonateResultPacket(ch, GUILD_DONATE_FAIL_NOT_ENOUGH_LEVEL);
		return;
	}

	if (quest::CQuestManager::instance().GetEventFlag("guild_donate_delay") == 1)
	{
		if (m->join_time + (60 * 60 * 24) > get_global_time())
		{
			SendDonateResultPacket(ch, GUILD_DONATE_FAIL_TIME);
			return;
		}
	}

	BYTE donate_count = __GetMemberDonateCount(*m);
	if (donate_count == 0)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("[Guild] You have already donated the maximum amount of EXP."));
		return;
	}

	const TGuildDonateInfo& info = aGuildDonateInfo[type];
	if (type == GUILD_DONATE_TYPE_NORMAL)
	{
		if (ch->GetGold() < info.iGiveExpAmount)
		{
			SendDonateResultPacket(ch, GUILD_DONATE_FAIL_NOT_ENOUGH_YANG);
			return;
		}
	}
	else
	{
		if (ch->CountSpecifyItem(info.iGiveItemVnum) < info.iGiveItemCount)
		{
			SendDonateResultPacket(ch, type == GUILD_DONATE_TYPE_MIDDLE
				? GUILD_DONATE_FAIL_NOT_ENOUGH_MIDDLE_ITEM
				: GUILD_DONATE_FAIL_NOT_ENOUGH_HIGH_ITEM);
			return;
		}
	}

	DWORD reward_vnum = info.aiGetItemVnum[number(0, info.aiGetItemVnum.size() - 1)];
	LPITEM item = ITEM_MANAGER::Instance().CreateItem(reward_vnum, info.iGetItemRandomCount);
	if (!item)
	{
		sys_err("cannot create item by vnum %u (name: %s)", reward_vnum, GetName());
		return;
	}

	int empty_pos = item->IsDragonSoul() ? ch->GetEmptyDragonSoulInventory(item) : ch->GetEmptyInventory(item->GetSize());
	if (empty_pos < 0)
	{
		M2_DESTROY_ITEM(item);

		SendDonateResultPacket(ch, GUILD_DONATE_FAIL_NOT_ENOUGH_INVENTORY);
		return;
	}

	if (type == GUILD_DONATE_TYPE_NORMAL)
	{
		ch->PointChange(POINT_GOLD, -info.iGiveExpAmount);
	}
	else
	{
		ch->RemoveSpecifyItem(info.iGiveItemVnum, info.iGiveItemCount);
	}

	m->donate_count = --donate_count;
	m->donate_time = get_global_time();

	if (m_data.level < GUILD_MAX_LEVEL)
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("[Guild] %d EXP has been donated.", info.iGetExpAmount));

		TPacketGuildExpUpdate guild_exp;
		guild_exp.guild_id = GetID();
		guild_exp.amount = info.iGetExpAmount / 100;
		db_clientdesc->DBPacket(HEADER_GD_GUILD_EXP_UPDATE, 0, &guild_exp, sizeof(guild_exp));

		GuildPointChange(POINT_EXP, info.iGetExpAmount / 100, true);

		m->offer_exp += info.iGetExpAmount / 100;
		m->name_flag = 0;
	}
	else
	{
		ch->ChatPacket(CHAT_TYPE_INFO, LC_STRING("Maximum guild level reached. No more donations possible."));
	}

	TPacketGCGuild gc_guild;
	gc_guild.header = HEADER_GC_GUILD;
	gc_guild.size = sizeof(TPacketGCGuild) + sizeof(TGuildMemberPacketData);
	gc_guild.subheader = GUILD_SUBHEADER_GC_LIST;
	d->BufferedPacket(&gc_guild, sizeof(TPacketGCGuild));
	d->Packet(&(*m), sizeof(TGuildMemberPacketData));

	SaveMember(ch->GetPlayerID());

	TPacketGuildChangeMemberData gd_guild;
	gd_guild.guild_id = GetID();
	gd_guild.pid = ch->GetPlayerID();
	gd_guild.offer = m->offer_exp;
	gd_guild.level = ch->GetLevel();
	gd_guild.grade = m->grade;
	gd_guild.join_time = m->join_time;
	gd_guild.attendance_time = m->attendance_time;
	gd_guild.donate_time = m->donate_time;
	gd_guild.donate_count = m->donate_count;
	db_clientdesc->DBPacket(HEADER_GD_GUILD_CHANGE_MEMBER_DATA, 0, &gd_guild, sizeof(gd_guild));

	ch->AutoGiveItem(item, true, true);
	ch->PointChange(POINT_MEDAL_OF_HONOR, info.iGetMedalOfHonor, true);

	SendDonateResultPacket(ch, GUILD_DONATE_SUCCESS);
}
#endif
