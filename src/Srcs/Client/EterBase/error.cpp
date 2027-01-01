#include "StdAfx.h"
#if defined(__SYSERR_RENEWAL__)
#	include "Debug.h"
#endif

FILE* fException;

BOOL CALLBACK EnumerateLoadedModulesProc(PCSTR ModuleName, ULONG ModuleBase, ULONG ModuleSize, PVOID UserContext)
{
	DWORD offset = *((DWORD*)UserContext);

	if (offset >= ModuleBase && offset <= ModuleBase + ModuleSize)
	{
		fprintf(fException, "%s", ModuleName);
		return FALSE;
	}
	else
		return TRUE;
}

LONG __stdcall EterExceptionFilter(_EXCEPTION_POINTERS* pExceptionInfo)
{
	HANDLE hProcess = GetCurrentProcess();
	HANDLE hThread = GetCurrentThread();

	fException = fopen("ErrorLog.txt", "wt");
	if (fException)
	{
		HMODULE hModule = GetModuleHandle(NULL);
		TCHAR szModuleName[256];
		GetModuleFileName(hModule, szModuleName, sizeof(szModuleName));
		time_t tModuleTime = (time_t)GetTimestampForLoadedLibrary(hModule);

		fprintf(fException, "Module Name: %s\n", szModuleName);
		fprintf(fException, "Time Stamp: 0x%08x - %s\n", tModuleTime, ctime(&tModuleTime));
		fprintf(fException, "\n");
		fprintf(fException, "Exception Type: 0x%08x\n", pExceptionInfo->ExceptionRecord->ExceptionCode);
		fprintf(fException, "\n");

		CONTEXT rContext = *pExceptionInfo->ContextRecord;
		fprintf(fException, "eax: 0x%08x\tebx: 0x%08x\n", rContext.Eax, rContext.Ebx);
		fprintf(fException, "ecx: 0x%08x\tedx: 0x%08x\n", rContext.Ecx, rContext.Edx);
		fprintf(fException, "esi: 0x%08x\tedi: 0x%08x\n", rContext.Esi, rContext.Edi);
		fprintf(fException, "ebp: 0x%08x\tesp: 0x%08x\n", rContext.Ebp, rContext.Esp);
		fprintf(fException, "\n");

		STACKFRAME StackFrame = { 0, };
		StackFrame.AddrPC.Offset = rContext.Eip;
		StackFrame.AddrPC.Mode = AddrModeFlat; // EIP
		StackFrame.AddrStack.Offset = rContext.Esp;
		StackFrame.AddrStack.Mode = AddrModeFlat; // EBP
		StackFrame.AddrFrame.Offset = rContext.Ebp;
		StackFrame.AddrFrame.Mode = AddrModeFlat; // ESP

		for (int i = 0; i < 512 && StackFrame.AddrPC.Offset; ++i)
		{
			if (StackWalk(IMAGE_FILE_MACHINE_I386, hProcess, hThread, &StackFrame, &rContext, NULL, NULL, NULL, NULL) != FALSE)
			{
				fprintf(fException, "0x%08x\t", StackFrame.AddrPC.Offset);
				EnumerateLoadedModules(hProcess, (PENUMLOADED_MODULES_CALLBACK)EnumerateLoadedModulesProc, &StackFrame.AddrPC.Offset);
				fprintf(fException, "\n");
			}
			else
			{
				break;
			}
		}

		fprintf(fException, "\n");
		fflush(fException);

		fclose(fException);
		fException = NULL;

#if defined(__SYSERR_RENEWAL__)
		std::string strSyserrDir = ".\\syserr\\";
		std::string strCrashDir = strSyserrDir + "crash\\";

		std::string strCrashFile = strCrashDir + g_szSyserrFile;
		std::string strErrorFile = strSyserrDir + g_szSyserrFile;

		CopyFile(strErrorFile.c_str(), strCrashFile.c_str(), FALSE);

		STARTUPINFO StartupInfo = { sizeof(StartupInfo) };
		PROCESS_INFORMATION ProcessInfo = { 0 };
		if (CreateProcess(NULL, (LPSTR)"dxdiag -t syserr\\crash\\dxdiag_log.txt", NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &StartupInfo, &ProcessInfo))
		{
			CloseHandle(ProcessInfo.hProcess);
			CloseHandle(ProcessInfo.hThread);
		}
#endif

#if !defined(ENABLE_CRASHRPT)
		WinExec("errorlog.exe", SW_SHOW);
#endif
	}

#if defined(ENABLE_CRASHRPT)
	return EXCEPTION_CONTINUE_SEARCH;
#else
	return EXCEPTION_EXECUTE_HANDLER;
#endif
}

void SetEterExceptionHandler()
{
#if !defined(ENABLE_CRASHRPT)
	SetUnhandledExceptionFilter(EterExceptionFilter);
#endif
}

#if defined(ENABLE_CRASHRPT)
LONG __stdcall EterExceptionFilterWrapper(_EXCEPTION_POINTERS* pExceptionInfo)
{
	return EterExceptionFilter(pExceptionInfo);
}
#endif
