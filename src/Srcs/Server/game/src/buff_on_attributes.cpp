#include "stdafx.h"

#include "../../common/tables.h"

#include "buff_on_attributes.h"
#include "item.h"
#include "char.h"

CBuffOnAttributes::CBuffOnAttributes(LPCHARACTER pOwner, POINT_TYPE wPointType, std::vector<POINT_TYPE>* vec_pBuffWearTargets)
	: m_pBuffOwner(pOwner), m_wPointType(wPointType), m_vec_pBuffWearTargets(vec_pBuffWearTargets)
{
	Initialize();
}

CBuffOnAttributes::~CBuffOnAttributes()
{
	Off();
}

void CBuffOnAttributes::Initialize()
{
	m_lBuffValue = 0;
	m_map_AdditionalAttrs.clear();
}

void CBuffOnAttributes::RemoveBuffFromItem(LPITEM pItem)
{
	if (m_lBuffValue == 0 || !pItem)
		return;

	if (pItem->GetCell() < INVENTORY_MAX_NUM)
		return;

	const TVecWearTargets::iterator it = std::find(m_vec_pBuffWearTargets->begin(), m_vec_pBuffWearTargets->end(), pItem->GetCell());
	if (it == m_vec_pBuffWearTargets->end())
		return;

	const BYTE bAttrCount = pItem->GetAttributeCount();
	for (BYTE bIndex = 0; bIndex < bAttrCount; ++bIndex)
	{
		const TPlayerItemAttribute& PlayerItemAttribute = pItem->GetAttribute(bIndex);
		TMapAttr::iterator itAttr = m_map_AdditionalAttrs.find(PlayerItemAttribute.wType);
		// m_map_AdditionalAttrs에서 해당 attribute type에 대한 값을 제거하고,
		// 변경된 값의 (m_llBuffValue)%만큼의 버프 효과 감소
		if (itAttr == m_map_AdditionalAttrs.end())
		{
			sys_err("Buff ERROR(type %u). This item(%u) attr_type(%u) was not in buff pool",
				m_wPointType, pItem->GetVnum(), PlayerItemAttribute.wType);
			return;
		}

		POINT_VALUE& lSumOfAttrValue = itAttr->second;

		const POINT_VALUE lOldValue = lSumOfAttrValue * m_lBuffValue / 100;
		const POINT_VALUE lNewValue = (lSumOfAttrValue - PlayerItemAttribute.lValue) * m_lBuffValue / 100;

		m_pBuffOwner->ApplyPoint(PlayerItemAttribute.wType, lNewValue - lOldValue);
		lSumOfAttrValue -= PlayerItemAttribute.lValue;
		if (lSumOfAttrValue <= 0)
			m_map_AdditionalAttrs.erase(itAttr);
	}
}

void CBuffOnAttributes::AddBuffFromItem(LPITEM pItem)
{
	if (m_lBuffValue == 0 || !pItem)
		return;

	if (pItem->GetCell() < INVENTORY_MAX_NUM)
		return;

	const TVecWearTargets::iterator it = std::find(m_vec_pBuffWearTargets->begin(), m_vec_pBuffWearTargets->end(), pItem->GetCell());
	if (m_vec_pBuffWearTargets->end() == it)
		return;

	const BYTE bAttrCount = pItem->GetAttributeCount();
	for (BYTE bIndex = 0; bIndex < bAttrCount; bIndex++)
	{
		const TPlayerItemAttribute& PlayerItemAttribute = pItem->GetAttribute(bIndex);
		TMapAttr::iterator itAttr = m_map_AdditionalAttrs.find(PlayerItemAttribute.wType);
		// m_map_AdditionalAttrs에서 해당 attribute type에 대한 값이 없다면 추가.
		// 추가된 값의 (m_llBuffValue)%만큼의 버프 효과 추가
		if (itAttr == m_map_AdditionalAttrs.end())
		{
			m_pBuffOwner->ApplyPoint(PlayerItemAttribute.wType, PlayerItemAttribute.lValue * m_lBuffValue / 100);
			m_map_AdditionalAttrs.emplace(PlayerItemAttribute.wType, PlayerItemAttribute.lValue);
		}
		// m_map_AdditionalAttrs 에서 해당 attribute type에 대한 값이 있다면, 그 값을 증가시키고,
		// 변경된 값의 (m_llBuffValue)%만큼의 버프 효과 추가
		else
		{
			POINT_VALUE& lSumOfAttrValue = itAttr->second;

			const POINT_VALUE lOldValue = lSumOfAttrValue * m_lBuffValue / 100;
			const POINT_VALUE lNewValue = (lSumOfAttrValue + PlayerItemAttribute.lValue) * m_lBuffValue / 100;

			m_pBuffOwner->ApplyPoint(PlayerItemAttribute.wType, lNewValue - lOldValue);
			lSumOfAttrValue += PlayerItemAttribute.lValue;
		}
	}
}

void CBuffOnAttributes::ChangeBuffValue(POINT_VALUE lNewValue)
{
	if (m_lBuffValue == 0)
		On(lNewValue);
	else if (lNewValue == 0)
		Off();
	else
	{
		// 기존에, m_map_AdditionalAttrs 의 값의 (m_bBuffValue)%만큼이 버프로 들어가 있었으므로,
		// (lNewValue)%만큼으로 값을 변경함.
		for (const TMapAttr::value_type& it : m_map_AdditionalAttrs)
		{
			const POINT_VALUE oldValue = it.second * m_lBuffValue / 100;
			const POINT_VALUE newValue = it.second * lNewValue / 100;

			//m_pBuffOwner->ApplyPoint(it.first, -it.second * m_lBuffValue / 100);
			m_pBuffOwner->ApplyPoint(it.first, newValue - oldValue);
		}

		m_lBuffValue = lNewValue;
	}
}

void CBuffOnAttributes::GiveAllAttributes()
{
	if (m_lBuffValue == 0)
		return;

	for (const TMapAttr::value_type& it : m_map_AdditionalAttrs)
	{
		const POINT_VALUE lApplyValue = it.second * m_lBuffValue / 100;
		m_pBuffOwner->ApplyPoint(it.first, lApplyValue);
	}
}

bool CBuffOnAttributes::On(POINT_VALUE lValue)
{
	if (m_lBuffValue != 0 || lValue == 0)
		return false;

	m_map_AdditionalAttrs.clear();

	for (std::size_t nPos = 0; nPos < m_vec_pBuffWearTargets->size(); nPos++)
	{
		LPITEM pItem = m_pBuffOwner->GetWear(m_vec_pBuffWearTargets->at(nPos));
		if (!pItem)
			continue;

		const BYTE bAttrCount = pItem->GetAttributeCount();
		for (BYTE bIndex = 0; bIndex < bAttrCount; bIndex++)
		{
			const TPlayerItemAttribute& PlayerItemAttribute = pItem->GetAttribute(bIndex);
			TMapAttr::iterator it = m_map_AdditionalAttrs.find(PlayerItemAttribute.wType);
			if (it != m_map_AdditionalAttrs.end())
				it->second += PlayerItemAttribute.lValue;
			else
				m_map_AdditionalAttrs.emplace(PlayerItemAttribute.wType, PlayerItemAttribute.lValue);
		}
	}

	for (const TMapAttr::value_type& it : m_map_AdditionalAttrs)
		m_pBuffOwner->ApplyPoint(it.first, it.second * lValue / 100);

	m_lBuffValue = lValue;

	return true;
}

void CBuffOnAttributes::Off()
{
	if (m_lBuffValue == 0)
		return;

	for (const TMapAttr::value_type& it : m_map_AdditionalAttrs)
		m_pBuffOwner->ApplyPoint(it.first, it.second * m_lBuffValue / 100);

	Initialize();
}
