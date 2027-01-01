#pragma once

#if defined(ENABLE_CRASHRPT)
#include <CrashRpt/CrashRptLibLink.h>

#define CR_PATH ".\\CrashRpt\\"
#define CR_URL "http://127.0.0.1/crashrpt/crashrpt.php"
#define CR_EMAIL_TO "crashrpt@example.com"
#define CR_EMAIL_SUBJECT "CrashRpt"

#define CR_PRIORITY_HTTP 3
#define CR_PRIORITY_SMTP 2
#define CR_PRIORITY_SMAPI 2

#define CR_DUMP_TYPE (MINIDUMP_TYPE)( \
	MiniDumpWithDataSegs | \
	MiniDumpWithHandleData | \
	MiniDumpWithThreadInfo | \
	MiniDumpWithProcessThreadData)

void crInitialize();
#endif
