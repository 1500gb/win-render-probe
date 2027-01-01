#include "StdAfx.h"
#include "PythonApplication.h"
#include "ProcessScanner.h"
#include "PythonExceptionSender.h"
#include "resource.h"
#include "Version.h"

#if defined(_DEBUG)
//#include <crtdbg.h>
#endif

#include "../EterPack/EterPackManager.h"
#include "../EterLib/Util.h"
#include "../CWebBrowser/CWebBrowser.h"
#include "../EterBase/CPostIt.h"

#include "CheckLatestFiles.h"

#if defined(_CYTHON)
#	include "PythonrootlibManager.h"
#endif

extern "C"
{
	extern int _fltused;
	volatile int _AVOID_FLOATING_POINT_LIBRARY_BUG = _fltused;

	// NOTE : Trick AMD and Nvidia drivers to use the most powerful GPU instead
	// of a lower-performance (such as integrated) GPU.
	__declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
	__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;

};
extern "C" { FILE __iob_func[3] = { *stdin, *stdout, *stderr }; }

#pragma comment(linker, "/NODEFAULTLIB:libci.lib")

#pragma comment(lib, "version.lib")
#pragma comment(lib, "python27.lib")
#pragma comment(lib, "imagehlp.lib")
#pragma comment(lib, "devil.lib")
#pragma comment(lib, "granny2.lib")
#pragma comment(lib, "mss32.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "imm32.lib")
#pragma comment(lib, "oldnames.lib")
#pragma comment(lib, "SpeedTreeRT.lib")
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "strmiids.lib")
#pragma comment(lib, "ddraw.lib")
#pragma comment(lib, "dmoguids.lib")
//#pragma comment(lib, "wsock32.lib")

#include <stdlib.h>
#include <cryptopp/cryptoppLibLink.h>
#if defined(ENABLE_DISCORD_RPC)
#	include <discord_rpc.h>
#endif
#if defined(ENABLE_CRASHRPT)
#	include "CrashRpt.h"
#endif

bool __IS_TEST_SERVER_MODE__ = false;

extern bool SetDefaultCodePage(DWORD codePage);

char gs_szErrorString[512] = "";

void ApplicationSetErrorString(const char* szErrorString)
{
	strcpy(gs_szErrorString, szErrorString);
}

struct ApplicationStringTable
{
	HINSTANCE m_hInstance;
	std::map<DWORD, std::string> m_kMap_dwID_stLocale;
} gs_kAppStrTable;

void ApplicationStringTable_Initialize(HINSTANCE hInstance)
{
	gs_kAppStrTable.m_hInstance = hInstance;
}

const std::string& ApplicationStringTable_GetString(DWORD dwID, LPCSTR szKey)
{
	char szBuffer[512];
	char szIniFileName[256];
	char szLocale[256];

	::GetCurrentDirectory(sizeof(szIniFileName), szIniFileName);
	if (szIniFileName[lstrlen(szIniFileName) - 1] != '\\')
		strcat(szIniFileName, "\\");
	strcat(szIniFileName, "metin2client.dat");

	strcpy(szLocale, LocaleService_GetLocalePath());
	if (strnicmp(szLocale, "locale/", strlen("locale/")) == 0)
		strcpy(szLocale, LocaleService_GetLocalePath() + strlen("locale/"));
	::GetPrivateProfileString(szLocale, szKey, NULL, szBuffer, sizeof(szBuffer) - 1, szIniFileName);
	if (szBuffer[0] == '\0')
		LoadString(gs_kAppStrTable.m_hInstance, dwID, szBuffer, sizeof(szBuffer) - 1);
	if (szBuffer[0] == '\0')
		::GetPrivateProfileString("en", szKey, NULL, szBuffer, sizeof(szBuffer) - 1, szIniFileName);
	if (szBuffer[0] == '\0')
		strcpy(szBuffer, szKey);

	std::string& rstLocale = gs_kAppStrTable.m_kMap_dwID_stLocale[dwID];
	rstLocale = szBuffer;

	return rstLocale;
}

const std::string& ApplicationStringTable_GetString(DWORD dwID)
{
	char szBuffer[512];

	LoadString(gs_kAppStrTable.m_hInstance, dwID, szBuffer, sizeof(szBuffer) - 1);
	std::string& rstLocale = gs_kAppStrTable.m_kMap_dwID_stLocale[dwID];
	rstLocale = szBuffer;

	return rstLocale;
}

const char* ApplicationStringTable_GetStringz(DWORD dwID, LPCSTR szKey)
{
	return ApplicationStringTable_GetString(dwID, szKey).c_str();
}

const char* ApplicationStringTable_GetStringz(DWORD dwID)
{
	return ApplicationStringTable_GetString(dwID).c_str();
}

static struct SPythonLibraryFileList
{
	const char* szFileName;
	DWORD dwCRC32;
} s_astPythonLibraryFileList[] = {
	{ "lib\\UserDict.pyc", 1431875928 },
	{ "lib\\__future__.pyc", 2857792867 },
	{ "lib\\_abcoll.pyc", 2365844594 },
	{ "lib\\_locale.pyc", 4114662314 },
	{ "lib\\_weakrefset.pyc", 1576811346 },
	{ "lib\\abc.pyc", 3834771731 },
	{ "lib\\bisect.pyc", 3116899751 },
	{ "lib\\codecs.pyc", 2928014693 },
	{ "lib\\collections.pyc", 385366131 },
	{ "lib\\copy.pyc", 1091298715 },
	{ "lib\\copy_reg.pyc", 536292604 },
	{ "lib\\encodings", 0 },
	{ "lib\\encodings\\__init__.pyc", 2926961588 },
	{ "lib\\encodings\\aliases.pyc", 3888310600 },
	{ "lib\\encodings\\cp949.pyc", 1824094431 },
	{ "lib\\fnmatch.pyc", 4270526278 },
	{ "lib\\functools.pyc", 3257285433 },
	{ "lib\\genericpath.pyc", 1652596334 },
	{ "lib\\heapq.pyc", 2948659214 },
	{ "lib\\keyword.pyc", 2178546341 },
	{ "lib\\linecache.pyc", 4048207604 },
	{ "lib\\locale.pyc", 4114662314 },
	{ "lib\\ntpath.pyc", 2765879465 },
	{ "lib\\os.pyc", 911432770 },
	{ "lib\\pyexpat.pyd", 2778492911 },
	{ "lib\\re.pyc", 1671609387 },
	{ "lib\\shutil.pyc", 1873281015 },
	{ "lib\\site.pyc", 3897044925 },
	{ "lib\\sre_compile.pyc", 1620746411 },
	{ "lib\\sre_constants.pyc", 3900811275 },
	{ "lib\\sre_parse.pyc", 1459430047 },
	{ "lib\\stat.pyc", 1375966108 },
	{ "lib\\string.pyc", 648740690 },
	{ "lib\\sysconfig.pyc", 1529083148 },
	{ "lib\\traceback.pyc", 3768933732 },
	{ "lib\\types.pyc", 920695307 },
	{ "lib\\warnings.pyc", 3752454002 },
	{ "lib\\weakref.pyc", 2124701469 },
	{ "lib\\xml", 0 },
	{ "lib\\xml\\__init__.pyc", 3531597556 },
	{ "lib\\xml\\dom", 0 },
	{ "lib\\xml\\dom\\__init__.pyc", 343751384 },
	{ "lib\\xml\\dom\\domreg.pyc", 2127674645 },
	{ "lib\\xml\\dom\\expatbuilder.pyc", 316034696 },
	{ "lib\\xml\\dom\\minicompat.pyc", 747596376 },
	{ "lib\\xml\\dom\\minidom.pyc", 1543233763 },
	{ "lib\\xml\\dom\\nodefilter.pyc", 3805409468 },
	{ "lib\\xml\\dom\\xmlbuilder.pyc", 4118801318 },
	{ "lib\\xml\\parsers", 0 },
	{ "lib\\xml\\parsers\\__init__.pyc", 1691127318 },
	{ "lib\\xml\\parsers\\expat.pyc", 2425747752 },
};

bool CheckPythonLibraryFilenames()
{
	for (size_t i = 0; i < _countof(s_astPythonLibraryFileList); ++i)
	{
		const std::string& c_rstFileName = s_astPythonLibraryFileList[i].szFileName;

		if (_access(c_rstFileName.c_str(), 0) != 0)
			return false;

		if (GetFileCRC32(c_rstFileName.c_str()) != s_astPythonLibraryFileList[i].dwCRC32)
			return false;

		MoveFile(c_rstFileName.c_str(), c_rstFileName.c_str());
	}

	return true;
}

void __ErrorPythonLibraryIsNotExist()
{
	LogBoxf("FATAL ERROR!! Python Library file not exist!");
}

////////////////////////////////////////////

int Setup(LPSTR lpCmdLine); // Internal function forward

#if defined(DISABLE_INDEX_FILE)
bool PackInitialize(const char* c_pszFolder)
{
	std::vector<std::vector<std::string>> vIndex
	{
		{ "path/", "patch" },
		{ "bgm/", "bgm" },
		{ "icon/", "icon" },
		{ "locale/", "locale" },
		{ "map/", "map" },
		{ "property/", "property" },
		{ "season1/", "season1" },
		//{ "season2/", "season2" },
		{ "shared/", "shared" },
		{ "sound/", "sound" },
		{ "textureset/", "textureset" },
		{ "uiscript/", "uiscript" },
		{ "d:/ymir work/effect/", "effect" },
		{ "d:/ymir work/environment/", "environment" },
		{ "d:/ymir work/guild/", "guild" },
		{ "d:/ymir work/item/", "item" },
		{ "d:/ymir work/monster/", "monster" },
		{ "d:/ymir work/monster2/", "monster2" },
		{ "d:/ymir work/npc/", "npc" },
		{ "d:/ymir work/npc2/", "npc2" },
		{ "d:/ymir work/npc_mount/", "npc" },
		{ "d:/ymir work/npc_pet/", "npc" },
		{ "d:/ymir work/pc/", "pc" },
		{ "d:/ymir work/pc2/", "pc2" },
		{ "d:/ymir work/pc3/", "pc3" },
		{ "d:/ymir work/special/", "environment" },
		{ "d:/ymir work/terrainmaps/", "environment" },
		{ "d:/ymir work/tree/", "environment" },
		{ "d:/ymir work/ui/", "ui" },
		{ "d:/ymir work/uiloading/", "ui" },
		{ "d:/ymir work/zone/", "environment" },
	};

	if (_access(c_pszFolder, 0) != 0)
		return true;

	std::string stFolder(c_pszFolder);
	stFolder += "/";

	const bool bPackFirst = true;

#if !defined(_DEBUG)
	CTextFileLoader::SetCacheMode();
#endif

#if defined(USE_RELATIVE_PATH)
	CEterPackManager::Instance().SetRelativePathMode();
#endif
	CEterPackManager::Instance().SetCacheMode();
	CEterPackManager::Instance().SetSearchMode(bPackFirst);

	CSoundData::SetPackMode(); // Miles 파일 콜백을 셋팅

	std::string strPackName;
	//std::string strTexCachePackName;

	for (const TTokenVector& rkToken : vIndex)
	{
		const std::string& c_rstFolder = rkToken[0];
		const std::string& c_rstName = rkToken[1];

		strPackName = stFolder + c_rstName;
		//strTexCachePackName = strPackName + "_texcache";

		CEterPackManager::Instance().RegisterPack(strPackName.c_str(), c_rstFolder.c_str());
		//CEterPackManager::Instance().RegisterPack(strTexCachePackName.c_str(), c_rstFolder.c_str());
	}

	CEterPackManager::Instance().RegisterRootPack((stFolder + std::string("root")).c_str());

	return true;
}
#else
bool PackInitialize(const char* c_pszFolder)
{
	if (_access(c_pszFolder, 0) != 0)
		return true;

	std::string stFolder(c_pszFolder);
	stFolder += "/";

	std::string stFileName(stFolder);
	stFileName += "Index";

	CMappedFile file;
	LPCVOID pvData;

	if (!file.Create(stFileName.c_str(), &pvData, 0, 0))
	{
		LogBoxf("FATAL ERROR! File not exist: %s", stFileName.c_str());
		TraceError("FATAL ERROR! File not exist: %s", stFileName.c_str());
		return true;
	}

	CMemoryTextFileLoader TextLoader;
	TextLoader.Bind(file.Size(), pvData);

	bool bPackFirst = true;

	const std::string& strPackType = TextLoader.GetLineString(0);

	if (strPackType.compare("FILE") && strPackType.compare("PACK"))
	{
		TraceError("Pack/Index has invalid syntax. First line must be 'PACK' or 'FILE'");
		return false;
	}

#ifdef _DISTRIBUTE
	Tracef("알림: 팩 모드입니다.\n");

	/*
	if (0 == strPackType.compare("FILE"))
	{
		bPackFirst = FALSE;
		Tracef("알림: 파일 모드입니다.\n");
	}
	else
	{
		Tracef("알림: 팩 모드입니다.\n");
	}
	*/
#else
	bPackFirst = false;
	Tracef("알림: 파일 모드입니다.\n");
#endif

	CTextFileLoader::SetCacheMode();
#if defined(USE_RELATIVE_PATH)
	CEterPackManager::Instance().SetRelativePathMode();
#endif
	CEterPackManager::Instance().SetCacheMode();
	CEterPackManager::Instance().SetSearchMode(bPackFirst);

	CSoundData::SetPackMode(); // Miles 파일 콜백을 셋팅

	std::string strPackName, strTexCachePackName;
	for (DWORD i = 1; i < TextLoader.GetLineCount() - 1; i += 2)
	{
		const std::string& c_rstFolder = TextLoader.GetLineString(i);
		const std::string& c_rstName = TextLoader.GetLineString(i + 1);

		strPackName = stFolder + c_rstName;
		strTexCachePackName = strPackName + "_texcache";

		CEterPackManager::Instance().RegisterPack(strPackName.c_str(), c_rstFolder.c_str());
		CEterPackManager::Instance().RegisterPack(strTexCachePackName.c_str(), c_rstFolder.c_str());
	}

	CEterPackManager::Instance().RegisterRootPack((stFolder + std::string("root")).c_str());

	return true;
}
#endif

bool RunMainScript(CPythonLauncher& pyLauncher, const char* lpCmdLine)
{
	initpack();
	initdbg();
	initime();
	initgrp();
	initgrpImage();
	initgrpText();
	initwndMgr();
	/////////////////////////////////////////////
	initudp();
	initapp();
#if defined(_CYTHON)
	initsystemSetting();
#else
	initsystem();
#endif
	initchr();
	initchrmgr();
	initPlayer();
	initItem();
	initNonPlayer();
	initTrade();
	initChat();
	initTextTail();
	initnet();
	initMiniMap();
	initProfiler();
	initEvent();
	initeffect();
	initfly();
	initsnd();
	initeventmgr();
	initshop();
	initskill();
	initquest();
	initBackground();
	initMessenger();
#if defined(ENABLE_MAILBOX)
	initmail();
#endif
	initsafebox();
	initguild();
#if defined(ENABLE_GUILDRENEWAL_SYSTEM)
	initguildbank();
#endif
	initServerStateChecker();
#if defined(_CYTHON)
	initrootlibManager();
#endif
#if defined(ENABLE_RANKING_SYSTEM)
	initranking();
#endif
#if defined(ENABLE_EVENT_BANNER)
	initInGameEventSystem();
#endif
#if defined(ENABLE_STATUS_EFFECT_SHOWER)
	initStatusEffectManager();
#endif
#if defined(ENABLE_SELECT_REWARD_BOX)
	initSelectRewardBox();
#endif
#if defined(ENABLE_SHARED_PACK_CHANGE_MALL_ICON)
	initMallIcon();
#endif

#define __BUILT_IN__
#if defined(__BUILT_IN__)
		PyObject* builtins = PyImport_ImportModule("__builtin__");

	// RegisterDebugFlag
#ifdef _DEBUG
	PyModule_AddIntConstant(builtins, "__DEBUG__", 1);
#else
	PyModule_AddIntConstant(builtins, "__DEBUG__", 0);
#endif

	// RegisterCythonFlag
#if defined(_CYTHON)
	PyModule_AddIntConstant(builtins, "__USE_CYTHON__", 1);
#else
	PyModule_AddIntConstant(builtins, "__USE_CYTHON__", 0);
#endif
#else
		// RegisterDebugFlag
	{
		std::string stRegisterDebugFlag;

#ifdef _DEBUG
		stRegisterDebugFlag = "__DEBUG__ = 1";
#else
		stRegisterDebugFlag = "__DEBUG__ = 0";
#endif

		if (!pyLauncher.RunLine(stRegisterDebugFlag.c_str()))
		{
			TraceError("RegisterDebugFlag Error");
			return false;
		}
	}
#endif

	// RegisterCommandLine
	{
		std::string stRegisterCmdLine;

		const char* loginMark = "-cs";
		const char* loginMark_NonEncode = "-ncs";
		const char* seperator = " ";

		std::string stCmdLine;
		const int CmdSize = 3;
		std::vector<std::string> stVec;
		SplitLine(lpCmdLine, seperator, &stVec);
		if (CmdSize == stVec.size() && stVec[0] == loginMark)
		{
			char buf[MAX_PATH]; // TODO 아래 함수 string 형태로 수정
			base64_decode(stVec[2].c_str(), buf);
			stVec[2] = buf;
			string_join(seperator, stVec, &stCmdLine);
		}
		else if (CmdSize <= stVec.size() && stVec[0] == loginMark_NonEncode)
		{
			stVec[0] = loginMark;
			string_join(" ", stVec, &stCmdLine);
		}
		else
			stCmdLine = lpCmdLine;

#if defined(_CYTHON)
		PyModule_AddStringConstant(builtins, "__COMMAND_LINE__", stCmdLine.c_str());
#else
		stRegisterCmdLine = "__COMMAND_LINE__ = ";
		stRegisterCmdLine += '"';
		stRegisterCmdLine += stCmdLine;
		stRegisterCmdLine += '"';

		const CHAR* c_szRegisterCmdLine = stRegisterCmdLine.c_str();
		if (!pyLauncher.RunLine(c_szRegisterCmdLine))
		{
			TraceError("RegisterCommandLine Error");
			return false;
		}
#endif
	}
	{
		std::vector<std::string> stVec;
		SplitLine(lpCmdLine, " ", &stVec);

		if (stVec.size() != 0 && "--pause-before-create-window" == stVec[0])
		{
			system("pause");
		}

#if defined(_CYTHON)
		if (!pyLauncher.RunLine("import rootlib\nrootlib.moduleImport('system')"))
#else
		if (!pyLauncher.RunFile("system.py"))
#endif
		{
			TraceError("RunMain Error");
			return false;
		}
	}

	return true;
}

bool Main(HINSTANCE hInstance, LPSTR lpCmdLine)
{
#ifdef LOCALE_SERVICE_YMIR
	extern bool g_isScreenShotKey;
	g_isScreenShotKey = true;
#endif

	DWORD dwRandSeed = time(NULL) + DWORD(GetCurrentProcess());
	srandom(dwRandSeed);
	srand(random());

	SetLogLevel(1);

#ifdef LOCALE_SERVICE_VIETNAM_MILD
	extern BOOL USE_VIETNAM_CONVERT_WEAPON_VNUM;
	USE_VIETNAM_CONVERT_WEAPON_VNUM = true;
#endif

	if (_access("perf_game_update.txt", 0) == 0)
	{
		DeleteFile("perf_game_update.txt");
	}

	if (_access("newpatch.exe", 0) == 0)
	{
		system("patchupdater.exe");
		return false;
	}

	// DevIL
	ilInit();

	if (!Setup(lpCmdLine))
		return false;

#if defined(_DEBUG)
#	if defined(ENABLE_CONSOLE_WINDOW)
	OpenConsoleWindow();
#	endif
	OpenLogFile(true); // true == uses syserr.txt and log.txt
#else
	OpenLogFile(false); // false == uses syserr.txt only
#endif

	static CLZO lzo;
	static CEterPackManager EterPackManager;

	if (!PackInitialize("pack"))
	{
		LogBox("Pack Initialization failed. Check log.txt file..");
		return false;
	}

	if (LocaleService_LoadGlobal(hInstance))
		SetDefaultCodePage(LocaleService_GetCodePage());

	CPythonApplication* app = new CPythonApplication;
	app->Initialize(hInstance);

	bool ret = false;
	{
		CPythonLauncher pyLauncher;
		CPythonExceptionSender pyExceptionSender;
		SetExceptionSender(&pyExceptionSender);

		if (pyLauncher.Create())
		{
			ret = RunMainScript(pyLauncher, lpCmdLine); // 게임 실행중엔 함수가 끝나지 않는다.
		}

		//ProcessScanner_ReleaseQuitEvent();

		// 게임 종료시.
		app->Clear();

		timeEndPeriod(1);
		pyLauncher.Clear();
	}

	app->Destroy();
	delete app;

	return ret;
}

HANDLE CreateMetin2GameMutex()
{
	SECURITY_ATTRIBUTES sa;
	ZeroMemory(&sa, sizeof(SECURITY_ATTRIBUTES));
	sa.nLength = sizeof(sa);
	sa.lpSecurityDescriptor = NULL;
	sa.bInheritHandle = FALSE;

	return CreateMutex(&sa, FALSE, "Metin2GameMutex");
}

void DestroyMetin2GameMutex(HANDLE hMutex)
{
	if (hMutex)
	{
		ReleaseMutex(hMutex);
		hMutex = NULL;
	}
}

bool __IsTimeStampOption(LPSTR lpCmdLine)
{
	const char* TIMESTAMP = "/timestamp";
	return (strncmp(lpCmdLine, TIMESTAMP, strlen(TIMESTAMP)) == 0);
}

void __PrintTimeStamp()
{
#ifdef _DEBUG
	if (__IS_TEST_SERVER_MODE__)
		LogBoxf("METIN2 BINARY TEST DEBUG VERSION %s ( MS C++ %d Compiled )", __TIMESTAMP__, _MSC_VER);
	else
		LogBoxf("METIN2 BINARY DEBUG VERSION %s ( MS C++ %d Compiled )", __TIMESTAMP__, _MSC_VER);

#else
	if (__IS_TEST_SERVER_MODE__)
		LogBoxf("METIN2 BINARY TEST VERSION %s ( MS C++ %d Compiled )", __TIMESTAMP__, _MSC_VER);
	else
		LogBoxf("METIN2 BINARY DISTRIBUTE VERSION %s ( MS C++ %d Compiled )", __TIMESTAMP__, _MSC_VER);
#endif
}

bool __IsLocaleOption(LPSTR lpCmdLine)
{
	return (strcmp(lpCmdLine, "--locale") == 0);
}

bool __IsLocaleVersion(LPSTR lpCmdLine)
{
	return (strcmp(lpCmdLine, "--perforce-revision") == 0);
}

int __cdecl SetDpiAwarenessContext(int dpiContext)
{
	HMODULE hUser32 = LoadLibraryA("user32.dll");
	if (!hUser32)
		return -1;

	FARPROC pSetThreadDpiAwareness = GetProcAddress(hUser32, "SetThreadDpiAwarenessContext");
	if (pSetThreadDpiAwareness)
		return ((int(__stdcall*)(int))pSetThreadDpiAwareness)(dpiContext);
	else
		return -1;
}

int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
#ifdef _DEBUG
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_CHECK_CRT_DF | _CRTDBG_LEAK_CHECK_DF);
	//_CrtSetBreakAlloc(110247);
#endif

	SetDpiAwarenessContext(-1);

	ApplicationStringTable_Initialize(hInstance);

	LocaleService_LoadConfig("locale.cfg");
#if defined(ENABLE_LOCALE_CLIENT)
	LocaleService_LoadLocaConfig();
#endif

	SetDefaultCodePage(LocaleService_GetCodePage());

#if defined(CHECK_LATEST_DATA_FILES)
	if (!CheckLatestFiles())
		return 0;
#endif

	bool bQuit = false;
	int nArgc = 0;
	PCHAR* szArgv = CommandLineToArgv(lpCmdLine, &nArgc);

	for (int i = 0; i < nArgc; i++)
	{
		if (szArgv[i] == 0)
			continue;

		if (__IsLocaleVersion(szArgv[i])) // #0000829: [M2EU] 버전 파일이 항상 생기지 않도록 수정 
		{
			char szModuleName[MAX_PATH];
			char szVersionPath[MAX_PATH];
			GetModuleFileName(NULL, szModuleName, sizeof(szModuleName));
			sprintf(szVersionPath, "%s.version", szModuleName);
			FILE* fp = fopen(szVersionPath, "wt");
			if (fp)
			{
				fprintf(fp, "r%d\n", VERSION);
				fclose(fp);
			}
			bQuit = true;
		}
		else if (__IsLocaleOption(szArgv[i]))
		{
			FILE* fp = fopen("locale.txt", "wt");
			fprintf(fp, "service[%s] code_page[%d]", LocaleService_GetName(), LocaleService_GetCodePage());
			fclose(fp);
			bQuit = true;
		}
		else if (__IsTimeStampOption(szArgv[i]))
		{
			__PrintTimeStamp();
			bQuit = true;
		}
		else if ((strcmp(szArgv[i], "--force-set-locale") == 0))
		{
			// locale 설정엔 인자가 두 개 더 필요함 (로케일 명칭, 데이터 경로)
			if (nArgc <= i + 2)
			{
				MessageBox(NULL, "Invalid arguments", ApplicationStringTable_GetStringz(IDS_APP_NAME, "APP_NAME"), MB_ICONSTOP);
				goto Clean;
			}

			const char* localeName = szArgv[++i];
			const char* localePath = szArgv[++i];

			LocaleService_ForceSetLocale(localeName, localePath);
		}
	}

	//SymInitialize(GetCurrentProcess(), 0, true);
	//SymSetOptions(SYMOPT_LOAD_LINES);

	if (bQuit)
		goto Clean;

#if defined(NEEDED_COMMAND_ARGUMENT)
	// 옵션이 없으면 비정상 실행으로 간주, 프로그램 종료
	if (strstr(lpCmdLine, NEEDED_COMMAND_ARGUMENT) == 0)
	{
		MessageBox(NULL, ApplicationStringTable_GetStringz(IDS_ERR_MUST_LAUNCH_FROM_PATCHER, "ERR_MUST_LAUNCH_FROM_PATCHER"), ApplicationStringTable_GetStringz(IDS_APP_NAME, "APP_NAME"), MB_ICONSTOP);
		goto Clean;
	}
#endif

#if defined(NEEDED_COMMAND_CLIPBOARD)
	{
		CHAR szSecKey[256];
		CPostIt cPostIt("VOLUME1");

		if (cPostIt.Get("SEC_KEY", szSecKey, sizeof(szSecKey)) == FALSE)
		{
			MessageBox(NULL, ApplicationStringTable_GetStringz(IDS_ERR_MUST_LAUNCH_FROM_PATCHER, "ERR_MUST_LAUNCH_FROM_PATCHER"), ApplicationStringTable_GetStringz(IDS_APP_NAME, "APP_NAME"), MB_ICONSTOP);
			goto Clean;
		}

		if (strstr(szSecKey, NEEDED_COMMAND_CLIPBOARD) == 0)
		{
			MessageBox(NULL, ApplicationStringTable_GetStringz(IDS_ERR_MUST_LAUNCH_FROM_PATCHER, "ERR_MUST_LAUNCH_FROM_PATCHER"), ApplicationStringTable_GetStringz(IDS_APP_NAME, "APP_NAME"), MB_ICONSTOP);
			goto Clean;
		}

		cPostIt.Empty();
	}
#endif

	// Start web browser "engine"
	WebBrowser_Startup(hInstance);

#if defined(ENABLE_CRASHRPT) && !defined(_DEBUG)
	crInitialize();
#endif

	if (!CheckPythonLibraryFilenames())
	{
		__ErrorPythonLibraryIsNotExist();
		goto Clean;
	}

	// Main routine
	Main(hInstance, lpCmdLine);

	// Clean Up Web Browser
	WebBrowser_Cleanup();

	// Cleanup COM
	::CoUninitialize();

	//FILE* o = fopen("stack.log", "w");
	//if (o)
	//{
	//	StackTraceLog(o, 1);
	//	fflush(o);
	//	fclose(o);
	//}

	if (gs_szErrorString[0])
		MessageBox(NULL, gs_szErrorString, ApplicationStringTable_GetStringz(IDS_APP_NAME, "APP_NAME"), MB_ICONSTOP);

Clean:
#if defined(ENABLE_CRASHRPT)
	crUninstall();
#endif

	SAFE_FREE_GLOBAL(szArgv);

	return 0;
}

static void GrannyError(granny_log_message_type Type,
	granny_log_message_origin Origin,
	char const* File,
	granny_int32x Line,
	char const* Error,
	void* UserData)
{
	if (Origin == GrannyFileReadingLogMessage || Origin == GrannyControlLogMessage || Origin == GrannyMeshBindingLogMessage)
		return;

#ifdef _DEBUG
	TraceError("GRANNY: %s(%d): ERROR: %s --- [%d] %s --- [%d] %s", File, Line, Error, Type, GrannyGetLogMessageTypeString(Type), Origin, GrannyGetLogMessageOriginString(Origin));
#endif
}

int Setup(LPSTR lpCmdLine)
{
	/*
	* 타이머 정밀도를 올린다.
	*/
	TIMECAPS tc;
	UINT wTimerRes;

	if (timeGetDevCaps(&tc, sizeof(TIMECAPS)) != TIMERR_NOERROR)
		return 0;

	wTimerRes = MINMAX(tc.wPeriodMin, 1, tc.wPeriodMax);
	timeBeginPeriod(wTimerRes);

	/*
	* 그래니 에러 핸들링
	*/

	granny_log_callback Callback;
	Callback.Function = GrannyError;
	Callback.UserData = 0;
	GrannySetLogCallback(&Callback);

	return 1;
}
