/**
* Filename: SelectRewardBox.cpp
* Author: Owsap
**/

#include "StdAfx.h"

#if defined(ENABLE_SELECT_REWARD_BOX)
#include "PythonApplication.h"

namespace SelectRewardBox
{
	Manager::Manager()
		: m_poHandler(NULL)
		, m_iUsingSelectBoxInvenPos(EXCEPTION_POSITION)
		, m_bShowOnlyUsableMode(false)
		, m_tLastClosedTime(0)
	{
	}

	Manager::~Manager()
	{
	}

	bool Manager::Load(const char* pszFileName)
	{
		if (!m_mapSelectRewardBoxInfo.empty())
			return true;

		CTextFileLoader kTextFileLoader;
		if (!kTextFileLoader.Load(pszFileName, "\t"))
			return false;

		for (DWORD dwNodeIndex = 0; dwNodeIndex < kTextFileLoader.GetChildNodeCount(); ++dwNodeIndex)
		{
			if (!kTextFileLoader.SetChildNode(dwNodeIndex))
			{
				TraceError("(SelectBox) SetChildNode() was failed.");
				return false;
			}

			std::string strGroupName;
			if (!kTextFileLoader.GetCurrentNodeName(&strGroupName))
			{
				TraceError("(SelectBox) GetCurrentNodeName was failed.");
				return false;
			}

			DWORD dwSelectBoxVnum = 0;
			if (!kTextFileLoader.GetTokenDoubleWord("vnum", &dwSelectBoxVnum))
			{
				TraceError("(SelectBox) Get token (vnum) was failed. group name : %s", strGroupName.c_str());
				return false;
			}

			if (dwSelectBoxVnum == 0)
			{
				TraceError("(SelectBox) SelectBoxVnum has zero value. group name : %s", strGroupName.c_str());
				return false;
			}

			if (m_mapSelectRewardBoxInfo.find(dwSelectBoxVnum) != m_mapSelectRewardBoxInfo.end())
			{
				TraceError("(SelectBox) SelectBoxVnum has duplicated vnum value. group name : %s, selectBoxVnum : %u", strGroupName.c_str(), dwSelectBoxVnum);
				return false;
			}

			CItemData* pkSelectBoxItemData = NULL;
			if (!CItemManager::Instance().GetItemDataPointer(dwSelectBoxVnum, &pkSelectBoxItemData))
			{
				TraceError("(SelectBox) SelectBoxVnum has invalid value. group name : %s, selectBoxVnum : %u", strGroupName.c_str(), dwSelectBoxVnum);
				return false;
			}

			if (pkSelectBoxItemData->GetType() != CItemData::ITEM_TYPE_USE)
			{
				TraceError("(SelectBox) SelectBox type has invalid value. group name : %s, type : %u", strGroupName.c_str(), pkSelectBoxItemData->GetType());
				return false;
			}

			if (pkSelectBoxItemData->GetSubType() != CItemData::USE_SELECT_BOX)
			{
				TraceError("(SelectBox) SelectBox sub type has invalid value. group name : %s, subType : %u", strGroupName.c_str(), pkSelectBoxItemData->GetSubType());
				return false;
			}

			BYTE bSlotSize = 0;
			if (!kTextFileLoader.GetTokenByte("slot_size", &bSlotSize))
			{
				TraceError("(SelectBox) Get Token (slot_size) was failed. group name : %s", strGroupName.c_str());
				return false;
			}

			if (bSlotSize == 0 || bSlotSize > 3)
			{
				TraceError("(SelectBox) Slot size has invalid value. group name : %s, selectBoxVnum : %u, slotSize : %u", strGroupName.c_str(), dwSelectBoxVnum, bSlotSize);
				return false;
			}

			if (!kTextFileLoader.SetChildNode("reward_item"))
			{
				TraceError("(RewardItem) SetChildNode was failed.");
				return false;
			}

			std::vector<CTokenVector>* pvecTokenVector = NULL;
			if (!kTextFileLoader.GetTokenVectorNew(&pvecTokenVector) || pvecTokenVector->empty())
			{
				TraceError("(RewardItem) Reward item was empty. group name : %s, selectBoxVnum : %u", strGroupName.c_str(), dwSelectBoxVnum);
				return false;
			}

			std::vector<TRewardItemInfo> vecRewardItems;
			std::unordered_set<DWORD> setRewardVnum;

			for (size_t i = 0; i < pvecTokenVector->size(); ++i)
			{
				const CTokenVector& rkTokenVector = pvecTokenVector->at(i);

				if (rkTokenVector.size() != 3)
				{
					TraceError("(RewardItem) Token size was not matched. tokenSize : %u", rkTokenVector.size());
					return false;
				}

				DWORD dwRewardVnum = atoi(rkTokenVector[0].c_str());
				if (dwRewardVnum == 0)
				{
					TraceError("(RewardItem) Item vnum has invalid value. group name : %s, itemVnum : %u", strGroupName.c_str(), dwRewardVnum);
					return false;
				}

				if (!setRewardVnum.insert(dwRewardVnum).second)
				{
					TraceError("(RewardItem) Item vnum has duplicated value. group name : %s, itemVnum : %u", strGroupName.c_str(), dwRewardVnum);
					return false;
				}

				CItemData* pkRewardItemData = nullptr;
				if (!CItemManager::Instance().GetItemDataPointer(dwRewardVnum, &pkRewardItemData))
				{
					TraceError("(RewardItem) Item vnum has invalid value. group name : %s, itemVnum : %u", strGroupName.c_str(), dwRewardVnum);
					return false;
				}

				BYTE bItemCount = atoi(rkTokenVector[1].c_str());
				if (bItemCount == 0 || bItemCount > 200)
				{
					TraceError("(RewardItem) Item count has invalid value. group name : %s, itemVnum : %u, itemCount : %u", strGroupName.c_str(), dwRewardVnum, bItemCount);
					return false;
				}

				if (!pkRewardItemData->IsFlag(CItemData::ITEM_FLAG_STACKABLE) && bItemCount > 1)
				{
					TraceError("(RewardItem) anti_stack item count has invalid value. group name : %s, itemVnum : %u, itemCount : %u", strGroupName.c_str(), dwRewardVnum, bItemCount);
					return false;
				}

				if (pkRewardItemData->GetSize() > bSlotSize)
				{
					TraceError("(RewardItem) Item size over then slot_size value. group name : %s, slot_size : %u, itemVnum : %u", strGroupName.c_str(), bSlotSize, dwRewardVnum);
					return false;
				}

				vecRewardItems.push_back({ dwRewardVnum, bItemCount });
			}

			SSelectBoxInfo SelectBoxInfo;
			SelectBoxInfo.bSlotSize = bSlotSize;
			SelectBoxInfo.vecRewardItems = vecRewardItems;

			m_mapSelectRewardBoxInfo.emplace(dwSelectBoxVnum, std::move(SelectBoxInfo));

			kTextFileLoader.SetTop();
		}

		return true;
	}

	void Manager::SetHandler(PyObject* poHandler)
	{
		m_poHandler = poHandler;
	}

	void Manager::ClearHandler()
	{
		m_poHandler = NULL;
	}

	BYTE Manager::GetSlotSizeByItem(DWORD dwSelectBoxVnum) const
	{
		TSelectRewardBoxMap::const_iterator it = m_mapSelectRewardBoxInfo.find(dwSelectBoxVnum);
		if (it == m_mapSelectRewardBoxInfo.end())
			return 0;

		return it->second.bSlotSize;
	}

	const std::vector<TRewardItemInfo>* Manager::GetRewardItems(DWORD dwSelectBoxVnum) const
	{
		TSelectRewardBoxMap::const_iterator it = m_mapSelectRewardBoxInfo.find(dwSelectBoxVnum);
		if (it == m_mapSelectRewardBoxInfo.end())
			return NULL;

		return &it->second.vecRewardItems;
	}

#if defined(ENABLE_678TH_SKILL)
	static bool IsWardSkill(int iSkillVnum)
	{
		switch (iSkillVnum)
		{
			case 221: // Sword Spin Ward
			case 222: // Ambush Ward
			case 223: // Finger Strike Ward
			case 224: // Shooting Dragon Ward
			case 225: // Spirit Strike Ward
			case 226: // Fire Arrow Ward
			case 227: // Dark Strike Ward
			case 228: // Summon Lightning Ward
#if defined(ENABLE_WOLFMAN_CHARACTER)
			case 229: // Wolf's Breath Ward
#endif
				return true;
			default:
				return false;
		}
	}

	static bool IsBoostSkill(BYTE bJob, int iSkillVnum)
	{
		switch (bJob)
		{
			case NRaceData::JOB_WARRIOR:
				return iSkillVnum == 236 || iSkillVnum == 240; // Sword Spin Boost || Spirit Strike Boost
			case NRaceData::JOB_ASSASSIN:
				return iSkillVnum == 237 || iSkillVnum == 241; // Ambush Boost || Fire Arrow Boost
			case NRaceData::JOB_SURA:
				return iSkillVnum == 238 || iSkillVnum == 242; // Finger Strike Boost || Dark Strike Boost
			case NRaceData::JOB_SHAMAN:
				return iSkillVnum == 239 || iSkillVnum == 243; // Shooting Dragon Boost || Summon Lightning Boost
#if defined(ENABLE_WOLFMAN_CHARACTER)
			case NRaceData::JOB_WOLFMAN:
				return iSkillVnum == 244; // Wolf's Breath Boost
#endif
			default:
				return false;
		}
	}
#endif

	bool Manager::IsPlayerUsableItem(DWORD dwItemVnum) const
	{
		if (!dwItemVnum)
			return false;

		CItemData* pkItemData = NULL;
		if (!CItemManager::Instance().GetItemDataPointer(dwItemVnum, &pkItemData))
			return false;

		const DWORD dwAntiFlags = pkItemData->GetAntiFlags();

		BYTE bRace = CPythonPlayer::Instance().GetRace();

		BYTE bSex = (BYTE)RaceToSex(bRace);
		if (bSex)
		{
			if (bSex != 1)
				return false;

			if ((dwAntiFlags & CItemData::ITEM_ANTIFLAG_FEMALE) != 0)
				return false;
		}
		else if ((dwAntiFlags & CItemData::ITEM_ANTIFLAG_MALE) != 0)
		{
			return false;
		}

		BYTE bJob = (BYTE)RaceToJob(bRace);
		switch (bJob)
		{
			case NRaceData::JOB_WARRIOR:
				if (dwAntiFlags & CItemData::ITEM_ANTIFLAG_WARRIOR)
					return false;
				break;

			case NRaceData::JOB_ASSASSIN:
				if (dwAntiFlags & CItemData::ITEM_ANTIFLAG_ASSASSIN)
					return false;
				break;

			case NRaceData::JOB_SURA:
				if (dwAntiFlags & CItemData::ITEM_ANTIFLAG_SURA)
					return false;
				break;

			case NRaceData::JOB_SHAMAN:
				if (dwAntiFlags & CItemData::ITEM_ANTIFLAG_SHAMAN)
					return false;
				break;

#if defined(ENABLE_WOLFMAN_CHARACTER)
			case NRaceData::JOB_WOLFMAN:
				if (dwAntiFlags & CItemData::ITEM_ANTIFLAG_WOLFMAN)
					return false;
				break;
#endif

			default:
				return false;
		}

		if (pkItemData->GetType() != CItemData::ITEM_TYPE_SKILLBOOK)
			return true;

		if (pkItemData->GetSubType())
			return true;

		const CItemData::TItemTable* pItemTable = pkItemData->GetTable();
		if (!pItemTable)
			return false;

		if (pItemTable->dwVnum == 50300)
			return true;

		const DWORD dwSkillVnum = pkItemData->GetValue(0);
		if (!dwSkillVnum)
			return false;

		CPythonSkill::TSkillData* pSkillData = NULL;
		if (!CPythonSkill::Instance().GetSkillData(dwSkillVnum, &pSkillData))
			return false;

		if (!pSkillData)
			return false;

		if (pSkillData->byJobType - 1 < NRaceData::JOB_MAX_NUM && pSkillData->byJobType - 1 != bJob)
			return false;

#if defined(ENABLE_678TH_SKILL)
		DWORD dwSkillSlotIndex;
		if (CPythonPlayer::Instance().FindSkillSlotIndexBySkillIndex(pSkillData->dwSkillIndex, &dwSkillSlotIndex))
		{
			if (dwSkillSlotIndex - 1 == 7)
			{
				if (bJob != NRaceData::JOB_WOLFMAN)
					return false;
			}
			else if (dwSkillSlotIndex - 1 == 6)
			{
				if (IsWardSkill(dwSkillVnum))
					return true;

				if (!IsBoostSkill(bJob, dwSkillVnum))
					return false;
			}
		}
#endif

		const BYTE bMainSkillGroup = (BYTE)CPythonNetworkStream::Instance().GetMainActorSkillGroup();
		if (!bMainSkillGroup)
			return true;

		const BYTE bItemSkillGroup = pkItemData->GetValue(3);
		return !bItemSkillGroup || bItemSkillGroup == bMainSkillGroup;
	}

	void Manager::SetUsingSelectBoxInvenPos(int iInvenPos)
	{
		m_iUsingSelectBoxInvenPos = iInvenPos;
	}

	int Manager::GetUsingSelectBoxInvenPos() const
	{
		return m_iUsingSelectBoxInvenPos;
	}

	bool Manager::IsUsingSelectBox() const
	{
		return m_iUsingSelectBoxInvenPos != EXCEPTION_POSITION;
	}

	void Manager::SetShowOnlyUsableMode(bool bUsableMode)
	{
		m_bShowOnlyUsableMode = bUsableMode;
	}

	bool Manager::IsShowOnlyUsableMode() const
	{
		return m_bShowOnlyUsableMode;
	}

	void Manager::SetBoxLastClosedTime()
	{
		m_tLastClosedTime = CPythonApplication::Instance().GetServerTimeStamp();
	}

	bool Manager::IsPassedLastClosedTimeDelay() const
	{
		return CPythonApplication::Instance().GetServerTimeStamp() - m_tLastClosedTime >= CLOSE_TIME_DELAY;
	}
};

PyObject* selectRewardBoxSetHandler(PyObject* poSelf, PyObject* poArgs)
{
	PyObject* poHandler;
	if (!PyTuple_GetObject(poArgs, 0, &poHandler))
		return Py_BuildException();

	SelectRewardBox::Manager::Instance().SetHandler(poHandler);
	return Py_BuildNone();
}

PyObject* selectRewardBoxClearHandler(PyObject* poSelf, PyObject* poArgs)
{
	SelectRewardBox::Manager::Instance().ClearHandler();
	return Py_BuildNone();
}

PyObject* selectRewardBoxGetSlotSizeByItem(PyObject* poSelf, PyObject* poArgs)
{
	DWORD dwSelectBoxVnum;
	if (!PyTuple_GetUnsignedLong(poArgs, 0, &dwSelectBoxVnum))
		return Py_BuildException();

	return Py_BuildValue("i", SelectRewardBox::Manager::Instance().GetSlotSizeByItem(dwSelectBoxVnum));
}

PyObject* selectRewardBoxGetRewardItemInfo(PyObject* poSelf, PyObject* poArgs)
{
	DWORD dwSelectBoxVnum;
	if (!PyTuple_GetUnsignedLong(poArgs, 0, &dwSelectBoxVnum))
		return Py_BuildException();

	const std::vector<SelectRewardBox::TRewardItemInfo>* pvevRewardItemInfo =
		SelectRewardBox::Manager::Instance().GetRewardItems(dwSelectBoxVnum);

	if (!pvevRewardItemInfo || pvevRewardItemInfo->empty())
		return Py_BuildException();

	PyObject* pyList = PyTuple_New(pvevRewardItemInfo->size());

	for (size_t i = 0; i < pvevRewardItemInfo->size(); ++i)
	{
		const SelectRewardBox::TRewardItemInfo& rRewardItemInfo = (*pvevRewardItemInfo)[i];

		PyObject* pyTuple = PyTuple_New(2);
		PyTuple_SetItem(pyTuple, 0, PyLong_FromLong(rRewardItemInfo.dwItemVnum));
		PyTuple_SetItem(pyTuple, 1, PyLong_FromLong(rRewardItemInfo.bItemCount));

		PyTuple_SetItem(pyList, i, pyTuple);
	}

	return pyList;
}

PyObject* selectRewardBoxIsPlayerUsableItem(PyObject* poSelf, PyObject* poArgs)
{
	DWORD dwItemVnum;
	if (!PyTuple_GetUnsignedLong(poArgs, 0, &dwItemVnum))
		return Py_BuildException();

	return Py_BuildValue("b", SelectRewardBox::Manager::Instance().IsPlayerUsableItem(dwItemVnum));
}

PyObject* selectRewardBoxGetUsableRewardItemInfo(PyObject* poSelf, PyObject* poArgs)
{
	DWORD dwSelectBoxVnum;
	if (!PyTuple_GetUnsignedLong(poArgs, 0, &dwSelectBoxVnum))
		return Py_BuildException();

	const std::vector<SelectRewardBox::TRewardItemInfo>* pvevRewardItemInfo =
		SelectRewardBox::Manager::Instance().GetRewardItems(dwSelectBoxVnum);

	if (!pvevRewardItemInfo || pvevRewardItemInfo->empty())
		return Py_BuildException();

	std::vector<const SelectRewardBox::TRewardItemInfo*> vecUsableItems;
	vecUsableItems.reserve(pvevRewardItemInfo->size());

	for (const SelectRewardBox::TRewardItemInfo& rRewardItemInfo : *pvevRewardItemInfo)
	{
		if (SelectRewardBox::Manager::Instance().IsPlayerUsableItem(rRewardItemInfo.dwItemVnum))
			vecUsableItems.push_back(&rRewardItemInfo);
	}

	if (vecUsableItems.empty())
		return Py_BuildException();

	PyObject* pyList = PyTuple_New(vecUsableItems.size());

	for (size_t i = 0; i < vecUsableItems.size(); ++i)
	{
		const SelectRewardBox::TRewardItemInfo* pRewardItemInfo = vecUsableItems[i];

		PyObject* pyTuple = PyTuple_New(2);
		PyTuple_SetItem(pyTuple, 0, PyLong_FromLong(pRewardItemInfo->dwItemVnum));
		PyTuple_SetItem(pyTuple, 1, PyLong_FromLong(pRewardItemInfo->bItemCount));

		PyTuple_SetItem(pyList, i, pyTuple);
	}

	return pyList;
}

PyObject* selectRewardBoxSetUsingSelectBoxInvenPos(PyObject* poSelf, PyObject* poArgs)
{
	int iInvenPos = SelectRewardBox::EXCEPTION_POSITION;
	if (!PyTuple_GetInteger(poArgs, 0, &iInvenPos))
		return Py_BuildException();

	SelectRewardBox::Manager::Instance().SetUsingSelectBoxInvenPos(iInvenPos);
	return Py_BuildNone();
}

PyObject* selectRewardBoxGetUsingSelectBoxInvenPos(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("i", SelectRewardBox::Manager::Instance().GetUsingSelectBoxInvenPos());
}

PyObject* selectRewardBoxIsUsingSelectBox(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("b", SelectRewardBox::Manager::Instance().IsUsingSelectBox());
}

PyObject* selectRewardBoxSetShowOnlyUsableMode(PyObject* poSelf, PyObject* poArgs)
{
	bool bUsableMode;
	if (!PyTuple_GetBoolean(poArgs, 0, &bUsableMode))
		return Py_BuildException();

	SelectRewardBox::Manager::Instance().SetShowOnlyUsableMode(bUsableMode);
	return Py_BuildNone();
}

PyObject* selectRewardBoxIsShowOnlyUsableMode(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("b", SelectRewardBox::Manager::Instance().IsShowOnlyUsableMode());
}

PyObject* selectRewardBoxSetBoxLastClosedTime(PyObject* poSelf, PyObject* poArgs)
{
	SelectRewardBox::Manager::Instance().SetBoxLastClosedTime();
	return Py_BuildNone();
}

PyObject* selectRewardBoxIsPassedLastClosedTimeDelay(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("b", SelectRewardBox::Manager::Instance().IsPassedLastClosedTimeDelay());
}

void initSelectRewardBox()
{
	static PyMethodDef s_pyMethods[] =
	{
		{ "SetHandler", selectRewardBoxSetHandler, METH_VARARGS },
		{ "ClearHandler", selectRewardBoxClearHandler, METH_VARARGS },

		{ "GetSlotSizeByItem", selectRewardBoxGetSlotSizeByItem, METH_VARARGS },
		{ "GetRewardItemInfo", selectRewardBoxGetRewardItemInfo, METH_VARARGS },

		{ "IsPlayerUsableItem", selectRewardBoxIsPlayerUsableItem, METH_VARARGS },
		{ "GetUsableRewardItemInfo", selectRewardBoxGetUsableRewardItemInfo, METH_VARARGS },

		{ "SetUsingSelectBoxInvenPos", selectRewardBoxSetUsingSelectBoxInvenPos, METH_VARARGS },
		{ "GetUsingSelectBoxInvenPos", selectRewardBoxGetUsingSelectBoxInvenPos, METH_VARARGS },

		{ "IsUsingSelectBox", selectRewardBoxIsUsingSelectBox, METH_VARARGS },

		{ "SetShowOnlyUsableMode", selectRewardBoxSetShowOnlyUsableMode, METH_VARARGS },
		{ "IsShowOnlyUsableMode", selectRewardBoxIsShowOnlyUsableMode, METH_VARARGS },

		{ "SetBoxLastClosedTime", selectRewardBoxSetBoxLastClosedTime, METH_VARARGS },
		{ "IsPassedLastClosedTimeDelay", selectRewardBoxIsPassedLastClosedTimeDelay, METH_VARARGS },

		{ NULL, NULL, NULL },
	};

	PyObject* poModule = Py_InitModule("selectRewardBox", s_pyMethods);

	PyModule_AddIntConstant(poModule, "EXCEPTION_POSITION", SelectRewardBox::EXCEPTION_POSITION);
	PyModule_AddIntConstant(poModule, "SUB_CMD_CLOSE_UI", SelectRewardBox::SUB_CMD_CLOSE_UI);
	PyModule_AddIntConstant(poModule, "SUB_CMD_RECEIVE_REWARD_ITEM", SelectRewardBox::SUB_CMD_RECEIVE_REWARD_ITEM);
}
#endif
