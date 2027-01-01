/**
* Filename: select_reward_box.h
* Author: Owsap
**/

#pragma once

#if defined(__SELECT_REWARD_BOX__)
namespace SelectRewardBox
{
	enum
	{
		EXCEPTION_POSITION = -1,
		SUB_CMD_CLOSE_UI = 0,
		SUB_CMD_RECEIVE_REWARD_ITEM = 1,
		CLOSE_TIME_DELAY = 3,
	};

	typedef struct SRewardItemInfo
	{
		DWORD dwItemVnum;
		BYTE bItemCount;
	} TRewardItemInfo;

	typedef struct SSelectBoxInfo
	{
		BYTE bSlotSize;
		std::vector<TRewardItemInfo> vecRewardItems;
	} TSelectBoxInfo;

	typedef std::unordered_map<DWORD, TSelectBoxInfo> TSelectRewardBoxMap;

	class Manager : public singleton<Manager>
	{
	public:
		Manager();
		virtual ~Manager();

		bool Load(const char* pszFileName);

		bool HasSelectBoxData(DWORD dwSelectBoxVnum) const;
		const TRewardItemInfo* GetRewardItemByIndex(DWORD dwSelectBoxVnum, DWORD dwIndex) const;

	private:
		TSelectRewardBoxMap m_mapSelectRewardBoxInfo;
	};
};
#endif
