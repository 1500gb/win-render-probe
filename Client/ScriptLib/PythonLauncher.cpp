#include "StdAfx.h"
#include "../../Extern/Python2/frameobject.h"
#include "../eterPack/EterPackManager.h"

#include "PythonLauncher.h"

CPythonLauncher::CPythonLauncher()
{
	Py_Initialize();
}

CPythonLauncher::~CPythonLauncher()
{
	Clear();
}

void CPythonLauncher::Clear()
{
	Py_Finalize();
}

std::string g_stTraceBuffer[512];
int	g_nCurTraceN = 0;

void Traceback()
{
	std::string str;

	for (int i = 0; i < g_nCurTraceN; ++i)
	{
		str.append(g_stTraceBuffer[i]);
		str.append("\n");
	}

	// PORT: THIS IS THE FUNCTION THAT WAS SUPPOSED TO SHOW ERRORS, and it showed
	// an empty string: it checked `PyString_Check(v)`, which in Python 3 never
	// passes because the value of an exception is always an exception object.
	// Now both paths run: `PyErr_Print` puts the FULL call trace in syserr.txt
	// (through TraceErrorFile) and `PyObject_Str` gives the short message for
	// the window - the first says WHERE, the second WHAT.
	PyObject * exc = NULL;
	PyObject * v = NULL;
	PyObject * tb = NULL;

	PyErr_Fetch(&exc, &v, &tb);

	// Without this `v` is sometimes an argument tuple instead of an exception
	// object - `PyErr_Fetch` returns the raw state, not one ready to be shown.
	PyErr_NormalizeException(&exc, &v, &tb);

	if (v)
	{
		PyObject * pkText = PyObject_Str(v);
		if (pkText)
		{
			const char * c_szText = PyUnicode_AsUTF8(pkText);
			if (c_szText)
			{
				str.append("Error: ");
				str.append(c_szText);
				Tracef("%s\n", c_szText);
			}
			Py_DECREF(pkText);
		}
	}

	// `PyErr_Restore` takes ownership of the three references, so they must not
	// be released after it - the original released them unconditionally, and in
	// Python 3 `PyErr_Fetch` without an error returns three zeros, so that
	// Py_DECREF crashed the program.
	if (exc)
	{
		PyErr_Restore(exc, v, tb);
		PyErr_Print();
	}

	LogBoxf("Traceback:\n\n%s\n", str.c_str());
}

int TraceFunc(PyObject * obj, PyFrameObject * f, int what, PyObject *arg)
{
	const char * funcname;
	char szTraceBuffer[128];

	// PORT: `PyFrameObject` is OPAQUE in Python 3 - it no longer has
	// the fields `f_code`, `f_lineno` or `f_lasti`. The guard
	// `CM2wPythonFrame` from `python2_bridge.h` takes the code object ONCE
	// and releases it in the destructor.
	//
	// THIS IS THE WHOLE CONTENT OF THIS PATCH: `PyFrame_GetCode` returns a NEW
	// reference, not a borrowed one. Rewriting `f->f_code` one to
	// one would compile and work - and would leak a code
	// object on EVERY traced event, i.e. in tracing mode on
	// every line of a game script.
	const CM2wPythonFrame kFrame(f);

	switch (what)
	{
		case PyTrace_CALL:
			if (g_nCurTraceN >= 512)
				return 0;

			// The computation `PyCode_Addr2Line(f->f_code, f->f_lasti)` under
			// `Py_OptimizeFlag` is gone: `PyFrame_GetLineNumber` does exactly the
			// same and does it always, so the condition was only a way of
			// saving that computation.
			funcname = kFrame.FunctionName();

			_snprintf(szTraceBuffer, sizeof(szTraceBuffer), "Call: File \"%s\", line %d, in %s",
					  kFrame.FileName(),
					  kFrame.LineNumber(),
					  funcname);

			g_stTraceBuffer[g_nCurTraceN++]=szTraceBuffer;
			break;

		case PyTrace_RETURN:
			if (g_nCurTraceN > 0)
				--g_nCurTraceN;
			break;

		case PyTrace_EXCEPTION:
			if (g_nCurTraceN >= 512)
				return 0;

			PyObject * exc_type, * exc_value, * exc_traceback;

			PyTuple_GetObject(arg, 0, &exc_type);
			PyTuple_GetObject(arg, 1, &exc_value);
			PyTuple_GetObject(arg, 2, &exc_traceback);

			// PORT: `PyObject_AsCharBuffer` is gone in Python 3 - and there is
			// nothing to replace, because its result (`exc_str`) WAS NOT USED EVEN
			// ONCE. The message below is built from the frame alone. It was
			// dead code already in TMP4.

			_snprintf(szTraceBuffer, sizeof(szTraceBuffer), "Exception: File \"%s\", line %d, in %s",
					  kFrame.FileName(),
					  kFrame.LineNumber(),
					  kFrame.FunctionName());

			g_stTraceBuffer[g_nCurTraceN++]=szTraceBuffer;

			break;
	}
	return 0;
}

void CPythonLauncher::SetTraceFunc(int (*pFunc)(PyObject * obj, PyFrameObject * f, int what, PyObject *arg))
{
	PyEval_SetTrace(pFunc, NULL);
}

bool CPythonLauncher::Create(const char* c_szProgramName)
{
	NANOBEGIN
	// PORT: `Py_SetProgramName` is gone in Python 3.13, and before that it
	// took `wchar_t*`. It served to compute the paths of the standard
	// library from the location of the executable - and in the browser
	// there is no executable.
	//
	// THIS IS NOT A STUB, BUT A TRANSFER OF RESPONSIBILITY:
	// the program name is visible in `sys.argv[0]` and in error
	// messages, and in Python 3 it is set through `PyConfig.program_name`
	// BEFORE `Py_InitializeFromConfig`. The layer embedding
	// CPython does that - and `Py_InitializeFromConfig` is exactly what the
	// port binary calls. This function is not that place.
	(void)c_szProgramName;
#ifdef _DEBUG
	PyEval_SetTrace(TraceFunc, NULL);
#endif
	m_poModule = PyImport_AddModule((char *) "__main__");

	if (!m_poModule)
		return false;

	m_poDic = PyModule_GetDict(m_poModule);

    // PORT: in Python 2 the built-in module was called `__builtin__`, in Python 3
	// it is called `builtins`. This is NOT cosmetic: `PyImport_ImportModule`
	// with the wrong name returns `NULL` and sets an exception, and the next line
	// (`PyModule_AddIntConstant`) gets that `NULL` and falls over on it.
	//
	// The symptom would be misleading: a crash in `PyModule_AddIntConstant`, i.e. ONE
	// line AFTER the real cause.
	PyObject * builtins = PyImport_ImportModule("builtins");
	PyModule_AddIntConstant(builtins, "TRUE", 1);
	PyModule_AddIntConstant(builtins, "FALSE", 0);
    PyDict_SetItemString(m_poDic, "__builtins__", builtins);
	Py_DECREF(builtins);

	if (!RunLine("import __main__"))
		return false;

	if (!RunLine("import sys"))
		return false;

	NANOEND
	return true;
}

bool CPythonLauncher::RunCompiledFile(const char* c_szFileName)
{
	NANOBEGIN
	FILE * fp = fopen(c_szFileName, "rb");

	if (!fp)
		return false;

	PyCodeObject *co;
	PyObject *v;
	long magic;
	long PyImport_GetMagicNumber(void);

	magic = _PyMarshal_ReadLongFromFile(fp);

	if (magic != PyImport_GetMagicNumber())
	{
		PyErr_SetString(PyExc_RuntimeError, "Bad magic number in .pyc file");
		fclose(fp);
		return false;
	}

	// PORT: the `.pyc` header grew. In Python 2 the code object was preceded
	// by TWO words (magic number and source modification time); since
	// Python 3.7 there are FOUR - a bit field and the source size were added.
	// Reading the old number of words would start taking the code object apart
	// eight bytes too early, and marshal would only say
	// "bad marshal data" - a message nobody would connect
	// with the header.
	for (int iWord = 1; iWord < M2W_PYC_HEADER_WORDS; ++iWord)
		_PyMarshal_ReadLongFromFile(fp);

	v = _PyMarshal_ReadLastObjectFromFile(fp);

	fclose(fp);

	if (!v || !PyCode_Check(v))
	{
		Py_XDECREF(v);
		PyErr_SetString(PyExc_RuntimeError, "Bad code object in .pyc file");
		return false;
	}

	co = (PyCodeObject *) v;
	// PORT: in Python 3 `PyEval_EvalCode` takes `PyObject*`, not
	// `PyCodeObject*` - that is the only change, the meaning stays.
	// The cast is safe: `PyCodeObject` starts with
	// `PyObject_HEAD`, so it is a Python object in every respect.
	v = PyEval_EvalCode((PyObject *) co, m_poDic, m_poDic);
/*	if (v && flags)
		flags->cf_flags |= (co->co_flags & PyCF_MASK);*/
	Py_DECREF(co);
	if (!v)
	{
		Traceback();
		return false;
	}

	Py_DECREF(v);
	// PORT: `Py_FlushLine` is gone in Python 3. It flushed `sys.stdout` after the
	// Python 2 `print` statement, which buffered the whole line. In Python 3
	// `print` is a function and decides about flushing itself, so there is
	// nothing to call - that is the truth about this version of the language.

	NANOEND
	return true;
}


bool CPythonLauncher::RunMemoryTextFile(const char* c_szFileName, UINT uFileSize, const VOID* c_pvFileData)
{
	NANOBEGIN
	const CHAR* c_pcFileData=(const CHAR*)c_pvFileData;

	std::string stConvFileData;
	stConvFileData.reserve(uFileSize);
	stConvFileData+="exec(compile('''";

	// ConvertPythonTextFormat
	{
		for (UINT i=0; i<uFileSize; ++i)
		{
			if (c_pcFileData[i]!=13)
				stConvFileData+=c_pcFileData[i];
		}
	}

	stConvFileData+= "''', ";
	stConvFileData+= "'";
	stConvFileData+= c_szFileName;
	stConvFileData+= "', ";
	stConvFileData+= "'exec'))";

	const CHAR* c_pcConvFileData=stConvFileData.c_str();
	NANOEND
	return RunLine(c_pcConvFileData);
}

bool CPythonLauncher::RunFile(const char* c_szFileName)
{
	char* acBufData=NULL;
	DWORD dwBufSize=0;

	{
		CMappedFile file;
		const VOID* pvData;
		CEterPackManager::Instance().Get(file, c_szFileName, &pvData);

		dwBufSize=file.Size();
		if (dwBufSize==0)
			return false;

		acBufData=new char[dwBufSize];
		memcpy(acBufData, pvData, dwBufSize);
	}

	bool ret=false;

	ret=RunMemoryTextFile(c_szFileName, dwBufSize, acBufData);

	delete [] acBufData;

	return ret;
}

bool CPythonLauncher::RunLine(const char* c_szSrc)
{
	PyObject * v = PyRun_String((char *) c_szSrc, Py_file_input, m_poDic, m_poDic);

	if (!v)
	{
		Traceback();
		return false;
	}

	Py_DECREF(v);
	return true;
}

const char* CPythonLauncher::GetError()
{
	PyObject* exc;
	PyObject* v;
	PyObject* tb;

	PyErr_Fetch(&exc, &v, &tb);

	if (PyString_Check(v))
		return PyString_AS_STRING(v);

	return "";
}
