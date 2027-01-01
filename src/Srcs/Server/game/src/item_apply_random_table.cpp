/**
* Filename: item_apply_random_table.cpp
* Author: Owsap
* Description: Generate a random bonus path.
**/

#include "stdafx.h"

#if defined(__ITEM_APPLY_RANDOM__)
#include "group_text_parse_tree.h"
#include "item_apply_random_table.h"
#include "constants.h"

CApplyRandomTable::CApplyRandomTable() : m_pkLoader(NULL)
{
}

CApplyRandomTable::~CApplyRandomTable()
{
	if (m_pkLoader)
	{
		M2_DELETE(m_pkLoader);
		m_pkLoader = NULL;
	}
}

bool CApplyRandomTable::ReadApplyRandomTableFile(const char* c_pszFileName)
{
	if (m_pkLoader == NULL)
		m_pkLoader = M2_NEW CGroupTextParseTreeLoader;

	CGroupTextParseTreeLoader& rkLoader = *m_pkLoader;
	if (rkLoader.Load(c_pszFileName) == false)
		return false;

	if (!ReadApplyRandomMapper())
		return false;

	if (!ReadApplyRandomTypes())
		return false;

	if (!ReadApplyRandomValues())
		return false;

	return true;
}

bool CApplyRandomTable::ReadApplyRandomMapper()
{
	CGroupNode* pkGroupNode = m_pkLoader->GetGroup("apply_random_mapper");
	if (pkGroupNode == NULL)
	{
		sys_err("Group 'apply_random_mapper' not found.");
		return false;
	}

	const int c_iRowCount = pkGroupNode->GetRowCount();
	if (c_iRowCount <= 0)
	{
		sys_err("Group 'apply_random_mapper' is empty.");
		return false;
	}

	m_mapApplyRandomTypeToApplyGroupName.clear();

	for (int iRow = 1; iRow <= c_iRowCount; ++iRow)
	{
		std::stringstream ssRow;
		ssRow << iRow;

		const CGroupNode::CGroupNodeRow* pkRow = NULL;
		pkGroupNode->GetRow(ssRow.str(), &pkRow);
		if (pkRow == NULL)
		{
			sys_err("Group 'apply_random_mapper' is missing row %d.", iRow);
			return false;
		}

		std::string stApplyTypeGroupName;
		if (pkRow->GetValue("apply_type_group", stApplyTypeGroupName) == false)
		{
			sys_err("Group 'apply_random_mapper' is missing 'apply_type_group' column (row %d).", iRow);
			return false;
		}

		BYTE bApplyRandomValue = 0;
		if (pkRow->GetValue("apply_random_value", bApplyRandomValue) == false)
		{
			sys_err("Group 'apply_random_mapper' is missing 'apply_random_value' column (row %d).", iRow);
			return false;
		}

		if (m_mapApplyRandomTypeToApplyGroupName.find(bApplyRandomValue) != m_mapApplyRandomTypeToApplyGroupName.end())
			sys_err("Group 'apply_random_mapper' has duplicate 'apply_random_value' %u (row %d). Overwriting.", bApplyRandomValue, iRow);

		m_mapApplyRandomTypeToApplyGroupName[bApplyRandomValue] = stApplyTypeGroupName;
	}

	return true;
}

bool CApplyRandomTable::ReadApplyRandomTypes()
{
	CGroupNode* pkGroupNode = m_pkLoader->GetGroup("apply_random_types");
	if (pkGroupNode == NULL)
	{
		sys_err("Group 'apply_random_types' not found.");
		return false;
	}

	m_mapApplyRandomTypes.clear();

	TMapTypeToName::iterator it = m_mapApplyRandomTypeToApplyGroupName.begin();
	for (; it != m_mapApplyRandomTypeToApplyGroupName.end(); ++it)
	{
		const std::string& c_rstGroupName = it->second;

		if (m_mapApplyRandomTypes.find(c_rstGroupName) != m_mapApplyRandomTypes.end())
		{
			sys_log(0, "Group '%s' referenced multiple times, parsing once.", c_rstGroupName.c_str());
			continue;
		}

		CGroupNode* pkChild = pkGroupNode->GetChildNode(c_rstGroupName);
		if (pkChild == NULL)
		{
			sys_err("Group '%s' not found.", c_rstGroupName.c_str());
			return false;
		}

		const int c_iRowCount = pkChild->GetRowCount();
		if (c_iRowCount <= 0)
		{
			sys_err("Group '%s' is empty.", c_rstGroupName.c_str());
			return false;
		}

		TVecApplyRandom vecApplyRandom;
		vecApplyRandom.reserve((size_t)c_iRowCount);

		for (int iRow = 1; iRow <= c_iRowCount; ++iRow)
		{
			std::stringstream ssRow;
			ssRow << iRow;

			const CGroupNode::CGroupNodeRow* pkRow = NULL;
			pkChild->GetRow(ssRow.str(), &pkRow);
			if (pkRow == NULL)
			{
				sys_err("Group '%s' is missing row %d.", c_rstGroupName.c_str(), iRow);
				return false;
			}

			std::string stApplyTypeName;
			if (pkRow->GetValue("apply_type", stApplyTypeName) == false)
			{
				sys_err("Group '%s' is missing 'apply_type' column (row %d).", c_rstGroupName.c_str(), iRow);
				return false;
			}

			EApplyTypes ApplyType = (EApplyTypes)FN_get_apply_type(stApplyTypeName.c_str());
			if (!ApplyType)
			{
				sys_err("Group '%s' has invalid 'apply_type' '%s' column (row %d).", c_rstGroupName.c_str(), stApplyTypeName.c_str(), iRow);
				return false;
			}

			std::string stApplyValueGroupName;
			if (pkRow->GetValue("apply_value_group", stApplyValueGroupName) == false)
			{
				sys_err("Group '%s' is missing 'apply_value_group' column (row %d).", c_rstGroupName.c_str(), iRow);
				return false;
			}

			vecApplyRandom.push_back(TApplyRandom(ApplyType, stApplyValueGroupName));
		}

		m_mapApplyRandomTypes[c_rstGroupName] = vecApplyRandom;
	}

	return true;
}

bool CApplyRandomTable::ReadApplyRandomValues()
{
	CGroupNode* pkGroupNode = m_pkLoader->GetGroup("apply_random_values");
	if (pkGroupNode == NULL)
	{
		sys_err("Group 'apply_random_values' not found.");
		return false;
	}

	m_mapApplyRandomValues.clear();

	TMapApplyRandomTypes::const_iterator it = m_mapApplyRandomTypes.begin();
	for (; it != m_mapApplyRandomTypes.end(); ++it)
	{
		for (const TApplyRandom& c_rApplyRandom : it->second)
		{
			const std::string& c_rstGroupName = c_rApplyRandom.ApplyValueGroupName;

			if (m_mapApplyRandomValues.find(c_rstGroupName) != m_mapApplyRandomValues.end())
				continue;

			CGroupNode* pkChild = pkGroupNode->GetChildNode(c_rstGroupName);
			if (pkChild == NULL)
			{
				sys_err("Group '%s' not found.", c_rstGroupName.c_str());
				return false;
			}

			const int c_iRowCount = pkChild->GetRowCount();
			if (c_iRowCount <= 0)
			{
				sys_err("Group '%s' is empty.", c_rstGroupName.c_str());
				return false;
			}

			TValueTableVector vecTable;
			vecTable.reserve((size_t)c_iRowCount);

			for (int iRow = 1; iRow <= c_iRowCount; ++iRow)
			{
				std::stringstream ssRow;
				ssRow << iRow;

				const CGroupNode::CGroupNodeRow* c_pkRow = NULL;
				pkChild->GetRow(ssRow.str(), &c_pkRow);
				if (c_pkRow == NULL)
				{
					sys_err("Group '%s' is missing row %d.", c_rstGroupName.c_str(), iRow);
					return false;
				}

				if (c_pkRow->GetSize() < REFINE_LEVEL_COLUMN_COUNT)
				{
					sys_err("Group '%s' row %d has %d columns, expected at least %d.", c_rstGroupName.c_str(),
						iRow, c_pkRow->GetSize(), REFINE_LEVEL_COLUMN_COUNT);
					return false;
				}

				TValueRowVector vecRow(REFINE_LEVEL_COLUMN_COUNT, 0);
				for (int iCol = 0; iCol < REFINE_LEVEL_COLUMN_COUNT; ++iCol)
				{
					POINT_VALUE lValue = 0;
					if (c_pkRow->GetValue(iCol, lValue) == false)
					{
						sys_err("Group '%s' row %d column %d parse failed.", c_rstGroupName.c_str(), iRow, iCol);
						return false;
					}
					vecRow[iCol] = lValue;
				}

				vecTable.push_back(vecRow);
			}

			m_mapApplyRandomValues[c_rstGroupName] = vecTable;
		}
	}

	return true;
}

bool CApplyRandomTable::GetApplyRandom(BYTE bApplyRandom, BYTE bRefineLevel, TPlayerItemAttribute& rApply) const
{
	TMapTypeToName::const_iterator it = m_mapApplyRandomTypeToApplyGroupName.find(bApplyRandom);
	if (it == m_mapApplyRandomTypeToApplyGroupName.end())
		return false;

	TMapApplyRandomTypes::const_iterator it2 = m_mapApplyRandomTypes.find(it->second);
	if (it2 == m_mapApplyRandomTypes.end())
		return false;

	const TVecApplyRandom& rVecApplyRandom = it2->second;
	if (rVecApplyRandom.empty())
		return false;

	const TApplyRandom& c_rApplyRandom = rVecApplyRandom[number(0, (int)rVecApplyRandom.size() - 1)];

	rApply.wType = (POINT_TYPE)c_rApplyRandom.ApplyType;
	rApply.bPath = RNG_GetApplyRandomPath(c_rApplyRandom.ApplyValueGroupName);
	rApply.lValue = RNG_GetApplyRandomValue(c_rApplyRandom.ApplyValueGroupName, bRefineLevel, rApply.bPath);

	return true;
}

BYTE CApplyRandomTable::RNG_GetApplyRandomPath(const std::string& stGroupName) const
{
	TMapApplyRandomValues::const_iterator it = m_mapApplyRandomValues.find(stGroupName);
	if (it == m_mapApplyRandomValues.end())
		return 0;

	if (it->second.empty())
		return 0;

	return (BYTE)number(1, (int)it->second.size());
}

POINT_VALUE CApplyRandomTable::RNG_GetApplyRandomValue(const std::string& stGroupName, BYTE bRefineLevel, BYTE bPath) const
{
	TMapApplyRandomValues::const_iterator it = m_mapApplyRandomValues.find(stGroupName);
	if (it == m_mapApplyRandomValues.end())
		return 0;

	if (bPath == 0 || (size_t)bPath > it->second.size())
		return 0;

	BYTE bCol = (BYTE)MIN((int)bRefineLevel, (int)ITEM_REFINE_MAX_LEVEL);
	return it->second[(size_t)bPath - 1][bCol];
}

POINT_VALUE CApplyRandomTable::GetApplyRandomValue(BYTE bApplyRandom, POINT_TYPE wApplyType, BYTE bRefineLevel, BYTE bPath) const
{
	TMapTypeToName::const_iterator it = m_mapApplyRandomTypeToApplyGroupName.find(bApplyRandom);
	if (it == m_mapApplyRandomTypeToApplyGroupName.end())
		return 0;

	TMapApplyRandomTypes::const_iterator it2 = m_mapApplyRandomTypes.find(it->second);
	if (it2 == m_mapApplyRandomTypes.end())
		return 0;

	for (const TApplyRandom& rApplyRandom : it2->second)
	{
		if ((WORD)rApplyRandom.ApplyType != wApplyType)
			continue;

		TMapApplyRandomValues::const_iterator it3 = m_mapApplyRandomValues.find(rApplyRandom.ApplyValueGroupName);
		if (it3 == m_mapApplyRandomValues.end())
			return 0;

		if (bPath == 0 || (size_t)bPath > it3->second.size())
			return 0;

		BYTE bCol = (BYTE)MIN((int)bRefineLevel, (int)ITEM_REFINE_MAX_LEVEL);
		return it3->second[(size_t)bPath - 1][bCol];
	}

	return 0;
}
#endif
