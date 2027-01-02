#include "StdAfx.h"
#include "PythonItem.h"

#include "../gamelib/ItemManager.h"
#include "../gamelib/GameLibDefines.h"
#include "InstanceBase.h"
#include "AbstractApplication.h"

extern int TWOHANDED_WEWAPON_ATT_SPEED_DECREASE_VALUE;

PyObject * itemSetUseSoundFileName(PyObject * poSelf, PyObject * poArgs)
{
	int iUseSound;
	if (!PyTuple_GetInteger(poArgs, 0, &iUseSound))
		return Py_BadArgument();

	char* szFileName;
	if (!PyTuple_GetString(poArgs, 1, &szFileName))
		return Py_BadArgument();

	CPythonItem& rkItem=CPythonItem::Instance();
	rkItem.SetUseSoundFileName(iUseSound, szFileName);
	return Py_BuildNone();
}

PyObject * itemSetDropSoundFileName(PyObject * poSelf, PyObject * poArgs)
{
	int iDropSound;
	if (!PyTuple_GetInteger(poArgs, 0, &iDropSound))
		return Py_BadArgument();

	char* szFileName;
	if (!PyTuple_GetString(poArgs, 1, &szFileName))
		return Py_BadArgument();

	CPythonItem& rkItem=CPythonItem::Instance();
	rkItem.SetDropSoundFileName(iDropSound, szFileName);
	return Py_BuildNone();
}

PyObject * itemSelectItem(PyObject * poSelf, PyObject * poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BadArgument();

	if (!CItemManager::Instance().SelectItemData(iIndex))
	{
		TraceError("Cannot find item by %d", iIndex);
		CItemManager::Instance().SelectItemData(60001);
	}

	return Py_BuildNone();
}

PyObject * itemGetItemName(PyObject * poSelf, PyObject * poArgs)
{
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("no selected item data");

	return Py_BuildValue("s", pItemData->GetName());
}

PyObject * itemGetItemDescription(PyObject * poSelf, PyObject * poArgs)
{
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("no selected item data");

	return Py_BuildValue("s", pItemData->GetDescription());
}

PyObject * itemGetItemSummary(PyObject * poSelf, PyObject * poArgs)
{
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("no selected item data");

	return Py_BuildValue("s", pItemData->GetSummary());
}

PyObject * itemGetIconImage(PyObject * poSelf, PyObject * poArgs)
{
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("no selected item data");

//	if (CItemData::ITEM_TYPE_SKILLBOOK == pItemData->GetType())
//	{
//		char szItemName[64+1];
//		_snprintf(szItemName, "d:/ymir work/ui/items/etc/book_%02d.sub", );
//		CGraphicImage * pImage = (CGraphicImage *)CResourceManager::Instance().GetResourcePointer(szItemName);
//	}

	return Py_BuildValue("i", pItemData->GetIconImage());
}

PyObject * itemGetIconImageFileName(PyObject * poSelf, PyObject * poArgs)
{
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("no selected item data");

	CGraphicSubImage * pImage = pItemData->GetIconImage();
	if (!pImage)
		return Py_BuildValue("s", "Noname");

	return Py_BuildValue("s", pImage->GetFileName());
}

PyObject * itemGetItemSize(PyObject * poSelf, PyObject * poArgs)
{
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("no selected item data");

	return Py_BuildValue("(ii)", 1, pItemData->GetSize());
}

PyObject * itemGetItemType(PyObject * poSelf, PyObject * poArgs)
{
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("no selected item data");

	return Py_BuildValue("i", pItemData->GetType());
}

PyObject * itemGetItemSubType(PyObject * poSelf, PyObject * poArgs)
{
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("no selected item data");

	return Py_BuildValue("i", pItemData->GetSubType());
}

PyObject * itemGetIBuyItemPrice(PyObject * poSelf, PyObject * poArgs)
{
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();

	if (!pItemData)
		return Py_BuildException("no selected item data");

	return Py_BuildValue("i", pItemData->GetIBuyItemPrice());
}

PyObject * itemGetISellItemPrice(PyObject * poSelf, PyObject * poArgs)
{
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();

	if (!pItemData)
		return Py_BuildException("no selected item data");

	return Py_BuildValue("i", pItemData->GetISellItemPrice());
}


PyObject * itemIsAntiFlag(PyObject * poSelf, PyObject * poArgs)
{
	int iFlag;
	if (!PyTuple_GetInteger(poArgs, 0, &iFlag))
		return Py_BadArgument();

	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("no selected item data");

	return Py_BuildValue("i", pItemData->IsAntiFlag(iFlag));
}

PyObject * itemIsFlag(PyObject * poSelf, PyObject * poArgs)
{
	int iFlag;
	if (!PyTuple_GetInteger(poArgs, 0, &iFlag))
		return Py_BadArgument();

	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("no selected item data");

	return Py_BuildValue("i", pItemData->IsFlag(iFlag));
}

PyObject * itemIsWearableFlag(PyObject * poSelf, PyObject * poArgs)
{
	int iFlag;
	if (!PyTuple_GetInteger(poArgs, 0, &iFlag))
		return Py_BadArgument();

	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("no selected item data");

	return Py_BuildValue("i", pItemData->IsWearableFlag(iFlag));
}

PyObject * itemIs1GoldItem(PyObject * poSelf, PyObject * poArgs)
{
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("no selected item data");

	return Py_BuildValue("i", pItemData->IsFlag(CItemData::ITEM_FLAG_COUNT_PER_1GOLD));
}

PyObject * itemGetLimit(PyObject * poSelf, PyObject * poArgs)
{
	int iValueIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iValueIndex))
		return Py_BadArgument();

	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("Not yet select item data");

	CItemData::TItemLimit ItemLimit;
	if (!pItemData->GetLimit(iValueIndex, &ItemLimit))
		return Py_BuildException();

	return Py_BuildValue("ii", ItemLimit.bType, ItemLimit.lValue);
}

PyObject * itemGetAffect(PyObject * poSelf, PyObject * poArgs)
{
	int iValueIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iValueIndex))
		return Py_BadArgument();

	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("Not yet select item data");

	CItemData::TItemApply ItemApply;
	if (!pItemData->GetApply(iValueIndex, &ItemApply))
		return Py_BuildException();

	if ((CItemData::APPLY_ATT_SPEED == ItemApply.bType) && (CItemData::ITEM_TYPE_WEAPON == pItemData->GetType()) && (CItemData::WEAPON_TWO_HANDED == pItemData->GetSubType()))
	{
		ItemApply.lValue -= TWOHANDED_WEWAPON_ATT_SPEED_DECREASE_VALUE;
	}

	return Py_BuildValue("ii", ItemApply.bType, ItemApply.lValue);
}

PyObject * itemGetValue(PyObject * poSelf, PyObject * poArgs)
{
	int iValueIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iValueIndex))
		return Py_BadArgument();

	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("Not yet select item data");

	return Py_BuildValue("i", pItemData->GetValue(iValueIndex));
}

PyObject * itemGetSocket(PyObject * poSelf, PyObject * poArgs)
{
	int iValueIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iValueIndex))
		return Py_BadArgument();

	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("Not yet select item data");

	return Py_BuildValue("i", pItemData->GetSocket(iValueIndex));
}

PyObject * itemGetIconInstance(PyObject * poSelf, PyObject * poArgs)
{
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("Not yet select item data");

	CGraphicSubImage * pImage = pItemData->GetIconImage();
	if (!pImage)
		return Py_BuildException("Cannot get icon image by %d", pItemData->GetIndex());

	CGraphicImageInstance * pImageInstance = CGraphicImageInstance::New();
	pImageInstance->SetImagePointer(pImage);

	return Py_BuildValue("i", pImageInstance);
}

PyObject * itemDeleteIconInstance(PyObject * poSelf, PyObject * poArgs)
{
	int iHandle;
	if (!PyTuple_GetInteger(poArgs, 0, &iHandle))
		return Py_BadArgument();

	CGraphicImageInstance::Delete((CGraphicImageInstance *) iHandle);

	return Py_BuildNone();
}

PyObject * itemIsEquipmentVID(PyObject * poSelf, PyObject * poArgs)
{
	int iItemVID;
	if (!PyTuple_GetInteger(poArgs, 0, &iItemVID))
		return Py_BadArgument();

	CItemManager::Instance().SelectItemData(iItemVID);
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("Not yet select item data");

	return Py_BuildValue("i", pItemData->IsEquipment());
}

// 2005.05.20.myevan.통합 USE_TYPE 체크
PyObject* itemGetUseType(PyObject * poSelf, PyObject * poArgs)
{
	int iItemVID;
	if (!PyTuple_GetInteger(poArgs, 0, &iItemVID))
		return Py_BadArgument();

	CItemManager::Instance().SelectItemData(iItemVID);
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("Can't find select item data");

	return Py_BuildValue("s", pItemData->GetUseTypeString());
}

PyObject * itemIsRefineScroll(PyObject * poSelf, PyObject * poArgs)
{
	int iItemIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iItemIndex))
		return Py_BadArgument();

	CItemManager::Instance().SelectItemData(iItemIndex);
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("Can't find select item data");

	if (pItemData->GetType() != CItemData::ITEM_TYPE_USE)
		return Py_BuildValue("i", FALSE);

	switch (pItemData->GetSubType())
	{
		case CItemData::USE_TUNING:
			return Py_BuildValue("i", TRUE);
			break;
	}

	return Py_BuildValue("i", FALSE);
}

PyObject * itemIsDetachScroll(PyObject * poSelf, PyObject * poArgs)
{
	int iItemIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iItemIndex))
		return Py_BadArgument();

	CItemManager::Instance().SelectItemData(iItemIndex);
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("Can't find select item data");

	int iType = pItemData->GetType();
	int iSubType = pItemData->GetSubType();
	if (iType == CItemData::ITEM_TYPE_USE)
	if (iSubType == CItemData::USE_DETACHMENT)
	{
		return Py_BuildValue("i", TRUE);
	}

	return Py_BuildValue("i", FALSE);
}

PyObject * itemCanAddToQuickSlotItem(PyObject * poSelf, PyObject * poArgs)
{
	int iItemIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iItemIndex))
		return Py_BadArgument();

	CItemManager::Instance().SelectItemData(iItemIndex);
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("Can't find select item data");

	if (CItemData::ITEM_TYPE_USE == pItemData->GetType() || CItemData::ITEM_TYPE_QUEST == pItemData->GetType())
	{
		return Py_BuildValue("i", TRUE);
	}

	return Py_BuildValue("i", FALSE);
}

PyObject * itemIsKey(PyObject * poSelf, PyObject * poArgs)
{
	int iItemIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iItemIndex))
		return Py_BadArgument();

	CItemManager::Instance().SelectItemData(iItemIndex);
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("Can't find select item data");

	if (CItemData::ITEM_TYPE_TREASURE_KEY == pItemData->GetType())
	{
		return Py_BuildValue("i", TRUE);
	}

	return Py_BuildValue("i", FALSE);
}

PyObject * itemIsMetin(PyObject * poSelf, PyObject * poArgs)
{
	int iItemIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iItemIndex))
		return Py_BadArgument();

	CItemManager::Instance().SelectItemData(iItemIndex);
	CItemData * pItemData = CItemManager::Instance().GetSelectedItemDataPointer();
	if (!pItemData)
		return Py_BuildException("Can't find select item data");

	if (CItemData::ITEM_TYPE_METIN == pItemData->GetType())
	{
		return Py_BuildValue("i", TRUE);
	}

	return Py_BuildValue("i", FALSE);
}

PyObject * itemRender(PyObject * poSelf, PyObject * poArgs)
{
	CPythonItem::Instance().Render();
	return Py_BuildNone();
}

PyObject * itemUpdate(PyObject * poSelf, PyObject * poArgs)
{
	IAbstractApplication& rkApp=IAbstractApplication::GetSingleton();

	POINT ptMouse;
	rkApp.GetMousePosition(&ptMouse);

	CPythonItem::Instance().Update(ptMouse);
	return Py_BuildNone();
}

PyObject * itemCreateItem(PyObject * poSelf, PyObject * poArgs)
{
	int iVirtualID;
	if (!PyTuple_GetInteger(poArgs, 0, &iVirtualID))
		return Py_BadArgument();
	int iVirtualNumber;
	if (!PyTuple_GetInteger(poArgs, 1, &iVirtualNumber))
		return Py_BadArgument();

	float x;
	if (!PyTuple_GetFloat(poArgs, 2, &x))
		return Py_BadArgument();
	float y;
	if (!PyTuple_GetFloat(poArgs, 3, &y))
		return Py_BadArgument();
	float z;
	if (!PyTuple_GetFloat(poArgs, 4, &z))
		return Py_BadArgument();

	bool bDrop = true;
	PyTuple_GetBoolean(poArgs, 5, &bDrop);

	CPythonItem::Instance().CreateItem(iVirtualID, iVirtualNumber, x, y, z, bDrop);

	return Py_BuildNone();
}

PyObject * itemDeleteItem(PyObject * poSelf, PyObject * poArgs)
{
	int iVirtualID;
	if (!PyTuple_GetInteger(poArgs, 0, &iVirtualID))
		return Py_BadArgument();

	CPythonItem::Instance().DeleteItem(iVirtualID);
	return Py_BuildNone();
}

PyObject * itemPick(PyObject * poSelf, PyObject * poArgs)
{
	DWORD dwItemID;
	if (CPythonItem::Instance().GetPickedItemID(&dwItemID))
		return Py_BuildValue("i", dwItemID);
	else
		return Py_BuildValue("i", -1);
}

PyObject* itemLoadItemTable(PyObject* poSelf, PyObject* poArgs)
{
	char * szFileName;
	if (!PyTuple_GetString(poArgs, 0, &szFileName))
		return Py_BadArgument();

	CItemManager::Instance().LoadItemTable(szFileName);
	return Py_BuildNone();
}

#ifdef ENABLE_SOULBIND_SYSTEM
PyObject * itemIsSealScroll(PyObject * poSelf, PyObject * poArgs)
{
	int iItemIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iItemIndex))
		return Py_BadArgument();

	if (iItemIndex == CItemData::SEAL_ITEM_BINDING_VNUM )
		return Py_BuildValue("i", TRUE);

	return Py_BuildValue("i", FALSE);
}

PyObject * itemIsUnSealScroll(PyObject * poSelf, PyObject * poArgs)
{
	int iItemIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iItemIndex))
		return Py_BadArgument();

	if (iItemIndex == CItemData::SEAL_ITEM_UNBINDING_VNUM)
		return Py_BuildValue("i", TRUE);

	return Py_BuildValue("i", FALSE);
}
#endif

// BUILD-COMPAT (mirror only): the shipped python calls these; log once and return None.
static PyObject* compat_item_AddLine(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.AddLine"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_Arrange(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.Arrange"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_CheckAffect(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.CheckAffect"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_CloseCategory(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.CloseCategory"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetApplyPoint(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetApplyPoint"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetAttr67MaterialVnum(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetAttr67MaterialVnum"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetCommonRewardData(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetCommonRewardData"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetDSAdditionalApplyValue(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetDSAdditionalApplyValue"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetDSBasicApplyCount(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetDSBasicApplyCount"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetDSBasicApplyValue(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetDSBasicApplyValue"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetDSSetWeight(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetDSSetWeight"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetDescCount(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetDescCount"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetDragonSoulItemGradeIndex(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetDragonSoulItemGradeIndex"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetItemNameBySetValue(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetItemNameBySetValue"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetItemNameByVnum(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetItemNameByVnum"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetPointApply(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetPointApply"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetQuestObjectHeight(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetQuestObjectHeight"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetRefineLevel(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetRefineLevel"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetRefinedVnum(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetRefinedVnum"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetStepWidth(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetStepWidth"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetUnlimitedSealDate(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetUnlimitedSealDate"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_GetVnum(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.GetVnum"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_Hide(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.Hide"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_IsAcceScroll(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.IsAcceScroll"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_IsChangeLookClearScroll(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.IsChangeLookClearScroll"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_IsChangeLookFreePassYangItem(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.IsChangeLookFreePassYangItem"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_IsConfirmed(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.IsConfirmed"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_IsItemUsedForDragonSoul(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.IsItemUsedForDragonSoul"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_IsOn(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.IsOn"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_IsPetPay(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.IsPetPay"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_IsPossibleChangeLookLeft(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.IsPossibleChangeLookLeft"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_IsPossibleChangeLookRight(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.IsPossibleChangeLookRight"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_IsSetClearScroll(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.IsSetClearScroll"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_IsWeddingItem(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.IsWeddingItem"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_RemoveLine(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.RemoveLine"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_SetHeight(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.SetHeight"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_SetName(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.SetName"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_SetPosition(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.SetPosition"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_SetPreName(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.SetPreName"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_SetSize(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.SetSize"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_SetTop(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.SetTop"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_Show(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.Show"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_UpdatePosition(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.UpdatePosition"); }
	Py_RETURN_NONE;
}
static PyObject* compat_item_UpdateYPosition(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing item.UpdateYPosition"); }
	Py_RETURN_NONE;
}

void initItem()
{
	static PyMethodDef s_methods[] =
	{
		{ "SetUseSoundFileName",			itemSetUseSoundFileName,				METH_VARARGS },
		{ "SetDropSoundFileName",			itemSetDropSoundFileName,				METH_VARARGS },
		{ "SelectItem",						itemSelectItem,							METH_VARARGS },

		{ "GetItemName",					itemGetItemName,						METH_VARARGS },
		{ "GetItemDescription",				itemGetItemDescription,					METH_VARARGS },
		{ "GetItemSummary",					itemGetItemSummary,						METH_VARARGS },
		{ "GetIconImage",					itemGetIconImage,						METH_VARARGS },
		{ "GetIconImageFileName",			itemGetIconImageFileName,				METH_VARARGS },
		{ "GetItemSize",					itemGetItemSize,						METH_VARARGS },
		{ "GetItemType",					itemGetItemType,						METH_VARARGS },
		{ "GetItemSubType",					itemGetItemSubType,						METH_VARARGS },
		{ "GetIBuyItemPrice",				itemGetIBuyItemPrice,					METH_VARARGS },
		{ "GetISellItemPrice",				itemGetISellItemPrice,					METH_VARARGS },
		{ "IsAntiFlag",						itemIsAntiFlag,							METH_VARARGS },
		{ "IsFlag",							itemIsFlag,								METH_VARARGS },
		{ "IsWearableFlag",					itemIsWearableFlag,						METH_VARARGS },
		{ "Is1GoldItem",					itemIs1GoldItem,						METH_VARARGS },
		{ "GetLimit",						itemGetLimit,							METH_VARARGS },
		{ "GetAffect",						itemGetAffect,							METH_VARARGS },
		{ "GetValue",						itemGetValue,							METH_VARARGS },
		{ "GetSocket",						itemGetSocket,							METH_VARARGS },
		{ "GetIconInstance",				itemGetIconInstance,					METH_VARARGS },
		{ "GetUseType",						itemGetUseType,							METH_VARARGS },
		{ "DeleteIconInstance",				itemDeleteIconInstance,					METH_VARARGS },
		{ "IsEquipmentVID",					itemIsEquipmentVID,						METH_VARARGS },
		{ "IsRefineScroll",					itemIsRefineScroll,						METH_VARARGS },
		{ "IsDetachScroll",					itemIsDetachScroll,						METH_VARARGS },
		{ "IsKey",							itemIsKey,								METH_VARARGS },
		{ "IsMetin",						itemIsMetin,							METH_VARARGS },
		{ "CanAddToQuickSlotItem",			itemCanAddToQuickSlotItem,				METH_VARARGS },

		{ "Update",							itemUpdate,								METH_VARARGS },
		{ "Render",							itemRender,								METH_VARARGS },
		{ "CreateItem",						itemCreateItem,							METH_VARARGS },
		{ "DeleteItem",						itemDeleteItem,							METH_VARARGS },
		{ "Pick",							itemPick,								METH_VARARGS },

		{ "LoadItemTable",		            itemLoadItemTable,						METH_VARARGS },
		
#ifdef ENABLE_SOULBIND_SYSTEM
		{ "IsSealScroll",					itemIsSealScroll,						METH_VARARGS },
		{ "IsUnSealScroll",					itemIsUnSealScroll,						METH_VARARGS },
#endif

		{ "AddLine",	compat_item_AddLine,	METH_VARARGS },
		{ "Arrange",	compat_item_Arrange,	METH_VARARGS },
		{ "CheckAffect",	compat_item_CheckAffect,	METH_VARARGS },
		{ "CloseCategory",	compat_item_CloseCategory,	METH_VARARGS },
		{ "GetApplyPoint",	compat_item_GetApplyPoint,	METH_VARARGS },
		{ "GetAttr67MaterialVnum",	compat_item_GetAttr67MaterialVnum,	METH_VARARGS },
		{ "GetCommonRewardData",	compat_item_GetCommonRewardData,	METH_VARARGS },
		{ "GetDSAdditionalApplyValue",	compat_item_GetDSAdditionalApplyValue,	METH_VARARGS },
		{ "GetDSBasicApplyCount",	compat_item_GetDSBasicApplyCount,	METH_VARARGS },
		{ "GetDSBasicApplyValue",	compat_item_GetDSBasicApplyValue,	METH_VARARGS },
		{ "GetDSSetWeight",	compat_item_GetDSSetWeight,	METH_VARARGS },
		{ "GetDescCount",	compat_item_GetDescCount,	METH_VARARGS },
		{ "GetDragonSoulItemGradeIndex",	compat_item_GetDragonSoulItemGradeIndex,	METH_VARARGS },
		{ "GetItemNameBySetValue",	compat_item_GetItemNameBySetValue,	METH_VARARGS },
		{ "GetItemNameByVnum",	compat_item_GetItemNameByVnum,	METH_VARARGS },
		{ "GetPointApply",	compat_item_GetPointApply,	METH_VARARGS },
		{ "GetQuestObjectHeight",	compat_item_GetQuestObjectHeight,	METH_VARARGS },
		{ "GetRefineLevel",	compat_item_GetRefineLevel,	METH_VARARGS },
		{ "GetRefinedVnum",	compat_item_GetRefinedVnum,	METH_VARARGS },
		{ "GetStepWidth",	compat_item_GetStepWidth,	METH_VARARGS },
		{ "GetUnlimitedSealDate",	compat_item_GetUnlimitedSealDate,	METH_VARARGS },
		{ "GetVnum",	compat_item_GetVnum,	METH_VARARGS },
		{ "Hide",	compat_item_Hide,	METH_VARARGS },
		{ "IsAcceScroll",	compat_item_IsAcceScroll,	METH_VARARGS },
		{ "IsChangeLookClearScroll",	compat_item_IsChangeLookClearScroll,	METH_VARARGS },
		{ "IsChangeLookFreePassYangItem",	compat_item_IsChangeLookFreePassYangItem,	METH_VARARGS },
		{ "IsConfirmed",	compat_item_IsConfirmed,	METH_VARARGS },
		{ "IsItemUsedForDragonSoul",	compat_item_IsItemUsedForDragonSoul,	METH_VARARGS },
		{ "IsOn",	compat_item_IsOn,	METH_VARARGS },
		{ "IsPetPay",	compat_item_IsPetPay,	METH_VARARGS },
		{ "IsPossibleChangeLookLeft",	compat_item_IsPossibleChangeLookLeft,	METH_VARARGS },
		{ "IsPossibleChangeLookRight",	compat_item_IsPossibleChangeLookRight,	METH_VARARGS },
		{ "IsSetClearScroll",	compat_item_IsSetClearScroll,	METH_VARARGS },
		{ "IsWeddingItem",	compat_item_IsWeddingItem,	METH_VARARGS },
		{ "RemoveLine",	compat_item_RemoveLine,	METH_VARARGS },
		{ "SetHeight",	compat_item_SetHeight,	METH_VARARGS },
		{ "SetName",	compat_item_SetName,	METH_VARARGS },
		{ "SetPosition",	compat_item_SetPosition,	METH_VARARGS },
		{ "SetPreName",	compat_item_SetPreName,	METH_VARARGS },
		{ "SetSize",	compat_item_SetSize,	METH_VARARGS },
		{ "SetTop",	compat_item_SetTop,	METH_VARARGS },
		{ "Show",	compat_item_Show,	METH_VARARGS },
		{ "UpdatePosition",	compat_item_UpdatePosition,	METH_VARARGS },
		{ "UpdateYPosition",	compat_item_UpdateYPosition,	METH_VARARGS },
		{ NULL,								NULL,									NULL		 },
	};

	PyObject * poModule = Py_InitModule("item", s_methods);

	PyModule_AddIntConstant(poModule, "USESOUND_ACCESSORY",			CPythonItem::USESOUND_ACCESSORY);
	PyModule_AddIntConstant(poModule, "USESOUND_ARMOR",				CPythonItem::USESOUND_ARMOR);
	PyModule_AddIntConstant(poModule, "USESOUND_BOW",				CPythonItem::USESOUND_BOW);
	PyModule_AddIntConstant(poModule, "USESOUND_DEFAULT",			CPythonItem::USESOUND_DEFAULT);
	PyModule_AddIntConstant(poModule, "USESOUND_WEAPON",			CPythonItem::USESOUND_WEAPON);
	PyModule_AddIntConstant(poModule, "USESOUND_POTION",			CPythonItem::USESOUND_POTION);
	PyModule_AddIntConstant(poModule, "USESOUND_PORTAL",			CPythonItem::USESOUND_PORTAL);

	PyModule_AddIntConstant(poModule, "DROPSOUND_ACCESSORY",		CPythonItem::DROPSOUND_ACCESSORY);
	PyModule_AddIntConstant(poModule, "DROPSOUND_ARMOR",			CPythonItem::DROPSOUND_ARMOR);
	PyModule_AddIntConstant(poModule, "DROPSOUND_BOW",				CPythonItem::DROPSOUND_BOW);
	PyModule_AddIntConstant(poModule, "DROPSOUND_DEFAULT",			CPythonItem::DROPSOUND_DEFAULT);
	PyModule_AddIntConstant(poModule, "DROPSOUND_WEAPON",			CPythonItem::DROPSOUND_WEAPON);

	PyModule_AddIntConstant(poModule, "EQUIPMENT_COUNT",			c_Equipment_Count);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_HEAD",				c_Equipment_Head);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_BODY",				c_Equipment_Body);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_WEAPON",			c_Equipment_Weapon);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_WRIST",			c_Equipment_Wrist);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_SHOES",			c_Equipment_Shoes);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_NECK",				c_Equipment_Neck);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_EAR",				c_Equipment_Ear);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_UNIQUE1",			c_Equipment_Unique1);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_UNIQUE2",			c_Equipment_Unique2);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_ARROW",			c_Equipment_Arrow);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_SHIELD",			c_Equipment_Shield);

#ifdef ENABLE_NEW_EQUIPMENT_SYSTEM
	PyModule_AddIntConstant(poModule, "EQUIPMENT_RING1",			c_Equipment_Ring1);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_RING2",			c_Equipment_Ring2);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_BELT",				c_Equipment_Belt);
#endif
#ifdef ENABLE_PENDANT
	PyModule_AddIntConstant(poModule, "EQUIPMENT_PENDANT", 			c_Equipment_Pendant);
#endif

	PyModule_AddIntConstant(poModule, "ITEM_TYPE_NONE",				CItemData::ITEM_TYPE_NONE);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_WEAPON",			CItemData::ITEM_TYPE_WEAPON);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_ARMOR",			CItemData::ITEM_TYPE_ARMOR);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_USE",				CItemData::ITEM_TYPE_USE);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_AUTOUSE",			CItemData::ITEM_TYPE_AUTOUSE);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_MATERIAL",			CItemData::ITEM_TYPE_MATERIAL);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_SPECIAL",			CItemData::ITEM_TYPE_SPECIAL);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_TOOL",				CItemData::ITEM_TYPE_TOOL);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_LOTTERY",			CItemData::ITEM_TYPE_LOTTERY);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_ELK",				CItemData::ITEM_TYPE_ELK);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_METIN",			CItemData::ITEM_TYPE_METIN);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_CONTAINER",		CItemData::ITEM_TYPE_CONTAINER);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_FISH",				CItemData::ITEM_TYPE_FISH);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_ROD",				CItemData::ITEM_TYPE_ROD);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_RESOURCE",			CItemData::ITEM_TYPE_RESOURCE);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_CAMPFIRE",			CItemData::ITEM_TYPE_CAMPFIRE);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_UNIQUE",			CItemData::ITEM_TYPE_UNIQUE);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_SKILLBOOK",		CItemData::ITEM_TYPE_SKILLBOOK);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_QUEST",			CItemData::ITEM_TYPE_QUEST);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_POLYMORPH",		CItemData::ITEM_TYPE_POLYMORPH);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_TREASURE_BOX",		CItemData::ITEM_TYPE_TREASURE_BOX);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_TREASURE_KEY",		CItemData::ITEM_TYPE_TREASURE_KEY);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_PICK",				CItemData::ITEM_TYPE_PICK);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_BLEND",			CItemData::ITEM_TYPE_BLEND);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_DS",				CItemData::ITEM_TYPE_DS);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_SPECIAL_DS",		CItemData::ITEM_TYPE_SPECIAL_DS);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_RING",				CItemData::ITEM_TYPE_RING);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_BELT",				CItemData::ITEM_TYPE_BELT);
#ifdef ENABLE_CHEQUE_SYSTEM
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_CHEQUE", 			CItemData::ITEM_TYPE_CHEQUE);
#endif
#ifdef ENABLE_COMBAT_ZONE
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_GACHA",			CItemData::ITEM_TYPE_GACHA);
#endif	


#ifdef ENABLE_COSTUME_SYSTEM
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_COSTUME",			CItemData::ITEM_TYPE_COSTUME);

	// Item Sub Type
	PyModule_AddIntConstant(poModule, "COSTUME_TYPE_BODY",			CItemData::COSTUME_BODY);
	PyModule_AddIntConstant(poModule, "COSTUME_TYPE_HAIR",			CItemData::COSTUME_HAIR);
#ifdef ENABLE_MOUNT_COSTUME_SYSTEM
	PyModule_AddIntConstant(poModule, "COSTUME_TYPE_MOUNT",			CItemData::COSTUME_MOUNT);
#endif
#ifdef ENABLE_ACCE_COSTUME_SYSTEM
	PyModule_AddIntConstant(poModule, "COSTUME_TYPE_ACCE",			CItemData::COSTUME_ACCE);
#endif
#ifdef ENABLE_WEAPON_COSTUME_SYSTEM
	PyModule_AddIntConstant(poModule, "COSTUME_TYPE_WEAPON",		CItemData::COSTUME_WEAPON);
#endif

	// 인벤토리 및 장비창에서의 슬롯 번호
	PyModule_AddIntConstant(poModule, "COSTUME_SLOT_START",			c_Costume_Slot_Start);
	PyModule_AddIntConstant(poModule, "COSTUME_SLOT_COUNT",			c_Costume_Slot_Count);
	PyModule_AddIntConstant(poModule, "COSTUME_SLOT_BODY",			c_Costume_Slot_Body);
	PyModule_AddIntConstant(poModule, "COSTUME_SLOT_HAIR",			c_Costume_Slot_Hair);
#ifdef ENABLE_MOUNT_COSTUME_SYSTEM
	PyModule_AddIntConstant(poModule, "COSTUME_SLOT_MOUNT",			c_Costume_Slot_Mount);
#endif
#ifdef ENABLE_ACCE_COSTUME_SYSTEM
	PyModule_AddIntConstant(poModule, "COSTUME_SLOT_ACCE",			c_Costume_Slot_Acce);
#endif
#ifdef ENABLE_WEAPON_COSTUME_SYSTEM
	PyModule_AddIntConstant(poModule, "COSTUME_SLOT_WEAPON",		c_Costume_Slot_Weapon);
#endif
	PyModule_AddIntConstant(poModule, "COSTUME_SLOT_END",			c_Costume_Slot_End);
#endif

#ifdef ENABLE_NEW_EQUIPMENT_SYSTEM
	PyModule_AddIntConstant(poModule, "BELT_INVENTORY_SLOT_START",			c_Belt_Inventory_Slot_Start);
	PyModule_AddIntConstant(poModule, "BELT_INVENTORY_SLOT_COUNT",			c_Belt_Inventory_Slot_Count);
	PyModule_AddIntConstant(poModule, "BELT_INVENTORY_SLOT_END",			c_Belt_Inventory_Slot_End);

#endif

#ifdef ENABLE_ATTR_TRANSFER_SYSTEM
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_MEDIUM", CItemData::ITEM_TYPE_MEDIUM);
#endif

	PyModule_AddIntConstant(poModule, "WEAPON_SWORD",				CItemData::WEAPON_SWORD);
	PyModule_AddIntConstant(poModule, "WEAPON_DAGGER",				CItemData::WEAPON_DAGGER);
	PyModule_AddIntConstant(poModule, "WEAPON_BOW",					CItemData::WEAPON_BOW);
	PyModule_AddIntConstant(poModule, "WEAPON_TWO_HANDED",			CItemData::WEAPON_TWO_HANDED);
	PyModule_AddIntConstant(poModule, "WEAPON_BELL",				CItemData::WEAPON_BELL);
	PyModule_AddIntConstant(poModule, "WEAPON_FAN",					CItemData::WEAPON_FAN);
	PyModule_AddIntConstant(poModule, "WEAPON_ARROW",				CItemData::WEAPON_ARROW);
	PyModule_AddIntConstant(poModule, "WEAPON_MOUNT_SPEAR",			CItemData::WEAPON_MOUNT_SPEAR);
#ifdef ENABLE_WOLFMAN_CHARACTER
	PyModule_AddIntConstant(poModule, "WEAPON_CLAW",				CItemData::WEAPON_CLAW);
#endif
#ifdef ENABLE_QUIVER_SYSTEM
	PyModule_AddIntConstant(poModule, "WEAPON_QUIVER",				CItemData::WEAPON_QUIVER);
#endif
	PyModule_AddIntConstant(poModule, "WEAPON_NUM_TYPES",			CItemData::WEAPON_NUM_TYPES);

	PyModule_AddIntConstant(poModule, "USE_POTION",					CItemData::USE_POTION);
	PyModule_AddIntConstant(poModule, "USE_TALISMAN",				CItemData::USE_TALISMAN);
	PyModule_AddIntConstant(poModule, "USE_TUNING",					CItemData::USE_TUNING);
	PyModule_AddIntConstant(poModule, "USE_MOVE",					CItemData::USE_MOVE);
	PyModule_AddIntConstant(poModule, "USE_TREASURE_BOX",			CItemData::USE_TREASURE_BOX);
	PyModule_AddIntConstant(poModule, "USE_MONEYBAG",				CItemData::USE_MONEYBAG);
	PyModule_AddIntConstant(poModule, "USE_BAIT",					CItemData::USE_BAIT);
	PyModule_AddIntConstant(poModule, "USE_ABILITY_UP",				CItemData::USE_ABILITY_UP);
	PyModule_AddIntConstant(poModule, "USE_AFFECT",					CItemData::USE_AFFECT);
	PyModule_AddIntConstant(poModule, "USE_CREATE_STONE",			CItemData::USE_CREATE_STONE);
	PyModule_AddIntConstant(poModule, "USE_SPECIAL",				CItemData::USE_SPECIAL);
	PyModule_AddIntConstant(poModule, "USE_POTION_NODELAY",			CItemData::USE_POTION_NODELAY);
	PyModule_AddIntConstant(poModule, "USE_CLEAR",					CItemData::USE_CLEAR);
	PyModule_AddIntConstant(poModule, "USE_INVISIBILITY",			CItemData::USE_INVISIBILITY);
	PyModule_AddIntConstant(poModule, "USE_DETACHMENT",				CItemData::USE_DETACHMENT);
	PyModule_AddIntConstant(poModule, "USE_TIME_CHARGE_PER",		CItemData::USE_TIME_CHARGE_PER);
	PyModule_AddIntConstant(poModule, "USE_TIME_CHARGE_FIX",		CItemData::USE_TIME_CHARGE_FIX);

	PyModule_AddIntConstant(poModule, "MATERIAL_DS_REFINE_NORMAL",	CItemData::MATERIAL_DS_REFINE_NORMAL);
	PyModule_AddIntConstant(poModule, "MATERIAL_DS_REFINE_BLESSED",	CItemData::MATERIAL_DS_REFINE_BLESSED);
	PyModule_AddIntConstant(poModule, "MATERIAL_DS_REFINE_HOLLY",	CItemData::MATERIAL_DS_REFINE_HOLLY);

	PyModule_AddIntConstant(poModule, "METIN_NORMAL",				CItemData::METIN_NORMAL);
	PyModule_AddIntConstant(poModule, "METIN_GOLD",					CItemData::METIN_GOLD);

	PyModule_AddIntConstant(poModule, "LIMIT_NONE",					CItemData::LIMIT_NONE);
	PyModule_AddIntConstant(poModule, "LIMIT_LEVEL",				CItemData::LIMIT_LEVEL);
	PyModule_AddIntConstant(poModule, "LIMIT_STR",					CItemData::LIMIT_STR);
	PyModule_AddIntConstant(poModule, "LIMIT_DEX",					CItemData::LIMIT_DEX);
	PyModule_AddIntConstant(poModule, "LIMIT_INT",					CItemData::LIMIT_INT);
	PyModule_AddIntConstant(poModule, "LIMIT_CON",					CItemData::LIMIT_CON);
	PyModule_AddIntConstant(poModule, "LIMIT_PCBANG",				CItemData::LIMIT_PCBANG);
	PyModule_AddIntConstant(poModule, "LIMIT_REAL_TIME",			CItemData::LIMIT_REAL_TIME);
	PyModule_AddIntConstant(poModule, "LIMIT_REAL_TIME_START_FIRST_USE",	CItemData::LIMIT_REAL_TIME_START_FIRST_USE);
	PyModule_AddIntConstant(poModule, "LIMIT_TIMER_BASED_ON_WEAR",	CItemData::LIMIT_TIMER_BASED_ON_WEAR);
	PyModule_AddIntConstant(poModule, "LIMIT_TYPE_MAX_NUM",			CItemData::LIMIT_MAX_NUM);
	PyModule_AddIntConstant(poModule, "LIMIT_MAX_NUM",				CItemData::ITEM_LIMIT_MAX_NUM);

	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_FEMALE",		CItemData::ITEM_ANTIFLAG_FEMALE);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_MALE",			CItemData::ITEM_ANTIFLAG_MALE);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_WARRIOR",		CItemData::ITEM_ANTIFLAG_WARRIOR);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_ASSASSIN",		CItemData::ITEM_ANTIFLAG_ASSASSIN);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_SURA",			CItemData::ITEM_ANTIFLAG_SURA);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_SHAMAN",		CItemData::ITEM_ANTIFLAG_SHAMAN);
#ifdef ENABLE_WOLFMAN_CHARACTER
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_WOLFMAN",		CItemData::ITEM_ANTIFLAG_WOLFMAN);
#endif
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_GET",			CItemData::ITEM_ANTIFLAG_GET);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_DROP",			CItemData::ITEM_ANTIFLAG_DROP);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_SELL",			CItemData::ITEM_ANTIFLAG_SELL);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_EMPIRE_A",		CItemData::ITEM_ANTIFLAG_EMPIRE_A);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_EMPIRE_B",		CItemData::ITEM_ANTIFLAG_EMPIRE_B);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_EMPIRE_R",		CItemData::ITEM_ANTIFLAG_EMPIRE_R);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_SAVE",			CItemData::ITEM_ANTIFLAG_SAVE);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_GIVE",			CItemData::ITEM_ANTIFLAG_GIVE);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_PKDROP",		CItemData::ITEM_ANTIFLAG_PKDROP);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_STACK",		CItemData::ITEM_ANTIFLAG_STACK);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_MYSHOP",		CItemData::ITEM_ANTIFLAG_MYSHOP);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_SAFEBOX",		CItemData::ITEM_ANTIFLAG_SAFEBOX);

	PyModule_AddIntConstant(poModule, "ITEM_FLAG_RARE",				CItemData::ITEM_FLAG_RARE);
	PyModule_AddIntConstant(poModule, "ITEM_FLAG_UNIQUE",			CItemData::ITEM_FLAG_UNIQUE);
	PyModule_AddIntConstant(poModule, "ITEM_FLAG_CONFIRM_WHEN_USE",	CItemData::ITEM_FLAG_CONFIRM_WHEN_USE);

	PyModule_AddIntConstant(poModule, "ANTIFLAG_FEMALE",			CItemData::ITEM_ANTIFLAG_FEMALE);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_MALE",				CItemData::ITEM_ANTIFLAG_MALE);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_WARRIOR",			CItemData::ITEM_ANTIFLAG_WARRIOR);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_ASSASSIN",			CItemData::ITEM_ANTIFLAG_ASSASSIN);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_SURA",				CItemData::ITEM_ANTIFLAG_SURA);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_SHAMAN",			CItemData::ITEM_ANTIFLAG_SHAMAN);
#ifdef ENABLE_WOLFMAN_CHARACTER
	PyModule_AddIntConstant(poModule, "ANTIFLAG_WOLFMAN",			CItemData::ITEM_ANTIFLAG_WOLFMAN);
#endif
	PyModule_AddIntConstant(poModule, "ANTIFLAG_GET",				CItemData::ITEM_ANTIFLAG_GET);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_DROP",				CItemData::ITEM_ANTIFLAG_DROP);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_SELL",				CItemData::ITEM_ANTIFLAG_SELL);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_EMPIRE_A",			CItemData::ITEM_ANTIFLAG_EMPIRE_A);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_EMPIRE_B",			CItemData::ITEM_ANTIFLAG_EMPIRE_B);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_EMPIRE_R",			CItemData::ITEM_ANTIFLAG_EMPIRE_R);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_SAVE",				CItemData::ITEM_ANTIFLAG_SAVE);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_GIVE",				CItemData::ITEM_ANTIFLAG_GIVE);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_PKDROP",			CItemData::ITEM_ANTIFLAG_PKDROP);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_STACK",				CItemData::ITEM_ANTIFLAG_STACK);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_MYSHOP",			CItemData::ITEM_ANTIFLAG_MYSHOP);
	PyModule_AddIntConstant(poModule, "ANTIFLAG_SAFEBOX",			CItemData::ITEM_ANTIFLAG_SAFEBOX);

	PyModule_AddIntConstant(poModule, "WEARABLE_BODY",				CItemData::WEARABLE_BODY);
	PyModule_AddIntConstant(poModule, "WEARABLE_HEAD",				CItemData::WEARABLE_HEAD);
	PyModule_AddIntConstant(poModule, "WEARABLE_FOOTS",				CItemData::WEARABLE_FOOTS);
	PyModule_AddIntConstant(poModule, "WEARABLE_WRIST",				CItemData::WEARABLE_WRIST);
	PyModule_AddIntConstant(poModule, "WEARABLE_WEAPON",			CItemData::WEARABLE_WEAPON);
	PyModule_AddIntConstant(poModule, "WEARABLE_NECK",				CItemData::WEARABLE_NECK);
	PyModule_AddIntConstant(poModule, "WEARABLE_EAR",				CItemData::WEARABLE_EAR);
	PyModule_AddIntConstant(poModule, "WEARABLE_UNIQUE",			CItemData::WEARABLE_UNIQUE);
	PyModule_AddIntConstant(poModule, "WEARABLE_SHIELD",			CItemData::WEARABLE_SHIELD);
	PyModule_AddIntConstant(poModule, "WEARABLE_ARROW",				CItemData::WEARABLE_ARROW);

	PyModule_AddIntConstant(poModule, "ARMOR_BODY",					CItemData::ARMOR_BODY);
	PyModule_AddIntConstant(poModule, "ARMOR_HEAD",					CItemData::ARMOR_HEAD);
	PyModule_AddIntConstant(poModule, "ARMOR_SHIELD",				CItemData::ARMOR_SHIELD);
	PyModule_AddIntConstant(poModule, "ARMOR_WRIST",				CItemData::ARMOR_WRIST);
	PyModule_AddIntConstant(poModule, "ARMOR_FOOTS",				CItemData::ARMOR_FOOTS);
	PyModule_AddIntConstant(poModule, "ARMOR_NECK",					CItemData::ARMOR_NECK);
	PyModule_AddIntConstant(poModule, "ARMOR_EAR",					CItemData::ARMOR_EAR);
#ifdef ENABLE_PENDANT
	PyModule_AddIntConstant(poModule, "ARMOR_PENDANT", 				CItemData::ARMOR_PENDANT);
#endif	

	PyModule_AddIntConstant(poModule, "ITEM_APPLY_MAX_NUM",			CItemData::ITEM_APPLY_MAX_NUM);
	PyModule_AddIntConstant(poModule, "ITEM_SOCKET_MAX_NUM",		CItemData::ITEM_SOCKET_MAX_NUM);

	PyModule_AddIntConstant(poModule, "APPLY_NONE",					CItemData::APPLY_NONE);
	PyModule_AddIntConstant(poModule, "APPLY_STR",					CItemData::APPLY_STR);
	PyModule_AddIntConstant(poModule, "APPLY_DEX",					CItemData::APPLY_DEX);
	PyModule_AddIntConstant(poModule, "APPLY_CON",					CItemData::APPLY_CON);
	PyModule_AddIntConstant(poModule, "APPLY_INT",					CItemData::APPLY_INT);
	PyModule_AddIntConstant(poModule, "APPLY_MAX_HP",				CItemData::APPLY_MAX_HP);
	PyModule_AddIntConstant(poModule, "APPLY_MAX_SP",				CItemData::APPLY_MAX_SP);
	PyModule_AddIntConstant(poModule, "APPLY_HP_REGEN",				CItemData::APPLY_HP_REGEN);
	PyModule_AddIntConstant(poModule, "APPLY_SP_REGEN",				CItemData::APPLY_SP_REGEN);
	PyModule_AddIntConstant(poModule, "APPLY_DEF_GRADE_BONUS",		CItemData::APPLY_DEF_GRADE_BONUS);
	PyModule_AddIntConstant(poModule, "APPLY_ATT_GRADE_BONUS",		CItemData::APPLY_ATT_GRADE_BONUS);
	PyModule_AddIntConstant(poModule, "APPLY_ATT_SPEED",			CItemData::APPLY_ATT_SPEED);
	PyModule_AddIntConstant(poModule, "APPLY_MOV_SPEED",			CItemData::APPLY_MOV_SPEED);
	PyModule_AddIntConstant(poModule, "APPLY_CAST_SPEED",			CItemData::APPLY_CAST_SPEED);
	PyModule_AddIntConstant(poModule, "APPLY_MAGIC_ATT_GRADE",		CItemData::APPLY_MAGIC_ATT_GRADE);
	PyModule_AddIntConstant(poModule, "APPLY_MAGIC_DEF_GRADE",		CItemData::APPLY_MAGIC_DEF_GRADE);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL",				CItemData::APPLY_SKILL);
    PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_ANIMAL",		CItemData::APPLY_ATTBONUS_ANIMAL);
    PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_UNDEAD",		CItemData::APPLY_ATTBONUS_UNDEAD);
    PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_DEVIL", 		CItemData::APPLY_ATTBONUS_DEVIL);
    PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_HUMAN",		CItemData::APPLY_ATTBONUS_HUMAN);
    PyModule_AddIntConstant(poModule, "APPLY_BOW_DISTANCE", 		CItemData::APPLY_BOW_DISTANCE);
    PyModule_AddIntConstant(poModule, "APPLY_RESIST_BOW", 			CItemData::APPLY_RESIST_BOW);
    PyModule_AddIntConstant(poModule, "APPLY_RESIST_FIRE", 			CItemData::APPLY_RESIST_FIRE);
    PyModule_AddIntConstant(poModule, "APPLY_RESIST_ELEC", 			CItemData::APPLY_RESIST_ELEC);
    PyModule_AddIntConstant(poModule, "APPLY_RESIST_MAGIC", 		CItemData::APPLY_RESIST_MAGIC);
    PyModule_AddIntConstant(poModule, "APPLY_POISON_PCT",			CItemData::APPLY_POISON_PCT);
    PyModule_AddIntConstant(poModule, "APPLY_SLOW_PCT", 			CItemData::APPLY_SLOW_PCT);
    PyModule_AddIntConstant(poModule, "APPLY_STUN_PCT", 			CItemData::APPLY_STUN_PCT);
	PyModule_AddIntConstant(poModule, "APPLY_CRITICAL_PCT",			CItemData::APPLY_CRITICAL_PCT);			// n% 확률로 두배 타격
	PyModule_AddIntConstant(poModule, "APPLY_PENETRATE_PCT",		CItemData::APPLY_PENETRATE_PCT);		// n% 확률로 적의 방어력 무시
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_ORC",			CItemData::APPLY_ATTBONUS_ORC);			// 웅귀에게 n% 추가 데미지
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_MILGYO",		CItemData::APPLY_ATTBONUS_MILGYO);		// 밀교에게 n% 추가 데미지
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_UNDEAD",		CItemData::APPLY_ATTBONUS_UNDEAD);		// 시체에게 n% 추가 데미지
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_DEVIL",		CItemData::APPLY_ATTBONUS_DEVIL);		// 악마에게 n% 추가 데미지
	PyModule_AddIntConstant(poModule, "APPLY_STEAL_HP",				CItemData::APPLY_STEAL_HP);				// n% 확률로 타격의 10% 를 생명력으로 흡수
	PyModule_AddIntConstant(poModule, "APPLY_STEAL_SP",				CItemData::APPLY_STEAL_SP);				// n% 확률로 타격의 10% 를 정신력으로 흡수
	PyModule_AddIntConstant(poModule, "APPLY_MANA_BURN_PCT",		CItemData::APPLY_MANA_BURN_PCT);		// n% 확률로 상대의 마나를 깎는다
	PyModule_AddIntConstant(poModule, "APPLY_DAMAGE_SP_RECOVER",	CItemData::APPLY_DAMAGE_SP_RECOVER);	// n% 확률로 정신력 2 회복
	PyModule_AddIntConstant(poModule, "APPLY_BLOCK",				CItemData::APPLY_BLOCK);				// n% 확률로 물리공격 완벽 방어
	PyModule_AddIntConstant(poModule, "APPLY_DODGE",				CItemData::APPLY_DODGE);				// n% 확률로 물리공격 완벽 회피
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_SWORD",			CItemData::APPLY_RESIST_SWORD);			// 한손검에 의한 피해를 n% 감소
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_TWOHAND",		CItemData::APPLY_RESIST_TWOHAND);		// 양손검에 의한 피해를 n% 감소
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_DAGGER",		CItemData::APPLY_RESIST_DAGGER);		// 단도에 의한 피해를 n% 감소
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_BELL",			CItemData::APPLY_RESIST_BELL);			// 방울에 의한 피해를 n% 감소
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_FAN",			CItemData::APPLY_RESIST_FAN);			// 부채에 의한 피해를 n% 감소
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_WIND",			CItemData::APPLY_RESIST_WIND);			// 바람에 의한 피해를 n% 감소
	PyModule_AddIntConstant(poModule, "APPLY_REFLECT_MELEE",		CItemData::APPLY_REFLECT_MELEE);		// 근접 타격 n% 를 적에게 되돌린다
	PyModule_AddIntConstant(poModule, "APPLY_REFLECT_CURSE",		CItemData::APPLY_REFLECT_CURSE);		// 적이 나에게 저주 사용시 n% 확률로 되돌린다
	PyModule_AddIntConstant(poModule, "APPLY_POISON_REDUCE",		CItemData::APPLY_POISON_REDUCE);		// 독에 의한 데미지 감소
	PyModule_AddIntConstant(poModule, "APPLY_KILL_SP_RECOVER",		CItemData::APPLY_KILL_SP_RECOVER);		// 적을 죽였을때 n% 확률로 정신력 10 회복
	PyModule_AddIntConstant(poModule, "APPLY_EXP_DOUBLE_BONUS",		CItemData::APPLY_EXP_DOUBLE_BONUS);		// n% 확률로 경험치 획득량 2배
	PyModule_AddIntConstant(poModule, "APPLY_GOLD_DOUBLE_BONUS",	CItemData::APPLY_GOLD_DOUBLE_BONUS);	// n% 확률로 돈 획득량 2배
	PyModule_AddIntConstant(poModule, "APPLY_ITEM_DROP_BONUS",		CItemData::APPLY_ITEM_DROP_BONUS);		// n% 확률로 아이템 획득량 2배
	PyModule_AddIntConstant(poModule, "APPLY_POTION_BONUS",			CItemData::APPLY_POTION_BONUS);			// 물약 복용시 n% 만큼 성능 증대
	PyModule_AddIntConstant(poModule, "APPLY_KILL_HP_RECOVER",		CItemData::APPLY_KILL_HP_RECOVER);		// 죽일때마다 생명력 회복
	PyModule_AddIntConstant(poModule, "APPLY_IMMUNE_STUN",			CItemData::APPLY_IMMUNE_STUN);			// 기절 하지 않는다
	PyModule_AddIntConstant(poModule, "APPLY_IMMUNE_SLOW",			CItemData::APPLY_IMMUNE_SLOW);			// 느려지지 않는다
	PyModule_AddIntConstant(poModule, "APPLY_IMMUNE_FALL",			CItemData::APPLY_IMMUNE_FALL);			// 넘어지지 않는다
	PyModule_AddIntConstant(poModule, "APPLY_MAX_STAMINA",			CItemData::APPLY_MAX_STAMINA);			// 최대 스테미너 증가
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_WARRIOR",		CItemData::APPLY_ATT_BONUS_TO_WARRIOR);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_ASSASSIN",	CItemData::APPLY_ATT_BONUS_TO_ASSASSIN);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_SURA",		CItemData::APPLY_ATT_BONUS_TO_SURA);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_SHAMAN",		CItemData::APPLY_ATT_BONUS_TO_SHAMAN);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_MONSTER",		CItemData::APPLY_ATT_BONUS_TO_MONSTER);
	PyModule_AddIntConstant(poModule, "APPLY_MALL_ATTBONUS",		CItemData::APPLY_MALL_ATTBONUS);
	PyModule_AddIntConstant(poModule, "APPLY_MALL_DEFBONUS",		CItemData::APPLY_MALL_DEFBONUS);
	PyModule_AddIntConstant(poModule, "APPLY_MALL_EXPBONUS",		CItemData::APPLY_MALL_EXPBONUS);
	PyModule_AddIntConstant(poModule, "APPLY_MALL_ITEMBONUS",		CItemData::APPLY_MALL_ITEMBONUS);
	PyModule_AddIntConstant(poModule, "APPLY_MALL_GOLDBONUS",		CItemData::APPLY_MALL_GOLDBONUS);
	PyModule_AddIntConstant(poModule, "APPLY_MAX_HP_PCT",			CItemData::APPLY_MAX_HP_PCT);
	PyModule_AddIntConstant(poModule, "APPLY_MAX_SP_PCT",			CItemData::APPLY_MAX_SP_PCT);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_BONUS",		CItemData::APPLY_SKILL_DAMAGE_BONUS);
	PyModule_AddIntConstant(poModule, "APPLY_NORMAL_HIT_DAMAGE_BONUS",	CItemData::APPLY_NORMAL_HIT_DAMAGE_BONUS);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DEFEND_BONUS",		CItemData::APPLY_SKILL_DEFEND_BONUS);
	PyModule_AddIntConstant(poModule, "APPLY_NORMAL_HIT_DEFEND_BONUS",	CItemData::APPLY_NORMAL_HIT_DEFEND_BONUS);

	PyModule_AddIntConstant(poModule, "APPLY_PC_BANG_EXP_BONUS",	CItemData::APPLY_PC_BANG_EXP_BONUS);
	PyModule_AddIntConstant(poModule, "APPLY_PC_BANG_DROP_BONUS",	CItemData::APPLY_PC_BANG_DROP_BONUS);

	PyModule_AddIntConstant(poModule, "APPLY_RESIST_WARRIOR",	CItemData::APPLY_RESIST_WARRIOR );
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_ASSASSIN",	CItemData::APPLY_RESIST_ASSASSIN );
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_SURA",		CItemData::APPLY_RESIST_SURA );
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_SHAMAN",	CItemData::APPLY_RESIST_SHAMAN );
	PyModule_AddIntConstant(poModule, "APPLY_ENERGY",	CItemData::APPLY_ENERGY );		// 기력
	PyModule_AddIntConstant(poModule, "APPLY_COSTUME_ATTR_BONUS",	CItemData::APPLY_COSTUME_ATTR_BONUS );

	PyModule_AddIntConstant(poModule, "APPLY_MAGIC_ATTBONUS_PER",	CItemData::APPLY_MAGIC_ATTBONUS_PER );
	PyModule_AddIntConstant(poModule, "APPLY_MELEE_MAGIC_ATTBONUS_PER",	CItemData::APPLY_MELEE_MAGIC_ATTBONUS_PER );
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_ICE",	CItemData::APPLY_RESIST_ICE );
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_EARTH",	CItemData::APPLY_RESIST_EARTH );
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_DARK",	CItemData::APPLY_RESIST_DARK );
	PyModule_AddIntConstant(poModule, "APPLY_ANTI_CRITICAL_PCT",	CItemData::APPLY_ANTI_CRITICAL_PCT );
	PyModule_AddIntConstant(poModule, "APPLY_ANTI_PENETRATE_PCT",	CItemData::APPLY_ANTI_PENETRATE_PCT );
#ifdef ENABLE_SOULBIND_SYSTEM
	PyModule_AddIntConstant(poModule, "E_SEAL_DATE_DEFAULT_TIMESTAMP",		CItemData::SEAL_DATE_DEFAULT_TIMESTAMP);
	PyModule_AddIntConstant(poModule, "E_SEAL_DATE_UNLIMITED_TIMESTAMP",	CItemData::SEAL_DATE_UNLIMITED_TIMESTAMP);
#endif

#ifdef ENABLE_WOLFMAN_CHARACTER
	PyModule_AddIntConstant(poModule, "APPLY_BLEEDING_PCT",	CItemData::APPLY_BLEEDING_PCT );
	PyModule_AddIntConstant(poModule, "APPLY_BLEEDING_REDUCE",	CItemData::APPLY_BLEEDING_REDUCE );
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_WOLFMAN",	CItemData::APPLY_ATT_BONUS_TO_WOLFMAN );
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_WOLFMAN",	CItemData::APPLY_RESIST_WOLFMAN );
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_CLAW",	CItemData::APPLY_RESIST_CLAW );
#endif

#ifdef ENABLE_MAGIC_REDUCTION_SYSTEM
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_MAGIC_REDUCTION",	CItemData::APPLY_RESIST_MAGIC_REDUCTION);
#endif

#ifdef ENABLE_ELEMENT_ADD
	PyModule_AddIntConstant(poModule, "APPLY_ENCHANT_DARK", CItemData::APPLY_ENCHANT_DARK);
	PyModule_AddIntConstant(poModule, "APPLY_ENCHANT_EARTH", CItemData::APPLY_ENCHANT_EARTH);
	PyModule_AddIntConstant(poModule, "APPLY_ENCHANT_ELECT", CItemData::APPLY_ENCHANT_ELECT);
	PyModule_AddIntConstant(poModule, "APPLY_ENCHANT_FIRE", CItemData::APPLY_ENCHANT_FIRE);
	PyModule_AddIntConstant(poModule, "APPLY_ENCHANT_ICE", CItemData::APPLY_ENCHANT_ICE);
	PyModule_AddIntConstant(poModule, "APPLY_ENCHANT_WIND", CItemData::APPLY_ENCHANT_WIND);
#endif
#ifdef ENABLE_PENDANT
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_SWORD", CItemData::APPLY_ATTBONUS_SWORD);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_TWOHAND", CItemData::APPLY_ATTBONUS_TWOHAND);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_DAGGER", CItemData::APPLY_ATTBONUS_DAGGER);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_BELL", CItemData::APPLY_ATTBONUS_BELL);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_FAN", CItemData::APPLY_ATTBONUS_FAN);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_BOW", CItemData::APPLY_ATTBONUS_BOW);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_CLAW", CItemData::APPLY_ATTBONUS_CLAW);
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_HUMAN", CItemData::APPLY_RESIST_HUMAN);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_INSECT", CItemData::APPLY_ATTBONUS_INSECT);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_DESERT", CItemData::APPLY_ATTBONUS_DESERT);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_CZ", CItemData::APPLY_ATTBONUS_CZ);
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_MOUNT_FALL", CItemData::APPLY_RESIST_MOUNT_FALL);
#endif
#ifdef ENABLE_STONE_BONUS
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_STONE", CItemData::APPLY_ATTBONUS_STONE);
#endif
	// BUILD-COMPAT (mirror only): names the shipped python reads that this build did not add.
	PyModule_AddIntConstant(poModule, "APPLY_ACCEDRAIN_RATE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ALIGNMENT_DAMAGE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_DRAGON", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_MOON", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_MYSTERY_DUNGEON", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_PER_ANIMAL", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_PER_CZ", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_PER_DESERT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_PER_DEVIL", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_PER_HUMAN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_PER_INSECT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_PER_MILGYO", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_PER_MONSTER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_PER_ORC", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_PER_STONE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ATTBONUS_PER_UNDEAD", 0);
	PyModule_AddIntConstant(poModule, "APPLY_AUTO_PICKUP", 0);
	PyModule_AddIntConstant(poModule, "APPLY_BLOCK_PENETRATE_PCT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_CONFUSION_TO_MOB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_DAMAGE_HP_RECOVERY", 0);
	PyModule_AddIntConstant(poModule, "APPLY_DAMAGE_SP_RECOVERY", 0);
	PyModule_AddIntConstant(poModule, "APPLY_DISMOUNT_MOVE_SPEED_BONUS_PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ENCHANT_PER_DARK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ENCHANT_PER_EARTH", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ENCHANT_PER_ELECT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ENCHANT_PER_FIRE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ENCHANT_PER_ICE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_ENCHANT_PER_WIND", 0);
	PyModule_AddIntConstant(poModule, "APPLY_FIFTH_ATTRIBUTE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_FIRST_ATTRIBUTE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_FOURTH_ATTRIBUTE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_GLOVE_BASE_EFFECT_INCREASE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_AREA_ELEC_ATTACK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_AUTO_HP_RECOVERY", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_AUTO_SP_RECOVERY", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_ENCHANT_DARK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_ENCHANT_EARTH", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_ENCHANT_ELEC", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_ENCHANT_FIRE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_ENCHANT_ICE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_ENCHANT_WIND", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_RESIST_DARK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_RESIST_EARTH", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_RESIST_ELEC", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_RESIST_FIRE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_RESIST_ICE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_RESIST_WIND", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_SUNGMA_HP", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_SUNGMA_IMMUNE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_SUNGMA_MOVE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_BUFF_SUNGMA_STR", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_PCT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_STONE_ATTBONUS_STONE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_HIT_STONE_DEF_GRADE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_IMMUNE_BLEEDING100", 0);
	PyModule_AddIntConstant(poModule, "APPLY_IMMUNE_POISON100", 0);
	PyModule_AddIntConstant(poModule, "APPLY_KILL_BOSS_ITEM_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_MOB_HIT_MOB_AGGRESSIVE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_MONSTER_DEFEND_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_MORE_THEN_HP90_DAMAGE_REDUCE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_MOUNT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_MOUNT_MELEE_MAGIC_ATTBONUS_PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_MOUNT_NO_KNOCKBACK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_NORMAL_DAMAGE_GUARD", 0);
	PyModule_AddIntConstant(poModule, "APPLY_NORMAL_HIT_DAMAGE_BONUS_BOSS_OR_MORE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_NORMAL_HIT_DEFEND_BONUS_BOSS_OR_MORE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_NO_DEATH_AND_HP_RECOVERY30", 0);
	PyModule_AddIntConstant(poModule, "APPLY_NO_FALLEN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_RANDOM", 0);
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_PER_DARK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_PER_EARTH", 0);
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_PER_ELEC", 0);
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_PER_FIRE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_PER_HUMAN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_PER_ICE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_PER_MAGIC", 0);
	PyModule_AddIntConstant(poModule, "APPLY_RESIST_PER_WIND", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SECOND_ATTRIBUTE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_AMSEOP", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_BIPABU", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_BONUS_BOSS_OR_MORE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_BYEURAK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_CHAIN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_CHARYUN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_CHAYEOL", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_GEOMPUNG", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_GIGONGCHAM", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_GIGUNG", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_GONGDAB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_GUNGSIN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_GYOKSAN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_HWAJO", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_HWAYEOMPOK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_KWANKYEOK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_MAHWAN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_MARYUNG", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_NOEJEON", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_PABEOB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_PAERYONG", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_PALBANG", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_PASWAE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_SALPOONG", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_SAMYEON", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_SANGONG", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_SWAERYUNG", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_TANHWAN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_YEONSA", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_YONGBI", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DAMAGE_YONGKWON", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DEFEND_BONUS_BOSS_OR_MORE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DURATION_INCREASE_EUNHYUNG", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DURATION_INCREASE_GEOMKYUNG", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DURATION_INCREASE_GYEONGGONG", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SKILL_DURATION_INCREASE_JEOKRANG", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SUNGMA_HP", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SUNGMA_IMMUNE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SUNGMA_MOVE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SUNGMA_PER_HP", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SUNGMA_PER_IMMUNE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SUNGMA_PER_MOVE", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SUNGMA_PER_STR", 0);
	PyModule_AddIntConstant(poModule, "APPLY_SUNGMA_STR", 0);
	PyModule_AddIntConstant(poModule, "APPLY_THIRD_ATTRIBUTE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_AMSEOP_HP_ABSORB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_BIPABU_NEXT_COOLTIME_DECREASE_10PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_BIPABU_NEXT_COOLTIME_DECREASE_20PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_BYEURAK_HP_ABSORB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_CHAIN_HP_ABSORB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_CHARYUN_STUN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_CHAYEOL_CRITICAL_PCT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_CHAYEOL_HP_ABSORB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_CHEONGRANG_CASTING_SPEED", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_CHEONGRANG_MOV_SPEED", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_CHEONUN_NEXT_COOLTIME_DECREASE_PCT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_CHUNKEON_CASTING_SPEED", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_COOLTIME_DECREASE_ALL", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_FINISH_NEXT_COOLTIME_DECREASE_PCT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GEOMAGGWI_NEXT_COOLTIME_DECREASE_PCT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GEOMPUNG_NEXT_COOLTIME_DECREASE_10PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GEOMPUNG_NEXT_COOLTIME_DECREASE_20PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GICHEON_ATT_GRADE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GIGONGCHAM_STUN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GIGUNG_ATT_GRADE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GIHYEOL_ATT_GRADE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GONGDAB_KNOCKBACK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GONGDAB_STUN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GUNGSIN_NEXT_COOLTIME_DECREASE_10PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GUNGSIN_NEXT_COOLTIME_DECREASE_20PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GWIGEOM_DEF_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_GYOKSAN_KNOCKBACK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_HOSIN_DEF_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_HWAYEOMPOK_KNOCKBACK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_ILGWANGPYO_NEXT_COOLTIME_DECREASE_PCT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_ILIPUNGU_NEXT_COOLTIME_DECREASE_PCT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_JEOKRANG_DEF_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_JEONGEOP_ATT_GRADE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_JEUNGRYEOK_DEF_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_KWANKYEOK_KNOCKBACK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_KWANKYEOK_NEXT_COOLTIME_DECREASE_10PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_KWANKYEOK_NEXT_COOLTIME_DECREASE_20PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_MABEOBAGGWI_NEXT_COOLTIME_DECREASE_PCT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_MAHWAN_STUN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_MANASHILED_CASTING_SPEED", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_MARYUNG_NEXT_COOLTIME_DECREASE_10PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_MARYUNG_NEXT_COOLTIME_DECREASE_20PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_METEO_NEXT_COOLTIME_DECREASE_PCT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_MUYEONG_ATT_GRADE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_NOEGEOM_ATT_GRADE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_NOEJEON_NEXT_COOLTIME_DECREASE_10PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_NOEJEON_NEXT_COOLTIME_DECREASE_20PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_PABEOB_STUN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_PAERYONG_HP_ABSORB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_PALBANG_HP_ABSORB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_PASWAE_NEXT_COOLTIME_DECREASE_10PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_PASWAE_NEXT_COOLTIME_DECREASE_20PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_PASWAE_SP_ABSORB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_PUNGLOEPO_NEXT_COOLTIME_DECREASE_PCT", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_SALPOONG_NEXT_COOLTIME_DECREASE_10PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_SALPOONG_NEXT_COOLTIME_DECREASE_20PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_SAMYEON_NEXT_COOLTIME_DECREASE_10PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_SAMYEON_NEXT_COOLTIME_DECREASE_20PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_SAMYEON_STUN", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_SANGONG_ATT_GRADE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_SEOMJEON_KNOCKBACK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_SWAERYUNG_KNOCKBACK", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_TERROR_ATT_GRADE_BONUS", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_TUSOK_HP_ABSORB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_YEONSA_HP_ABSORB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_YONGBI_HP_ABSORB", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_YONGKWON_NEXT_COOLTIME_DECREASE_10PER", 0);
	PyModule_AddIntConstant(poModule, "APPLY_USE_SKILL_YONGKWON_NEXT_COOLTIME_DECREASE_20PER", 0);
	PyModule_AddIntConstant(poModule, "ARMOR_GLOVE", 0);
	PyModule_AddIntConstant(poModule, "AURA_GRADE_RADIANT", 0);
	PyModule_AddIntConstant(poModule, "AURA_REFINE_INFO_EVOLVE_PCT", 0);
	PyModule_AddIntConstant(poModule, "AURA_REFINE_INFO_LEVEL_MAX", 0);
	PyModule_AddIntConstant(poModule, "AURA_REFINE_INFO_MATERIAL_COUNT", 0);
	PyModule_AddIntConstant(poModule, "AURA_REFINE_INFO_MATERIAL_VNUM", 0);
	PyModule_AddIntConstant(poModule, "AURA_REFINE_INFO_NEED_EXP", 0);
	PyModule_AddIntConstant(poModule, "AURA_REFINE_INFO_NEED_GOLD", 0);
	PyModule_AddIntConstant(poModule, "AURA_REFINE_INFO_STEP", 0);
	PyModule_AddIntConstant(poModule, "BELT_INVENTORY_SLOT_HEIGHT", 0);
	PyModule_AddIntConstant(poModule, "BELT_INVENTORY_SLOT_WIDTH", 0);
	PyModule_AddIntConstant(poModule, "COSTUME_SLOT_AURA", 0);
	PyModule_AddIntConstant(poModule, "COSTUME_TYPE_AURA", 0);
	PyModule_AddIntConstant(poModule, "DS_SLOT1", 0);
	PyModule_AddIntConstant(poModule, "DS_SLOT2", 0);
	PyModule_AddIntConstant(poModule, "DS_SLOT3", 0);
	PyModule_AddIntConstant(poModule, "DS_SLOT4", 0);
	PyModule_AddIntConstant(poModule, "DS_SLOT5", 0);
	PyModule_AddIntConstant(poModule, "DS_SLOT6", 0);
	PyModule_AddIntConstant(poModule, "DS_SLOT7", 0);
	PyModule_AddIntConstant(poModule, "EQUIPMENT_GLOVE", 0);
	PyModule_AddIntConstant(poModule, "GUILD_SLOT_START_INDEX", 210);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_DESTROY", 0);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_ENCHANT", 0);
	PyModule_AddIntConstant(poModule, "ITEM_ANTIFLAG_REINFORCE", 0);
	PyModule_AddIntConstant(poModule, "ITEM_FLAG_APPLICABLE", 0);
	PyModule_AddIntConstant(poModule, "ITEM_FLAG_STACKABLE", 0);
	PyModule_AddIntConstant(poModule, "ITEM_SOCKET_ATK_MINMAX_RANDOM", 0);
	PyModule_AddIntConstant(poModule, "ITEM_SOCKET_AURA_DRAIN_ITEM_VNUM", 0);
	PyModule_AddIntConstant(poModule, "ITEM_SOCKET_AURA_LEVEL_VALUE", 0);
	PyModule_AddIntConstant(poModule, "ITEM_SOCKET_BELT_DEF_MINMAX_RANDOM", 0);
	PyModule_AddIntConstant(poModule, "ITEM_SOCKET_DEF_MINMAX_RANDOM", 0);
	PyModule_AddIntConstant(poModule, "ITEM_SOCKET_ELEMENTAL_STONE_INDEX", 0);
	PyModule_AddIntConstant(poModule, "ITEM_SOCKET_MTK_MINMAX_RANDOM", 0);
	PyModule_AddIntConstant(poModule, "ITEM_SOCKET_SUNGMA_STONE", 0);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_ALCHEMY", 0);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_GIFTBOX", 0);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_PET", 0);
	PyModule_AddIntConstant(poModule, "ITEM_TYPE_SKILLFORGET", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VALUE_MINMAX_RANDOM_DIVISION_VALUE", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_AURA_CLEAR", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_CATCH_KING_PACK", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_CATCH_KING_PIECE", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_GEM_CONVERTER", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_GEM_STONE", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_RUMI_CARD_PACK", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_RUMI_CARD_PIECE", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_SCROLL_OF_CORRECTION", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_SNOWFLAKE_STICK", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_SNOWFLAKE_STICK_EVENT_MOUNT", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_SNOWFLAKE_STICK_EVENT_PET", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_YUT_BOARD", 0);
	PyModule_AddIntConstant(poModule, "ITEM_VNUM_YUT_PIECE", 0);
	PyModule_AddIntConstant(poModule, "LIMIT_DURATION", 0);
	PyModule_AddIntConstant(poModule, "LIMIT_NEWWORLD_LEVEL", 0);
	PyModule_AddIntConstant(poModule, "MEDIUM_MOVE_ACCE_ATTR", 0);
	PyModule_AddIntConstant(poModule, "MEDIUM_MOVE_COSTUME_ATTR", 0);
	PyModule_AddIntConstant(poModule, "METIN_ELEMENTAL", 0);
	PyModule_AddIntConstant(poModule, "METIN_SUNGMA", 0);
	PyModule_AddIntConstant(poModule, "PET_EGG", 0);
	PyModule_AddIntConstant(poModule, "PET_PAY", 0);
	PyModule_AddIntConstant(poModule, "PET_UPBRINGING", 0);
	PyModule_AddIntConstant(poModule, "QUEST_GEM_BAG", 0);
	PyModule_AddIntConstant(poModule, "QUEST_PET_PAY", 0);
	PyModule_AddIntConstant(poModule, "REFINE_ELEMENT_MAX", 0);
	PyModule_AddIntConstant(poModule, "RESOURCE_AURA", 0);
	PyModule_AddIntConstant(poModule, "USE_CLEAN_SOCKET", 0);
	PyModule_AddIntConstant(poModule, "USE_GACHA", 0);
	PyModule_AddIntConstant(poModule, "USE_SELECT_BOX", 0);
	PyModule_AddIntConstant(poModule, "WEARABLE_GLOVE", 0);
}
