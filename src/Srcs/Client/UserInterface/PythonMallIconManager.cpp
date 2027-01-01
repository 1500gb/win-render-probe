/**
* Filename: PythonMallIconManager.cpp
* Author: Owsap
**/

#include "StdAfx.h"

#if defined(ENABLE_SHARED_PACK_CHANGE_MALL_ICON)
#include "PythonMallIconManager.h"

CPythonMallIconManager::CPythonMallIconManager()
	: m_poTaskBarHandler(NULL), m_bCurrentFlag(0)
{
}

CPythonMallIconManager::~CPythonMallIconManager()
{
	m_poTaskBarHandler = NULL;
	m_bCurrentFlag = 0;
}

bool CPythonMallIconManager::LoadList(const char* c_szFileName)
{
	CTextFileLoader kTextFileLoader;
	if (!kTextFileLoader.Load(c_szFileName))
		return false;

	for (DWORD dwNodeIndex = 0; dwNodeIndex < kTextFileLoader.GetChildNodeCount(); ++dwNodeIndex)
	{
		if (!kTextFileLoader.SetChildNode(dwNodeIndex))
			continue;

		std::string stGroupName;
		if (!kTextFileLoader.GetCurrentNodeName(&stGroupName))
			continue;

		std::vector<CTokenVector>* pvecTokenVector = NULL;
		if (!kTextFileLoader.GetTokenVectorNew(&pvecTokenVector))
		{
			TraceError("[MALL_ICON] %s : 'Group %s' is empty.", c_szFileName, stGroupName.c_str());
			return false;
		}

		for (size_t i = 0; i < pvecTokenVector->size(); ++i)
		{
			const CTokenVector& rkTokenVector = pvecTokenVector->at(i);

			if (rkTokenVector.size() != 2)
			{
				TraceError("[MALL_ICON] %s : 'Group %s' is invalid column count.", c_szFileName, stGroupName.c_str());
				return false;
			}

			int iFlag = atoi(rkTokenVector[0].c_str());
			if (iFlag < 0)
			{
				TraceError("[MALL_ICON] %s : 'Group %s' flag must not become negative number.", c_szFileName, stGroupName.c_str());
				return false;
			}

			m_mapMallIcon[iFlag].push_back(rkTokenVector[1]);
		}
	}

	return true;
}

void CPythonMallIconManager::SetTaskBarHandler(PyObject* poHandler)
{
	m_poTaskBarHandler = poHandler;
}

void CPythonMallIconManager::SetMallIcon(BYTE bFlag)
{
	if (m_bCurrentFlag != bFlag)
	{
		m_bCurrentFlag = bFlag;
		RefreshMallIcon();
	}
}

void CPythonMallIconManager::RefreshMallIcon()
{
	if (!m_poTaskBarHandler)
		return;

	MallIconMap::iterator it = m_mapMallIcon.find(m_bCurrentFlag);
	if (it == m_mapMallIcon.end())
		return;

	const std::vector<std::string>& vecIcons = it->second;

	PyObject* poList = PyList_New(vecIcons.size());
	for (size_t i = 0; i < vecIcons.size(); ++i)
	{
#if defined(_DEBUG)
		Tracef("[MALL_ICON] %s\n", vecIcons[i].c_str());
#endif
		PyList_SetItem(poList, i, Py_BuildValue("s", vecIcons[i].c_str()));
	}

	// SwapMallIcon handler is implemented in uiTaskBar.py and it will change mall icon in taskbar.
	// TaskBar.SwapMallIcon(self, swap_icon_path)
	PyCallClassMemberFunc(m_poTaskBarHandler, "SwapMallIcon", Py_BuildValue("(O)", poList));
}

PyObject* mallIconSetHandler(PyObject* poSelf, PyObject* poArgs)
{
	PyObject* poHandler;
	if (!PyTuple_GetObject(poArgs, 0, &poHandler))
		return Py_BuildException();

	CPythonMallIconManager::Instance().SetTaskBarHandler(poHandler);
	return Py_BuildNone();
}

PyObject* mallIconClearTaskBarHandler(PyObject* poSelf, PyObject* poArgs)
{
	CPythonMallIconManager::Instance().SetTaskBarHandler(NULL);
	return Py_BuildNone();
}

PyObject* mallIconRefreshMallIcon(PyObject* poSelf, PyObject* poArgs)
{
	CPythonMallIconManager::Instance().RefreshMallIcon();
	return Py_BuildNone();
}

void initMallIcon()
{
	static PyMethodDef s_pyMethods[] =
	{
		{ "SetHandler", mallIconSetHandler, METH_VARARGS },
		{ "ClearTaskBarHandler", mallIconClearTaskBarHandler, METH_VARARGS },
		{ "RefreshMallIcon", mallIconRefreshMallIcon, METH_VARARGS },
		{ NULL, NULL, NULL },
	};

	PyObject* poModule = Py_InitModule("mallIcon", s_pyMethods);
}
#endif
