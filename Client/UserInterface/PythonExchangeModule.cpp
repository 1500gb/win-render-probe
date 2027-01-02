#include "stdafx.h"
#include "PythonExchange.h"

PyObject * exchangeInitTrading(PyObject * poSelf, PyObject * poArgs)
{
	CPythonExchange::Instance().End();
	return Py_BuildNone();
}

PyObject * exchangeisTrading(PyObject * poSelf, PyObject * poArgs)
{
	return Py_BuildValue("i", CPythonExchange::Instance().isTrading());
}

PyObject * exchangeGetElkFromSelf(PyObject * poSelf, PyObject * poArgs)
{
	return Py_BuildValue("i", CPythonExchange::Instance().GetElkFromSelf());
}

PyObject * exchangeGetElkFromTarget(PyObject * poSelf, PyObject * poArgs)
{
	return Py_BuildValue("i", CPythonExchange::Instance().GetElkFromTarget());
}

#ifdef ENABLE_CHEQUE_SYSTEM
PyObject * exchangeGetChequeFromSelf(PyObject * poSelf, PyObject * poArgs)
{
	return Py_BuildValue("i", CPythonExchange::Instance().GetChequeFromSelf());
}

PyObject * exchangeGetChequeFromTarget(PyObject * poSelf, PyObject * poArgs)
{
	return Py_BuildValue("i", CPythonExchange::Instance().GetChequeFromTarget());
}
#endif

PyObject * exchangeGetAcceptFromSelf(PyObject * poSelf, PyObject * poArgs)
{
	return Py_BuildValue("i", CPythonExchange::Instance().GetAcceptFromSelf());
}

PyObject * exchangeGetAcceptFromTarget(PyObject * poSelf, PyObject * poArgs)
{
	return Py_BuildValue("i", CPythonExchange::Instance().GetAcceptFromTarget());
}

PyObject * exchangeGetItemVnumFromSelf(PyObject * poSelf, PyObject * poArgs)
{
	int pos;

	if (!PyTuple_GetInteger(poArgs, 0, &pos))
		return Py_BuildException();

	return Py_BuildValue("i", CPythonExchange::Instance().GetItemVnumFromSelf((char) pos));
}

PyObject * exchangeGetItemVnumFromTarget(PyObject * poTarget, PyObject * poArgs)
{
	int pos;

	if (!PyTuple_GetInteger(poArgs, 0, &pos))
		return Py_BuildException();

	return Py_BuildValue("i", CPythonExchange::Instance().GetItemVnumFromTarget((char) pos));
}

PyObject * exchangeGetItemCountFromSelf(PyObject * poSelf, PyObject * poArgs)
{
	int pos;

	if (!PyTuple_GetInteger(poArgs, 0, &pos))
		return Py_BuildException();

	return Py_BuildValue("i", CPythonExchange::Instance().GetItemCountFromSelf((char) pos));
}

PyObject * exchangeGetItemCountFromTarget(PyObject * poTarget, PyObject * poArgs)
{
	int pos;

	if (!PyTuple_GetInteger(poArgs, 0, &pos))
		return Py_BuildException();

	return Py_BuildValue("i", CPythonExchange::Instance().GetItemCountFromTarget((char) pos));
}

PyObject * exchangeGetNameFromSelf(PyObject * poTarget, PyObject * poArgs)
{
	return Py_BuildValue("s", CPythonExchange::Instance().GetNameFromSelf());
}

PyObject * exchangeGetNameFromTarget(PyObject * poTarget, PyObject * poArgs)
{
	return Py_BuildValue("s", CPythonExchange::Instance().GetNameFromTarget());
}

#ifdef ENABLE_LEVEL_IN_TRADE
PyObject * exchangeGetLevelFromSelf(PyObject * poTarget, PyObject * poArgs)
{
	return Py_BuildValue("I", CPythonExchange::Instance().GetLevelFromSelf());
}

PyObject * exchangeGetLevelFromTarget(PyObject * poTarget, PyObject * poArgs)
{
	return Py_BuildValue("I", CPythonExchange::Instance().GetLevelFromTarget());
}
#endif

PyObject * exchangeGetItemMetinSocketFromTarget(PyObject * poTarget, PyObject * poArgs)
{
	int pos;
	if (!PyTuple_GetInteger(poArgs, 0, &pos))
		return Py_BuildException();
	int iMetinSocketPos;
	if (!PyTuple_GetInteger(poArgs, 1, &iMetinSocketPos))
		return Py_BuildException();
	return Py_BuildValue("i", CPythonExchange::Instance().GetItemMetinSocketFromTarget(pos, iMetinSocketPos));
}

PyObject * exchangeGetItemMetinSocketFromSelf(PyObject * poTarget, PyObject * poArgs)
{
	int pos;
	if (!PyTuple_GetInteger(poArgs, 0, &pos))
		return Py_BuildException();
	int iMetinSocketPos;
	if (!PyTuple_GetInteger(poArgs, 1, &iMetinSocketPos))
		return Py_BuildException();
	return Py_BuildValue("i", CPythonExchange::Instance().GetItemMetinSocketFromSelf(pos, iMetinSocketPos));
}

PyObject * exchangeGetItemAttributeFromTarget(PyObject * poTarget, PyObject * poArgs)
{
	int pos;
	if (!PyTuple_GetInteger(poArgs, 0, &pos))
		return Py_BuildException();
	int iAttrSlotPos;
	if (!PyTuple_GetInteger(poArgs, 1, &iAttrSlotPos))
		return Py_BuildException();

	BYTE byType;
	short sValue;
	CPythonExchange::Instance().GetItemAttributeFromTarget(pos, iAttrSlotPos, &byType, &sValue);

	return Py_BuildValue("ii", byType, sValue);
}

PyObject * exchangeGetItemAttributeFromSelf(PyObject * poTarget, PyObject * poArgs)
{
	int pos;
	if (!PyTuple_GetInteger(poArgs, 0, &pos))
		return Py_BuildException();
	int iAttrSlotPos;
	if (!PyTuple_GetInteger(poArgs, 1, &iAttrSlotPos))
		return Py_BuildException();

	BYTE byType;
	short sValue;
	CPythonExchange::Instance().GetItemAttributeFromSelf(pos, iAttrSlotPos, &byType, &sValue);

	return Py_BuildValue("ii", byType, sValue);
}

PyObject * exchangeGetElkMode(PyObject * poTarget, PyObject * poArgs)
{
	return Py_BuildValue("b", CPythonExchange::Instance().GetElkMode());
}

PyObject * exchangeSetElkMode(PyObject * poTarget, PyObject * poArgs)
{
	int elk_mode;

	if (!PyTuple_GetInteger(poArgs, 0, &elk_mode))
		return Py_BuildException();

	CPythonExchange::Instance().SetElkMode(elk_mode ? true : false);
	return Py_BuildNone();
}

#ifdef ENABLE_CHANGELOOK_SYSTEM
PyObject * exchangeGetItemTransmutation(PyObject * poTarget, PyObject * poArgs)
{
	int iPos;
	if (!PyTuple_GetInteger(poArgs, 0, &iPos))
		return Py_BuildException();
	
	bool bSelf;
	if (!PyTuple_GetBoolean(poArgs, 1, &bSelf))
		return Py_BadArgument();
	
	return Py_BuildValue("i", CPythonExchange::Instance().GetItemTransmutation(iPos, bSelf));
}
#endif

// BUILD-COMPAT (mirror only): the shipped python calls these; log once and return None.
static PyObject* compat_exchange_GetChangeLookVnumFromSelf(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing exchange.GetChangeLookVnumFromSelf"); }
	Py_RETURN_NONE;
}
static PyObject* compat_exchange_GetChangeLookVnumFromTarget(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing exchange.GetChangeLookVnumFromTarget"); }
	Py_RETURN_NONE;
}
static PyObject* compat_exchange_GetItemApplyRandomFromSelf(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing exchange.GetItemApplyRandomFromSelf"); }
	Py_RETURN_NONE;
}
static PyObject* compat_exchange_GetItemApplyRandomFromTarget(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing exchange.GetItemApplyRandomFromTarget"); }
	Py_RETURN_NONE;
}
static PyObject* compat_exchange_GetItemRefineElementFromSelf(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing exchange.GetItemRefineElementFromSelf"); }
	Py_RETURN_NONE;
}
static PyObject* compat_exchange_GetItemRefineElementFromTarget(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing exchange.GetItemRefineElementFromTarget"); }
	Py_RETURN_NONE;
}
static PyObject* compat_exchange_GetItemSetValueFromSelf(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing exchange.GetItemSetValueFromSelf"); }
	Py_RETURN_NONE;
}
static PyObject* compat_exchange_GetItemSetValueFromTarget(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing exchange.GetItemSetValueFromTarget"); }
	Py_RETURN_NONE;
}

void initTrade()
{
	static PyMethodDef s_methods[] =
	{
		{"InitTrading",					exchangeInitTrading,				METH_VARARGS},
		{"isTrading",					exchangeisTrading,					METH_VARARGS},

		{"GetElkFromSelf",				exchangeGetElkFromSelf,				METH_VARARGS},
		{"GetElkFromTarget",			exchangeGetElkFromTarget,			METH_VARARGS},

#ifdef ENABLE_CHEQUE_SYSTEM
		{"GetChequeFromSelf",			exchangeGetChequeFromSelf,			METH_VARARGS},
		{"GetChequeFromTarget",			exchangeGetChequeFromTarget,		METH_VARARGS},
#endif		

		{"GetItemVnumFromSelf",			exchangeGetItemVnumFromSelf,		METH_VARARGS},
		{"GetItemVnumFromTarget",		exchangeGetItemVnumFromTarget,		METH_VARARGS},

		{"GetItemCountFromSelf",		exchangeGetItemCountFromSelf,		METH_VARARGS},
		{"GetItemCountFromTarget",		exchangeGetItemCountFromTarget,		METH_VARARGS},

		{"GetAcceptFromSelf",			exchangeGetAcceptFromSelf,			METH_VARARGS},
		{"GetAcceptFromTarget",			exchangeGetAcceptFromTarget,		METH_VARARGS},

		{"GetNameFromSelf",				exchangeGetNameFromSelf,			METH_VARARGS},
		{"GetNameFromTarget",			exchangeGetNameFromTarget,			METH_VARARGS},

#ifdef ENABLE_LEVEL_IN_TRADE
		{"GetLevelFromSelf",			exchangeGetLevelFromSelf,			METH_VARARGS},
		{"GetLevelFromTarget",			exchangeGetLevelFromTarget,			METH_VARARGS},
#endif

		{"GetItemMetinSocketFromTarget",	exchangeGetItemMetinSocketFromTarget,	METH_VARARGS},
		{"GetItemMetinSocketFromSelf",		exchangeGetItemMetinSocketFromSelf,		METH_VARARGS},

		{"GetItemAttributeFromTarget",	exchangeGetItemAttributeFromTarget,	METH_VARARGS},
		{"GetItemAttributeFromSelf",	exchangeGetItemAttributeFromSelf,	METH_VARARGS},

		{"GetElkMode",					exchangeGetElkMode,					METH_VARARGS},
		{"SetElkMode",					exchangeSetElkMode,					METH_VARARGS},

#ifdef ENABLE_CHANGELOOK_SYSTEM
		{"GetItemTransmutation",		exchangeGetItemTransmutation,		METH_VARARGS},
#endif	

		{ "GetChangeLookVnumFromSelf",	compat_exchange_GetChangeLookVnumFromSelf,	METH_VARARGS },
		{ "GetChangeLookVnumFromTarget",	compat_exchange_GetChangeLookVnumFromTarget,	METH_VARARGS },
		{ "GetItemApplyRandomFromSelf",	compat_exchange_GetItemApplyRandomFromSelf,	METH_VARARGS },
		{ "GetItemApplyRandomFromTarget",	compat_exchange_GetItemApplyRandomFromTarget,	METH_VARARGS },
		{ "GetItemRefineElementFromSelf",	compat_exchange_GetItemRefineElementFromSelf,	METH_VARARGS },
		{ "GetItemRefineElementFromTarget",	compat_exchange_GetItemRefineElementFromTarget,	METH_VARARGS },
		{ "GetItemSetValueFromSelf",	compat_exchange_GetItemSetValueFromSelf,	METH_VARARGS },
		{ "GetItemSetValueFromTarget",	compat_exchange_GetItemSetValueFromTarget,	METH_VARARGS },
		{NULL, NULL},
	};

	PyObject * poModule = Py_InitModule("exchange", s_methods);
	PyModule_AddIntConstant(poModule, "EXCHANGE_ITEM_MAX_NUM", CPythonExchange::EXCHANGE_ITEM_MAX_NUM);
}