/**
* Filename: StatusEffectManager.cpp
* Author: Owsap
* Description: Status Effect Shower (Target Affect Shower)
**/

#include "StdAfx.h"

#if defined(ENABLE_STATUS_EFFECT_SHOWER)
#include "StatusEffectManager.h"
#include "PythonCharacterManager.h"

#include <unordered_set>

static const std::unordered_set<DWORD> s_kBadAffectTypes
{
	CInstanceBase::AFFECT_MOUNT_FALL,
	//CInstanceBase::AFFECT_ATT_SPEED_SLOW,
	//CInstanceBase::AFFECT_NO_RECOVERY,
	//CInstanceBase::AFFECT_ATT_GRADE_DOWN,
	//CInstanceBase::AFFECT_DEF_GRADE_DOWN,
	//CInstanceBase::AFFECT_REDUCE_CAST_SPEED,
	//CInstanceBase::AFFECT_CRITICAL_PCT_DOWN,
	CInstanceBase::AFFECT_CURSE_OF_ELEMENTAL,
	//CInstanceBase::AFFECT_GARRISON_DEBUFF,
	//CInstanceBase::AFFECT_SUNGMAHEE_TOWER_CURSE,
#if defined(ENABLE_DEFENSE_WAVE)
	CInstanceBase::AFFECT_DEFENSEWAVE_LASER,
#endif
	//CInstanceBase::AFFECT_OTHER_WORLD_YEOMWANG_CURSE,
	//CInstanceBase::AFFECT_SKILL_CRUSH_DAMAGE_SUNGMA_STR,
	//CInstanceBase::AFFECT_SKILL_POSION_DAMAGE_SUNGMA_MOVE,
	//CInstanceBase::AFFECT_WHITE_DRAGON_CAVE_CURSE,
	//CInstanceBase::AFFECT_FREEZING_DEBUFF,
	//CInstanceBase::AFFECT_POLYMORPH_DEBUFF,
	//CInstanceBase::AFFECT_GUILD_WHITE_DRAGON_ENHANCE_SCALES,
	//CInstanceBase::AFFECT_GUILD_WHITE_DRAGON_BREATH_DEBUFF,
	//CInstanceBase::AFFECT_GUILD_WHITE_DRAGON_RAGE_DEBUFF,
};
static const std::unordered_set<DWORD> s_kGoodAffectTypes = {};

static const std::unordered_set<DWORD> s_kBadAffectFlags
{
	CInstanceBase::AFFECT_SLOW,
	CInstanceBase::AFFECT_STUN,
	CInstanceBase::AFF_CONFUSION,
	CInstanceBase::AFFECT_BLEEDING,
	CInstanceBase::AFFECT_POISON,
	CInstanceBase::AFFECT_FIRE,
	//CInstanceBase::AFF_SHACKLE,
	CInstanceBase::AFF_PABEOP,
	CInstanceBase::AFF_PASWAE,
	CInstanceBase::AFF_ELECTRIC_SHOCK
};
static const std::unordered_set<DWORD> s_kGoodAffectFlags = {};

CStatusEffectManager::CStatusEffectManager()
	: m_poHandler(NULL)
{
}

CStatusEffectManager::~CStatusEffectManager()
{
}

void CStatusEffectManager::SetStatusEffectShowerHandler(PyObject* poHandler)
{
	m_poHandler = poHandler;
}

bool CStatusEffectManager::IsUsingAffectFlagBit(DWORD dwFlag) const
{
	return Contains(s_kBadAffectFlags, dwFlag) || Contains(s_kGoodAffectFlags, dwFlag);
}

bool CStatusEffectManager::RecvPacket(CNetworkStream& rkStream)
{
	TPacketGCStatusEffect kPacket;
	if (!rkStream.Recv(sizeof(TPacketGCStatusEffect), &kPacket))
	{
		TraceError("RecvStatusEffectPacket RecvError");
		return false;
	}

	switch (kPacket.bSubHeader)
	{
		case STATUS_EFFECT_SUBHEADER_GC_LIST:
		{
			if (!m_poHandler)
				return false;

			PyCallClassMemberFunc(m_poHandler, "ClearStatusEffects", Py_BuildValue("()"));

			UINT uiPacketSize = (kPacket.wSize - sizeof(TPacketGCStatusEffect));
			for (; uiPacketSize > 0; uiPacketSize -= sizeof(TPacketGCStatusEffectAdd))
			{
				TPacketGCStatusEffectAdd kSubPacket;
				if (!rkStream.Recv(sizeof(TPacketGCStatusEffectAdd), &kSubPacket))
					return false;

				bool bIsBuff = false;

				// STATUS_EFFECT_TYPE_AFFECT_TYPE
				bIsBuff = Contains(s_kGoodAffectTypes, kSubPacket.dwType);
				if (Contains(s_kBadAffectTypes, kSubPacket.dwType) || Contains(s_kGoodAffectTypes, kSubPacket.dwType))
				{
					__AddAffect(m_poHandler, STATUS_EFFECT_TYPE_AFFECT_TYPE, bIsBuff,
						kSubPacket.dwType, kSubPacket.wPointType, kSubPacket.lPointValue, kSubPacket.dwDuration, kSubPacket.dwFlag);
				}

				// STATUS_EFFECT_TYPE_AFFECT_FLAG
				bIsBuff = Contains(s_kGoodAffectFlags, kSubPacket.dwFlag);
				if (Contains(s_kBadAffectFlags, kSubPacket.dwFlag) || Contains(s_kGoodAffectFlags, kSubPacket.dwFlag))
				{
					__AddAffect(m_poHandler, STATUS_EFFECT_TYPE_AFFECT_FLAG, bIsBuff,
						kSubPacket.dwType, kSubPacket.wPointType, kSubPacket.lPointValue, kSubPacket.dwDuration, kSubPacket.dwFlag);
				}
			}

			PyCallClassMemberFunc(m_poHandler, "RefreshStatusEffects", Py_BuildValue("()"));
		}
		break;

#if defined(ENABLE_ELEMENT_ADD)
		case STATUS_EFFECT_SUBHEADER_GC_PC_ELEMENT_ENCHANT:
		{
			TPacketGCStatusEffectPCElementEnchant kSubPacket;
			if (!rkStream.Recv(sizeof(TPacketGCStatusEffectPCElementEnchant), &kSubPacket))
				return false;

			if (!m_poHandler)
				return false;

			PyObject* poDict = PyDict_New();
			if (!poDict)
				return Py_BuildException();

			for (BYTE bElement = 0; bElement < CPythonNonPlayer::MOB_ELEMENT_MAX_NUM; ++bElement)
			{
				PyObject* poKey = PyLong_FromUnsignedLong(bElement);
				PyObject* poValue = PyLong_FromLong(kSubPacket.lElement[bElement]);

				if (!poKey || !poValue || PyDict_SetItem(poDict, poKey, poValue) < 0)
				{
					Py_XDECREF(poKey);
					Py_XDECREF(poValue);
					Py_DECREF(poDict);
					return Py_BuildException();
				}

				Py_DECREF(poKey);
				Py_DECREF(poValue);
			}

			PyCallClassMemberFunc(m_poHandler, "SetElementEnchantPC", Py_BuildValue("(O)", poDict));
			PyCallClassMemberFunc(m_poHandler, "RefreshStatusEffects", Py_BuildValue("()"));
		}
		break;
#endif

		case STATUS_EFFECT_SUBHEADER_GC_ADD_AFFECT:
		{
			TPacketGCStatusEffectAdd kSubPacket;
			if (!rkStream.Recv(sizeof(kSubPacket), &kSubPacket))
				return false;

			if (!m_poHandler)
				return false;

			bool bIsBuff = false;

			// STATUS_EFFECT_TYPE_AFFECT_TYPE
			bIsBuff = Contains(s_kGoodAffectTypes, kSubPacket.dwType);
			if (Contains(s_kBadAffectTypes, kSubPacket.dwType) || Contains(s_kGoodAffectTypes, kSubPacket.dwType))
			{
				__AddAffect(m_poHandler, STATUS_EFFECT_TYPE_AFFECT_TYPE, bIsBuff,
					kSubPacket.dwType, kSubPacket.wPointType, kSubPacket.lPointValue, kSubPacket.dwDuration, kSubPacket.dwFlag);
			}

			// STATUS_EFFECT_TYPE_AFFECT_FLAG
			bIsBuff = Contains(s_kGoodAffectFlags, kSubPacket.dwFlag);
			if (Contains(s_kBadAffectFlags, kSubPacket.dwFlag) || Contains(s_kGoodAffectFlags, kSubPacket.dwFlag))
			{
				__AddAffect(m_poHandler, STATUS_EFFECT_TYPE_AFFECT_FLAG, bIsBuff,
					kSubPacket.dwType, kSubPacket.wPointType, kSubPacket.lPointValue, kSubPacket.dwDuration, kSubPacket.dwFlag);
			}

			PyCallClassMemberFunc(m_poHandler, "RefreshStatusEffects", Py_BuildValue("()"));
		}
		break;

		case STATUS_EFFECT_SUBHEADER_GC_REMOVE_AFFECT:
		{
			TPacketGCStatusEffectRemove kSubPacket;
			if (!rkStream.Recv(sizeof(TPacketGCStatusEffectRemove), &kSubPacket))
				return false;

			if (!m_poHandler)
				return false;

			DWORD dwKey = IsUsingAffectFlagBit(kSubPacket.dwFlag) ? kSubPacket.dwFlag : kSubPacket.dwType;
			bool bIsBuff = Contains(s_kGoodAffectTypes, kSubPacket.dwType) || Contains(s_kGoodAffectFlags, kSubPacket.dwFlag);

			PyCallClassMemberFunc(m_poHandler, "RemoveAffect", Py_BuildValue("(ib)", dwKey, bIsBuff));
			PyCallClassMemberFunc(m_poHandler, "RefreshStatusEffects", Py_BuildValue("()"));
		}
		break;

		case STATUS_EFFECT_SUBHEADER_GC_POISON_BLEED:
		{
			TPacketGCStatusEffectPoisonBleed kSubPacket;
			if (!rkStream.Recv(sizeof(TPacketGCStatusEffectPoisonBleed), &kSubPacket))
				return false;

			CPythonCharacterManager& rkChrMgr = CPythonCharacterManager::Instance();
			CInstanceBase* pkInstMain = CPythonCharacterManager::Instance().GetMainInstancePtr();
			CInstanceBase* pkInstTarget = CPythonCharacterManager::Instance().GetInstancePtr(kSubPacket.dwVID);

			if (!pkInstMain)
				return false;

			if (!pkInstTarget)
				return true;

			if (pkInstMain == pkInstTarget)
				return false;

			if (pkInstTarget->IsPC())
				return false;

			if (pkInstTarget->IsDead())
				return true;

			if (kSubPacket.bHasPoisoned)
				pkInstTarget->m_bHasPoisoned = true;
#if defined(ENABLE_WOLFMAN_CHARACTER)
			if (kSubPacket.bHasBled)
				pkInstTarget->m_bHasBleed = true;
#endif

			if (!m_poHandler)
				return false;

			PyCallClassMemberFunc(m_poHandler, "RefreshHasPoisonedAndHasBleed", Py_BuildValue("()"));
			PyCallClassMemberFunc(m_poHandler, "RefreshStatusEffects", Py_BuildValue("()"));
		}
		break;

		default:
			return false;
	}

	return true;
}

void CStatusEffectManager::RemoveAffect(DWORD dwKey)
{
	if (!m_poHandler)
		return;

	bool bIsBuff = Contains(s_kGoodAffectFlags, dwKey);
	if (!Contains(s_kBadAffectFlags, dwKey) && !Contains(s_kGoodAffectFlags, dwKey))
		return;

	PyCallClassMemberFunc(m_poHandler, "RemoveAffect", Py_BuildValue("(ib)", dwKey, bIsBuff));
	PyCallClassMemberFunc(m_poHandler, "RefreshStatusEffects", Py_BuildValue("()"));
}

void CStatusEffectManager::__AddAffect(PyObject* handler,
	int status_effect_type,
	bool is_buff,
	DWORD affect_type,
	POINT_TYPE point_type,
	POINT_VALUE point_value,
	DWORD duration,
	DWORD flag)
{
	if (!handler)
		return;

	PyCallClassMemberFunc(handler, "AddAffect", Py_BuildValue("(ibiiiii)",
		status_effect_type,
		is_buff,
		affect_type,
		point_type,
		point_value,
		duration,
		flag
	));
}

PyObject* statusEffectManagerSetStatusEffectShowerHandler(PyObject* poSelf, PyObject* poArgs)
{
	PyObject* poHandler;
	if (!PyTuple_GetObject(poArgs, 0, &poHandler))
		return Py_BuildException();

	CStatusEffectManager::Instance().SetStatusEffectShowerHandler(poHandler);
	return Py_BuildNone();
}

PyObject* statusEffectManagerIsUsingAffectFlagBit(PyObject* poSelf, PyObject* poArgs)
{
	int iKey;
	if (!PyTuple_GetInteger(poArgs, 0, &iKey))
		return Py_BuildException();

	return Py_BuildValue("b", CStatusEffectManager::Instance().IsUsingAffectFlagBit((DWORD)iKey));
}

void initStatusEffectManager()
{
	static PyMethodDef s_pyMethods[] =
	{
		{ "SetStatusEffectShowerHandler", statusEffectManagerSetStatusEffectShowerHandler, METH_VARARGS },
		{ "IsUsingAffectFlagBit", statusEffectManagerIsUsingAffectFlagBit, METH_VARARGS },
		{ NULL, NULL, NULL },
	};

	PyObject* poModule = Py_InitModule("statusEffectManager", s_pyMethods);

	PyModule_AddIntConstant(poModule, "STATUS_EFFECT_TYPE_AFFECT_TYPE", CStatusEffectManager::STATUS_EFFECT_TYPE_AFFECT_TYPE);
	PyModule_AddIntConstant(poModule, "STATUS_EFFECT_TYPE_AFFECT_FLAG", CStatusEffectManager::STATUS_EFFECT_TYPE_AFFECT_FLAG);
}
#endif
