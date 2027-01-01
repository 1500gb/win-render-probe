/**
* Filename: item_apply_random_table.h
* Author: Owsap
* Description: Generate a random bonus path.
**/

#if !defined(__INC_ITEM_APPLY_RANDOM_H__) && defined(__ITEM_APPLY_RANDOM__)
#define __INC_ITEM_APPLY_RANDOM_H__

#include "../common/tables.h"

typedef struct SApplyRandom
{
	SApplyRandom(EApplyTypes _ApplyType, std::string _ApplyValueGroupName)
		: ApplyType(_ApplyType)
		, ApplyValueGroupName(_ApplyValueGroupName)
	{
	}

	EApplyTypes ApplyType;
	std::string ApplyValueGroupName;
} TApplyRandom;

class CGroupNode;
class CGroupTextParseTreeLoader;

class CApplyRandomTable
{
	enum : int
	{
		REFINE_LEVEL_COLUMN_COUNT = ITEM_REFINE_MAX_LEVEL + 1,
	};

public:
	enum : int
	{
		GET_PREVIOUS = -1,
		GET_CURRENT = 0,
		GET_NEXT = 1,
	};

public:
	CApplyRandomTable();
	virtual ~CApplyRandomTable();

	bool ReadApplyRandomTableFile(const char* c_pszFileName);
	bool GetApplyRandom(BYTE bApplyRandom, BYTE bRefineLevel, TPlayerItemAttribute& rApply) const;
	POINT_VALUE GetApplyRandomValue(BYTE bApplyRandom, POINT_TYPE wApplyType, BYTE bRefineLevel, BYTE bPath) const;

private:
	bool ReadApplyRandomMapper();
	bool ReadApplyRandomTypes();
	bool ReadApplyRandomValues();

	BYTE RNG_GetApplyRandomPath(const std::string& stGroupName) const;
	POINT_VALUE RNG_GetApplyRandomValue(const std::string& stGroupName, BYTE bRefineLevel, BYTE bPath) const;

private:
	CGroupTextParseTreeLoader* m_pkLoader;

	// apply_random_mapper
	typedef std::map<BYTE, std::string> TMapTypeToName;
	TMapTypeToName m_mapApplyRandomTypeToApplyGroupName;

	// apply_random_types
	typedef std::vector<TApplyRandom> TVecApplyRandom;
	typedef std::unordered_map<std::string, TVecApplyRandom> TMapApplyRandomTypes;
	TMapApplyRandomTypes m_mapApplyRandomTypes;

	// apply_random_values
	typedef std::vector<POINT_VALUE> TValueRowVector; // columns: refine levels [0 .. REFINE_LEVEL_COLUMN_COUNT]
	typedef std::vector<TValueRowVector> TValueTableVector; // rows: "path" rows (1..N)
	typedef std::unordered_map<std::string, TValueTableVector> TMapApplyRandomValues;
	TMapApplyRandomValues m_mapApplyRandomValues;
};
#endif
