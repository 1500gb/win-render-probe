/**
* Filename: PythonMallIconManager.h
* Author: Owsap
**/

#pragma once

#if defined(ENABLE_SHARED_PACK_CHANGE_MALL_ICON)
class CPythonMallIconManager : public CSingleton<CPythonMallIconManager>
{
	typedef std::map<int, std::vector<std::string>> MallIconMap;

public:
	CPythonMallIconManager();
	~CPythonMallIconManager();

	bool LoadList(const char* c_szFileName);
	void SetTaskBarHandler(PyObject* poHandler);

	void SetMallIcon(BYTE bFlag);
	void RefreshMallIcon();

private:
	PyObject* m_poTaskBarHandler;
	MallIconMap m_mapMallIcon;
	BYTE m_bCurrentFlag;
};
#endif
