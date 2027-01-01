/**
* Filename: SelectRewardBox.h
* Author: Owsap
**/

#pragma once

#if defined(ENABLE_SELECT_REWARD_BOX)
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

		bool Load(const char* c_pszFileName);

		void SetHandler(PyObject* poHandler);
		void ClearHandler();

		BYTE GetSlotSizeByItem(DWORD dwSelectBoxVnum) const;
		const std::vector<TRewardItemInfo>* GetRewardItems(DWORD dwSelectBoxVnum) const;
		bool IsPlayerUsableItem(DWORD dwItemVnum) const;

		void SetUsingSelectBoxInvenPos(int iInvenPos);
		int GetUsingSelectBoxInvenPos() const;

		bool IsUsingSelectBox() const;

		void SetShowOnlyUsableMode(bool bUsableMode);
		bool IsShowOnlyUsableMode() const;

		void SetBoxLastClosedTime();
		bool IsPassedLastClosedTimeDelay() const;

	private:
		TSelectRewardBoxMap m_mapSelectRewardBoxInfo;
		int m_iUsingSelectBoxInvenPos;
		bool m_bShowOnlyUsableMode;
		time_t m_tLastClosedTime;

	protected:
		PyObject* m_poHandler;
	};
};
#endif
