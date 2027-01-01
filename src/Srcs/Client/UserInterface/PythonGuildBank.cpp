/**
* Filename: PythonGuildBank.cpp
* Author: Owsap
**/

#include "StdAfx.h"

#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
#include "PythonGuild.h"
#include "PythonGuildBank.h"

CPythonGuildBank::CPythonGuildBank()
{
	m_vec_kGuildBankItem.clear();
	m_vec_kGuildBankInfo.clear();
	m_bIsOpenGuildBank = false;
}

CPythonGuildBank::~CPythonGuildBank()
{
	m_vec_kGuildBankItem.clear();
	m_vec_kGuildBankInfo.clear();
	m_bIsOpenGuildBank = false;
}

void CPythonGuildBank::OpenGuildBank(int iSize)
{
	m_vec_kGuildBankItem.resize(GUILDBANK_SLOT_X_COUNT * iSize);
	for (size_t i = 0; i < m_vec_kGuildBankItem.size(); ++i)
	{
		TItemData& rInstance = m_vec_kGuildBankItem[i];
		ZeroMemory(&rInstance, sizeof(rInstance));
	}

	m_bIsOpenGuildBank = true;
}

void CPythonGuildBank::SetGuildBankOpen(bool bState)
{
	m_bIsOpenGuildBank = bState;
}

bool CPythonGuildBank::IsGuildBankOpen() const
{
	return m_bIsOpenGuildBank;
}

void CPythonGuildBank::SetBankItemData(DWORD dwSlotIndex, const TItemData& rItemData)
{
	if (dwSlotIndex >= m_vec_kGuildBankItem.size())
	{
		TraceError("CPythonGuildBank::SetBankItemData(dwSlotIndex=%d) - Strange slot index", dwSlotIndex);
		return;
	}

	m_vec_kGuildBankItem[dwSlotIndex] = rItemData;
}

void CPythonGuildBank::DelBankItemData(DWORD dwSlotIndex)
{
	if (dwSlotIndex >= m_vec_kGuildBankItem.size())
	{
		TraceError("CPythonGuildBank::DelBankItemData(dwSlotIndex=%d) - Strange slot index", dwSlotIndex);
		return;
	}

	TItemData& rInstance = m_vec_kGuildBankItem[dwSlotIndex];
	ZeroMemory(&rInstance, sizeof(rInstance));
}

BOOL CPythonGuildBank::GetGuildBankItemDataPtr(DWORD dwSlotIndex, TItemData** ppItemData)
{
	if (dwSlotIndex >= m_vec_kGuildBankItem.size())
	{
		TraceError("CPythonGuildBank::GetGuildBankItemDataPtr(dwSlotIndex=%d) - Strange slot index", dwSlotIndex);
		return FALSE;
	}

	*ppItemData = &m_vec_kGuildBankItem[dwSlotIndex];
	return TRUE;
}

BOOL CPythonGuildBank::GetSlotGuildBankItemID(DWORD dwSlotIndex, DWORD* pdwItemID)
{
	if (dwSlotIndex >= m_vec_kGuildBankItem.size())
	{
		TraceError("CPythonGuildBank::GetSlotGuildBankItemID(dwSlotIndex=%d) - Strange slot index", dwSlotIndex);
		return FALSE;
	}

	*pdwItemID = m_vec_kGuildBankItem[dwSlotIndex].dwVnum;

	return TRUE;
}

size_t CPythonGuildBank::GetGuildBankSize() const
{
	return m_vec_kGuildBankItem.size();
}

void CPythonGuildBank::ClearBankInfo()
{
	m_vec_kGuildBankInfo.clear();
}

void CPythonGuildBank::AddBankInfo(const TBankInfo& kBankInfo)
{
	m_vec_kGuildBankInfo.push_back(kBankInfo);
}

BOOL CPythonGuildBank::GetGuildBankInfoDataPtr(DWORD dwIndex, TBankInfo** ppBankInfo)
{
	if (dwIndex >= m_vec_kGuildBankInfo.size())
		return FALSE;

	*ppBankInfo = &m_vec_kGuildBankInfo[dwIndex];
	return TRUE;
}

size_t CPythonGuildBank::GetGuildBankInfoSize() const
{
	return m_vec_kGuildBankInfo.size();
}

PyObject* guildbankOpenGuildBank(PyObject* poSelf, PyObject* poArgs)
{
	int iSize;
	if (!PyTuple_GetInteger(poArgs, 0, &iSize))
		return Py_BadArgument();

	CPythonGuildBank::Instance().OpenGuildBank(iSize);
	return Py_BuildNone();
}

PyObject* guildbankSetOpen(PyObject* poSelf, PyObject* poArgs)
{
	bool bState;
	if (!PyTuple_GetBoolean(poArgs, 0, &bState))
		return Py_BadArgument();

	CPythonGuildBank::Instance().SetGuildBankOpen(bState);
	return Py_BuildNone();
}

PyObject* guildbankIsOpen(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("b", CPythonGuildBank::Instance().IsGuildBankOpen());
}

PyObject* guildbankGetGuildBankInfoSize(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("i", CPythonGuildBank::Instance().GetGuildBankInfoSize());
}

PyObject* guildbankGetGuildBankInfoData(PyObject* poSelf, PyObject* poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BadArgument();

	CPythonGuildBank::TBankInfo* pBankInfo;
	if (!CPythonGuildBank::Instance().GetGuildBankInfoDataPtr(iIndex, &pBankInfo))
		return Py_BuildValue("ssiii", "", "", CPythonGuild::GUILD_GOLD_TYPE_MAX_NUM, 0, 0);

	return Py_BuildValue("ssiii"
		, pBankInfo->szName
		, pBankInfo->szItemName
		, pBankInfo->bItemInOut
		, pBankInfo->bItemCount
		, pBankInfo->bDataType);
}

PyObject* guildbankGetItemID(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BadArgument();

	TItemData* pItemData;
	if (!CPythonGuildBank::Instance().GetGuildBankItemDataPtr(iSlotIndex, &pItemData))
		return Py_BuildException();

	return Py_BuildValue("i", pItemData->dwVnum);
}

PyObject* guildbankGetItemCount(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BadArgument();

	TItemData* pInstance;
	if (!CPythonGuildBank::Instance().GetGuildBankItemDataPtr(iSlotIndex, &pInstance))
		return Py_BuildException();

	return Py_BuildValue("i", pInstance->dwCount);
}

PyObject* guildbankGetItemMetinSocket(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BadArgument();

	int iSocketIndex;
	if (!PyTuple_GetInteger(poArgs, 1, &iSocketIndex))
		return Py_BadArgument();

	if (iSocketIndex >= ITEM_SOCKET_SLOT_MAX_NUM)
		return Py_BuildException();

	TItemData* pItemData;
	if (!CPythonGuildBank::Instance().GetGuildBankItemDataPtr(iSlotIndex, &pItemData))
		return Py_BuildException();

	return Py_BuildValue("i", pItemData->alSockets[iSocketIndex]);
}

PyObject* guildbankGetItemAttribute(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BuildException();

	int iAttrSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 1, &iAttrSlotIndex))
		return Py_BuildException();

	if (iAttrSlotIndex >= ITEM_ATTRIBUTE_SLOT_MAX_NUM)
		return Py_BuildException();

	TItemData* pItemData;
	if (!CPythonGuildBank::Instance().GetGuildBankItemDataPtr(iSlotIndex, &pItemData))
		return Py_BuildException();

	return Py_BuildValue("ii", pItemData->aAttr[iAttrSlotIndex].wType, pItemData->aAttr[iAttrSlotIndex].lValue);
}

PyObject* guildbankGetItemFlags(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BuildException();

	TItemData* pItemData;
	if (!CPythonGuildBank::Instance().GetGuildBankItemDataPtr(iSlotIndex, &pItemData))
		return Py_BuildException();

	return Py_BuildValue("i", pItemData->dwFlags);
}

#if defined(ENABLE_CHANGE_LOOK_SYSTEM)
PyObject* guildbankGetItemChangeLookVnum(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BuildException();

	TItemData* pItemData;
	if (!CPythonGuildBank::Instance().GetGuildBankItemDataPtr(iSlotIndex, &pItemData))
		return Py_BuildException();

	return Py_BuildValue("i", pItemData->dwTransmutationVnum);
}
#endif

#if defined(ENABLE_REFINE_ELEMENT_SYSTEM)
PyObject* guildbankGetItemRefineElement(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BuildException();

	TItemData* pItemData;
	if (!CPythonGuildBank::Instance().GetGuildBankItemDataPtr(iSlotIndex, &pItemData))
		return Py_BuildException();

	const TPlayerItemRefineElement& kTable = pItemData->RefineElement;
	return Py_BuildValue("(iiOO)", kTable.wApplyType, kTable.bGrade,
		Py_BuildValue("iii", kTable.abValue[0], kTable.abValue[1], kTable.abValue[2]),
		Py_BuildValue("iii", kTable.abBonusValue[0], kTable.abBonusValue[1], kTable.abBonusValue[2]));
}
#endif

#if defined(ENABLE_APPLY_RANDOM)
PyObject* guildbankGetItemApplyRandom(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BuildException();

	int iApplySlotIndex;
	if (!PyTuple_GetInteger(poArgs, 1, &iApplySlotIndex))
		return Py_BuildException();

	if ((iApplySlotIndex >= 0 && iApplySlotIndex < ITEM_APPLY_RANDOM_SLOT_MAX_NUM) == false)
		return Py_BuildException();

	TItemData* pItemData;
	if (!CPythonGuildBank::Instance().GetGuildBankItemDataPtr(iSlotIndex, &pItemData))
		return Py_BuildException();

	return Py_BuildValue("ii", pItemData->aApplyRandom[iApplySlotIndex].wType, pItemData->aApplyRandom[iApplySlotIndex].lValue);
}
#endif

#if defined(ENABLE_SET_ITEM)
PyObject* guildbankGetItemSetValue(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BuildException();

	TItemData* pItemData;
	if (!CPythonGuildBank::Instance().GetGuildBankItemDataPtr(iSlotIndex, &pItemData))
		return Py_BuildException();

	return Py_BuildValue("i", pItemData->bSetValue);
}
#endif

void initguildbank()
{
	static PyMethodDef s_methods[] =
	{
		{ "OpenGuildBank", guildbankOpenGuildBank, METH_VARARGS },
		{ "SetOpen", guildbankSetOpen, METH_VARARGS },
		{ "IsOpen", guildbankIsOpen, METH_VARARGS },
		{ "GetGuildBankInfoSize", guildbankGetGuildBankInfoSize, METH_VARARGS },
		{ "GetGuildBankInfoData", guildbankGetGuildBankInfoData, METH_VARARGS },
		{ "GetItemID", guildbankGetItemID, METH_VARARGS },
		{ "GetItemCount", guildbankGetItemCount, METH_VARARGS },
		{ "GetItemMetinSocket", guildbankGetItemMetinSocket, METH_VARARGS },
		{ "GetItemAttribute", guildbankGetItemAttribute, METH_VARARGS },
		{ "GetItemFlags", guildbankGetItemFlags, METH_VARARGS },
#if defined(ENABLE_CHANGE_LOOK_SYSTEM)
		{ "GetItemChangeLookVnum", guildbankGetItemChangeLookVnum, METH_VARARGS },
#endif
#if defined(ENABLE_REFINE_ELEMENT_SYSTEM)
		{ "GetItemRefineElement", guildbankGetItemRefineElement, METH_VARARGS },
#endif
#if defined(ENABLE_APPLY_RANDOM)
		{ "GetItemApplyRandom", guildbankGetItemApplyRandom, METH_VARARGS },
#endif
#if defined(ENABLE_SET_ITEM)
		{ "GetItemSetValue", guildbankGetItemSetValue, METH_VARARGS },
#endif
		{ NULL, NULL, 0 }
	};

	PyObject* poModule = Py_InitModule("guildbank", s_methods);
	PyModule_AddIntConstant(poModule, "GUILDBANK_SLOT_X_COUNT", CPythonGuildBank::GUILDBANK_SLOT_X_COUNT);
	PyModule_AddIntConstant(poModule, "GUILDBANK_SLOT_Y_COUNT", CPythonGuildBank::GUILDBANK_SLOT_Y_COUNT);
	PyModule_AddIntConstant(poModule, "GUILDBANK_PAGE_SIZE", CPythonGuildBank::GUILDBANK_PAGE_SIZE);
}
#endif
