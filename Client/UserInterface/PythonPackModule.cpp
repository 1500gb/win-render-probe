#include "StdAfx.h"
#include "../eterPack/EterPackManager.h"
#include "../eterBase/tea.h"

// CHINA_CRYPT_KEY
DWORD g_adwEncryptKey[4];
DWORD g_adwDecryptKey[4];

#include "AccountConnector.h"

inline const BYTE* GetKey_20050304Myevan()
{
	volatile static DWORD s_adwKey[1938];

	volatile DWORD seed=1491971513;
	for (UINT i=0; i<BYTE(seed); i++)
	{
		seed^=2148941891;
		seed+=3592385981;
		s_adwKey[i]=seed;
	}

	return (const BYTE*)s_adwKey;
}

//#include <eterCrypt.h>

void CAccountConnector::__BuildClientKey_20050304Myevan()
{
	const BYTE * c_pszKey = GetKey_20050304Myevan();
	memcpy(g_adwEncryptKey, c_pszKey+157, 16);

	for (DWORD i = 0; i < 4; ++i)
		g_adwEncryptKey[i] = random();

	tea_encrypt((DWORD *) g_adwDecryptKey, (const DWORD *) g_adwEncryptKey, (const DWORD *) (c_pszKey+37), 16);
//	TEA_Encrypt((DWORD *) g_adwDecryptKey, (const DWORD *) g_adwEncryptKey, (const DWORD *) (c_pszKey+37), 16);
}
// END_OF_CHINA_CRYPT_KEY

PyObject * packExist(PyObject * poSelf, PyObject * poArgs)
{
	char * strFileName;

	if (!PyTuple_GetString(poArgs, 0, &strFileName))
		return Py_BuildException();

	return Py_BuildValue("i", CEterPackManager::Instance().isExist(strFileName)?1:0);
}

PyObject * packGet(PyObject * poSelf, PyObject * poArgs)
{
	char * strFileName;

	if (!PyTuple_GetString(poArgs, 0, &strFileName))
		return Py_BuildException();

	// 파이썬에서 읽어드리는 패킹 파일은 python 파일과 txt 파일에 한정한다
	const char* pcExt = strrchr(strFileName, '.');
	if (pcExt) // 확장자가 있고
	{
#ifdef ENABLE_PACK_GET_CHECK
		if ((stricmp(pcExt, ".py") == 0) ||
			(stricmp(pcExt, ".pyc") == 0) ||
			(stricmp(pcExt, ".txt") == 0))
#else
		if (1)
#endif
		{
			CMappedFile file;
			const void * pData = NULL;

			if (CEterPackManager::Instance().Get(file,strFileName,&pData))
				// PORT: "s#" MEANS "DECODE AS UTF-8" IN PYTHON 3.
				//
				// In Python 2 `str` was a byte sequence and this line simply
				// returned them. In Python 3 `str` is text, so `Py_BuildValue`
				// has to know IN WHAT ENCODING these bytes are - and it assumes
				// UTF-8, because that is the default answer.
				//
				// And this is not UTF-8 data. The game language files are in the CODE
				// PAGE given in `locale.cfg` (here 1252). Symptom:
				//
				//     UnicodeDecodeError: utf-8 codec cannot decode byte 0x91
				//
				// 0x91 is the left apostrophe in CP1252 - a byte that in UTF-8 has no
				// right to stand alone.
				//
				// So it decodes with THE page the client itself set at start,
				// and does not guess. `errors="replace"` instead of an error, because a single
				// unexpected byte in a language file is to give one question
				// mark, not to overturn the loading of the whole language.
				{
				char szEncoding[16];
				snprintf(szEncoding, sizeof(szEncoding), "cp%u",
						 LocaleService_GetCodePage());
				return PyUnicode_Decode(static_cast<const char*>(pData),
									  file.Size(), szEncoding, "replace");
				}
		}
	}

	return Py_BuildException();
}

void initpack()
{
	static PyMethodDef s_methods[] =
	{
		{ "Exist",		packExist,		METH_VARARGS },
		{ "Get",		packGet,		METH_VARARGS },
		{ NULL, NULL },
	};

	Py_InitModule("pack", s_methods);
}