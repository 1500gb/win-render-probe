/**
* Filename: select_reward_box.cpp
* Author: Owsap
**/

#include "stdafx.h"

#if defined(__SELECT_REWARD_BOX__)
#include "select_reward_box.h"
#include "text_file_loader.h"
#include "item_manager.h"
#include "utils.h"

namespace SelectRewardBox
{
	Manager::Manager()
	{
	}

	Manager::~Manager()
	{
	}

	bool Manager::Load(const char* pszFileName)
	{
		CTextFileLoader kTextFileLoader;
		if (!kTextFileLoader.Load(pszFileName, "\t"))
			return false;

		for (DWORD dwNodeIndex = 0; dwNodeIndex < kTextFileLoader.GetChildNodeCount(); ++dwNodeIndex)
		{
			if (!kTextFileLoader.SetChildNode(dwNodeIndex))
			{
				sys_err("(SelectBox) SetChildNode() was failed.");
				return false;
			}

			std::string strGroupName;
			if (!kTextFileLoader.GetCurrentNodeName(&strGroupName))
			{
				sys_err("(SelectBox) GetCurrentNodeName was failed.");
				return false;
			}

			DWORD dwSelectBoxVnum = 0;
			if (!kTextFileLoader.GetTokenDoubleWord("vnum", &dwSelectBoxVnum))
			{
				sys_err("(SelectBox) Get token (vnum) was failed. group name : %s", strGroupName.c_str());
				return false;
			}

			if (dwSelectBoxVnum == 0)
			{
				sys_err("(SelectBox) SelectBoxVnum has zero value. group name : %s", strGroupName.c_str());
				return false;
			}

			if (m_mapSelectRewardBoxInfo.find(dwSelectBoxVnum) != m_mapSelectRewardBoxInfo.end())
			{
				sys_err("(SelectBox) SelectBoxVnum has duplicated vnum value. group name : %s, selectBoxVnum : %u", strGroupName.c_str(), dwSelectBoxVnum);
				return false;
			}

			const TItemTable* pkSelectBoxItemData = ITEM_MANAGER::instance().GetTable(dwSelectBoxVnum);
			if (!pkSelectBoxItemData)
			{
				sys_err("(SelectBox) SelectBoxVnum has invalid value. group name : %s, selectBoxVnum : %u", strGroupName.c_str(), dwSelectBoxVnum);
				return false;
			}

			if (pkSelectBoxItemData->bType != ITEM_USE)
			{
				sys_err("(SelectBox) SelectBox type has invalid value. group name : %s, type : %u", strGroupName.c_str(), pkSelectBoxItemData->bType);
				return false;
			}

			if (pkSelectBoxItemData->bSubType != USE_SELECT_BOX)
			{
				sys_err("(SelectBox) SelectBox sub type has invalid value. group name : %s, subType : %u", strGroupName.c_str(), pkSelectBoxItemData->bSubType);
				return false;
			}

			BYTE bSlotSize = 0;
			if (!kTextFileLoader.GetTokenByte("slot_size", &bSlotSize))
			{
				sys_err("(SelectBox) Get Token (slot_size) was failed. group name : %s", strGroupName.c_str());
				return false;
			}

			if (bSlotSize == 0 || bSlotSize > 3)
			{
				sys_err("(SelectBox) Slot size has invalid value. group name : %s, selectBoxVnum : %u, slotSize : %u", strGroupName.c_str(), dwSelectBoxVnum, bSlotSize);
				return false;
			}

			if (!kTextFileLoader.SetChildNode("reward_item"))
			{
				sys_err("(RewardItem) SetChildNode was failed.");
				return false;
			}

			std::vector<TTokenVector>* pvecTokenVector = NULL;
			if (!kTextFileLoader.GetTokenVectorNew(&pvecTokenVector) || pvecTokenVector->empty())
			{
				sys_err("(RewardItem) Reward item was empty. group name : %s, selectBoxVnum : %u", strGroupName.c_str(), dwSelectBoxVnum);
				return false;
			}

			std::vector<TRewardItemInfo> vecRewardItems;
			std::unordered_set<DWORD> setRewardVnum;

			for (size_t i = 0; i < pvecTokenVector->size(); ++i)
			{
				const TTokenVector& rkTokenVector = pvecTokenVector->at(i);

				if (rkTokenVector.size() != 3)
				{
					sys_err("(RewardItem) Token size was not matched. tokenSize : %u", rkTokenVector.size());
					return false;
				}

				DWORD dwRewardVnum = atoi(rkTokenVector[0].c_str());
				if (dwRewardVnum == 0)
				{
					sys_err("(RewardItem) Item vnum has invalid value. group name : %s, itemVnum : %u", strGroupName.c_str(), dwRewardVnum);
					return false;
				}

				if (!setRewardVnum.insert(dwRewardVnum).second)
				{
					sys_err("(RewardItem) Item vnum has duplicated value. group name : %s, itemVnum : %u", strGroupName.c_str(), dwRewardVnum);
					return false;
				}

				const TItemTable* pkRewardItemData = ITEM_MANAGER::instance().GetTable(dwRewardVnum);
				if (!pkRewardItemData)
				{
					sys_err("(RewardItem) Item vnum has invalid value. group name : %s, itemVnum : %u", strGroupName.c_str(), dwRewardVnum);
					return false;
				}

				BYTE bItemCount = atoi(rkTokenVector[1].c_str());
				if (bItemCount == 0 || bItemCount > 200)
				{
					sys_err("(RewardItem) Item count has invalid value. group name : %s, itemVnum : %u, itemCount : %u", strGroupName.c_str(), dwRewardVnum, bItemCount);
					return false;
				}

				if (IS_SET(pkRewardItemData->dwAntiFlags, ITEM_FLAG_STACKABLE) && bItemCount > 1)
				{
					sys_err("(RewardItem) anti_stack item count has invalid value. group name : %s, itemVnum : %u, itemCount : %u", strGroupName.c_str(), dwRewardVnum, bItemCount);
					return false;
				}

				if (pkRewardItemData->bSize > bSlotSize)
				{
					sys_err("(RewardItem) Item size over then slot_size value. group name : %s, slot_size : %u, itemVnum : %u", strGroupName.c_str(), bSlotSize, dwRewardVnum);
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

	bool Manager::HasSelectBoxData(DWORD dwSelectBoxVnum) const
	{
		return (m_mapSelectRewardBoxInfo.find(dwSelectBoxVnum) != m_mapSelectRewardBoxInfo.end());
	}

	const TRewardItemInfo* Manager::GetRewardItemByIndex(DWORD dwSelectBoxVnum, DWORD dwIndex) const
	{
		TSelectRewardBoxMap::const_iterator it = m_mapSelectRewardBoxInfo.find(dwSelectBoxVnum);
		if (it == m_mapSelectRewardBoxInfo.end())
			return NULL;

		const std::vector<TRewardItemInfo>& rVec = it->second.vecRewardItems;
		if (dwIndex >= rVec.size())
			return NULL;

		return &rVec[dwIndex];
	}
};
#endif
