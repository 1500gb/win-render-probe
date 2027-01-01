/**
* Filename: PythonGuildBank.h
* Author: Owsap
**/

#pragma once

#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
class CPythonGuildBank : public CSingleton<CPythonGuildBank>
{
public:
	enum
	{
		GUILDBANK_SLOT_X_COUNT = 5,
		GUILDBANK_SLOT_Y_COUNT = 8,
		GUILDBANK_PAGE_SIZE = GUILDBANK_SLOT_X_COUNT * GUILDBANK_SLOT_Y_COUNT
	};

	typedef struct SBankInfo
	{
		char szName[CHARACTER_NAME_MAX_LEN + 1];
		char szItemName[CItemData::ITEM_NAME_MAX_LEN + 1];
		BYTE bItemInOut;
		BYTE bItemCount;
		BYTE bDataType;
	} TBankInfo;

public:
	CPythonGuildBank();
	~CPythonGuildBank();

	void OpenGuildBank(int iSize);

	void SetGuildBankOpen(bool bState);
	bool IsGuildBankOpen() const;

	void SetBankItemData(DWORD dwSlotIndex, const TItemData& rItemData);
	void DelBankItemData(DWORD dwSlotIndex);

	BOOL GetGuildBankItemDataPtr(DWORD dwSlotIndex, TItemData** ppItemData);
	BOOL GetSlotGuildBankItemID(DWORD dwSlotIndex, DWORD* pdwItemID);
	size_t GetGuildBankSize() const;

	void ClearBankInfo();
	void AddBankInfo(const TBankInfo& kBankInfo);

	BOOL GetGuildBankInfoDataPtr(DWORD dwIndex, TBankInfo** ppBankInfo);
	size_t GetGuildBankInfoSize() const;

private:
	typedef std::vector<TItemData> TGuildBankItemVector;
	TGuildBankItemVector m_vec_kGuildBankItem;
	bool m_bIsGuildBankOpen;

	typedef std::vector<TBankInfo> TGuildBankInfoVector;
	TGuildBankInfoVector m_vec_kGuildBankInfo;

	bool m_bIsOpenGuildBank;
};
#endif
