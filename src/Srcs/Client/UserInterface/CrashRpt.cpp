#include "StdAfx.h"

#if defined(ENABLE_CRASHRPT)
#include "CrashRpt.h"
#include "resource.h"

extern LONG __stdcall EterExceptionFilterWrapper(_EXCEPTION_POINTERS* pExceptionInfo);

static std::string s_strCrashRptLangPath;

int CALLBACK crCallback(CR_CRASH_CALLBACK_INFO* pInfo)
{
	static volatile LONG s_lHandling = 0;
	if (InterlockedCompareExchange(&s_lHandling, 1, 0) != 0)
		return CR_CB_DODEFAULT;

	if (pInfo && pInfo->pExceptionInfo && pInfo->pExceptionInfo->pexcptrs)
	{
		EterExceptionFilterWrapper(pInfo->pExceptionInfo->pexcptrs);
	}

	crAddFile2("ErrorLog.txt", "ErrorLog.txt", "ErrorLog.txt", CR_AF_MAKE_FILE_COPY);

#if defined(__SYSERR_RENEWAL__)
	crAddFile2("syserr\\crash\\dxdiag_log.txt", "dxdiag_log.txt", "dxdiag_log.txt", CR_AF_MAKE_FILE_COPY);

	if (g_szSyserrFile[0] != '\0')
	{
		std::string strErrorPath = ".\\syserr\\";
		strErrorPath += g_szSyserrFile;

		crAddFile2(strErrorPath.c_str(), g_szSyserrFile, "syserr.txt", CR_AF_MAKE_FILE_COPY);
	}
#else
	crAddFile2("syserr.txt", "syserr.txt", "syserr.txt", CR_AF_MAKE_FILE_COPY);
#endif

	crAddScreenshot2(CR_AS_MAIN_WINDOW, 0);

	return CR_CB_DODEFAULT;
}

void crInitialize()
{
	CR_INSTALL_INFO info = { 0 };
	info.cb = sizeof(CR_INSTALL_INFO);

	info.pszAppName = ApplicationStringTable_GetStringz(IDS_APP_NAME, "APP_NAME");
	info.pszAppVersion = VER_FILE_VERSION_STR;

	s_strCrashRptLangPath = CR_PATH;
	s_strCrashRptLangPath += LocaleService_GetLocaleName();
	s_strCrashRptLangPath += ".ini";

	if (GetFileAttributes(s_strCrashRptLangPath.c_str()) == INVALID_FILE_ATTRIBUTES)
	{
		s_strCrashRptLangPath = CR_PATH "en.ini";
	}

	info.pszLangFilePath = s_strCrashRptLangPath.c_str();

	info.pszEmailSubject = CR_EMAIL_SUBJECT;
	info.pszEmailTo = CR_EMAIL_TO;
	info.pszUrl = CR_URL;

	info.uPriorities[CR_HTTP] = CR_PRIORITY_HTTP;
	info.uPriorities[CR_SMTP] = CR_PRIORITY_SMTP;
	info.uPriorities[CR_SMAPI] = CR_PRIORITY_SMAPI;

	info.dwFlags |= CR_INST_ALL_POSSIBLE_HANDLERS;
	info.dwFlags |= CR_INST_SEND_QUEUED_REPORTS;

#if defined(_DEBUG)
	info.dwFlags &= ~CR_INST_APP_RESTART;
#else
	info.dwFlags |= CR_INST_APP_RESTART;
	info.pszRestartCmdLine = "/restart";
#endif

	info.uMiniDumpType = CR_DUMP_TYPE;

	if (crInstall(&info) == 0)
	{
		crSetCrashCallback(crCallback, NULL);
	}
}
#endif
