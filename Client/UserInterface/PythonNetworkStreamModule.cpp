#include "StdAfx.h"
#include "PythonNetworkStream.h"
//#include "PythonNetworkDatagram.h"
#include "AccountConnector.h"
#include "PythonGuild.h"
#include "Test.h"

#include "AbstractPlayer.h"

static std::string gs_stServerInfo;
extern BOOL gs_bEmpireLanuageEnable;
std::list<std::string> g_kList_strCommand;

PyObject* netGetBettingGuildWarValue(PyObject* poSelf, PyObject* poArgs)
{
	char* szName;
	if (!PyTuple_GetString(poArgs, 0, &szName))
		return Py_BuildException();


	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.EXPORT_GetBettingGuildWarValue(szName));
}

PyObject* netSetServerInfo(PyObject* poSelf, PyObject* poArgs)
{
	char* szFileName;
	if (!PyTuple_GetString(poArgs, 0, &szFileName))
		return Py_BuildException();

	gs_stServerInfo=szFileName;
	return Py_BuildNone();
}

PyObject* netGetServerInfo(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("s", gs_stServerInfo.c_str());
}

PyObject* netPreserveServerCommand(PyObject* poSelf, PyObject* poArgs)
{
	char* szLine;
	if (!PyTuple_GetString(poArgs, 0, &szLine))
		return Py_BuildException();

	g_kList_strCommand.push_back(szLine);

	return Py_BuildNone();
}

PyObject* netGetPreservedServerCommand(PyObject* poSelf, PyObject* poArgs)
{
	if (g_kList_strCommand.empty())
		return Py_BuildValue("s", "");

	std::string strCommand = g_kList_strCommand.front();
	g_kList_strCommand.pop_front();

	return Py_BuildValue("s", strCommand.c_str());
}

PyObject* netStartGame(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.StartGame();

	return Py_BuildNone();
}

PyObject* netIsTest(PyObject* poSelf, PyObject* poArgs)
{
	return Py_BuildValue("i", __IS_TEST_SERVER_MODE__);
}

PyObject* netWarp(PyObject* poSelf, PyObject* poArgs)
{
	int nX;
	if (!PyTuple_GetInteger(poArgs, 0, &nX))
		return Py_BuildException();

	int nY;
	if (!PyTuple_GetInteger(poArgs, 1, &nY))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.Warp(nX, nY);

	return Py_BuildNone();
}

PyObject* netLoadInsultList(PyObject* poSelf, PyObject* poArgs)
{
	char* szFileName;
	if (!PyTuple_GetString(poArgs, 0, &szFileName))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.LoadInsultList(szFileName));
}

PyObject* netUploadMark(PyObject* poSelf, PyObject* poArgs)
{
	char* szFileName;
	if (!PyTuple_GetString(poArgs, 0, &szFileName))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.UploadMark(szFileName));
}

PyObject* netUploadSymbol(PyObject* poSelf, PyObject* poArgs)
{
	char* szFileName;
	if (!PyTuple_GetString(poArgs, 0, &szFileName))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.UploadSymbol(szFileName));
}

PyObject* netGetGuildID(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.GetGuildID());
}

PyObject* netGetEmpireID(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.GetEmpireID());
}

PyObject* netGetMainActorVID(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.GetMainActorVID());
}

PyObject* netGetMainActorRace(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.GetMainActorRace());
}

PyObject* netGetMainActorEmpire(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.GetMainActorEmpire());
}

PyObject* netGetMainActorSkillGroup(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.GetMainActorSkillGroup());
}

PyObject* netIsSelectedEmpire(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.IsSelectedEmpire());
}


PyObject* netGetAccountCharacterSlotDataInteger(PyObject* poSelf, PyObject* poArgs)
{
	int nIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &nIndex))
		return Py_BuildException();

	int nType;
	if (!PyTuple_GetInteger(poArgs, 1, &nType))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	UINT uResult=rkNetStream.GetAccountCharacterSlotDatau(nIndex, nType);
	return Py_BuildValue("i", uResult);
}

PyObject* netGetAccountCharacterSlotDataString(PyObject* poSelf, PyObject* poArgs)
{
	int nIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &nIndex))
		return Py_BuildException();

	int nType;
	if (!PyTuple_GetInteger(poArgs, 1, &nType))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("s", rkNetStream.GetAccountCharacterSlotDataz(nIndex, nType));
}

// SUPPORT_BGM
PyObject* netGetFieldMusicFileName(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("s", rkNetStream.GetFieldMusicFileName());
}

PyObject* netGetFieldMusicVolume(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("f", rkNetStream.GetFieldMusicVolume());
}
// END_OF_SUPPORT_BGM

PyObject* netSetPhaseWindow(PyObject* poSelf, PyObject* poArgs)
{
	int ePhaseWnd;
	if (!PyTuple_GetInteger(poArgs, 0, &ePhaseWnd))
		return Py_BuildException();

	PyObject* poPhaseWnd;
	if (!PyTuple_GetObject(poArgs, 1, &poPhaseWnd))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SetPhaseWindow(ePhaseWnd, poPhaseWnd);
	return Py_BuildNone();
}

PyObject* netClearPhaseWindow(PyObject* poSelf, PyObject* poArgs)
{
	int ePhaseWnd;
	if (!PyTuple_GetInteger(poArgs, 0, &ePhaseWnd))
		return Py_BuildException();

	PyObject* poPhaseWnd;
	if (!PyTuple_GetObject(poArgs, 1, &poPhaseWnd))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.ClearPhaseWindow(ePhaseWnd, poPhaseWnd);
	return Py_BuildNone();
}

PyObject* netSetServerCommandParserWindow(PyObject* poSelf, PyObject* poArgs)
{
	PyObject* poPhaseWnd;
	if (!PyTuple_GetObject(poArgs, 0, &poPhaseWnd))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SetServerCommandParserWindow(poPhaseWnd);
	return Py_BuildNone();
}

PyObject* netSetAccountConnectorHandler(PyObject* poSelf, PyObject* poArgs)
{
	PyObject* poPhaseWnd;
	if (!PyTuple_GetObject(poArgs, 0, &poPhaseWnd))
		return Py_BuildException();

	CAccountConnector & rkAccountConnector = CAccountConnector::Instance();
	rkAccountConnector.SetHandler(poPhaseWnd);
	return Py_BuildNone();
}

PyObject* netSetHandler(PyObject* poSelf, PyObject* poArgs)
{
	PyObject* poHandler;

	if (!PyTuple_GetObject(poArgs, 0, &poHandler))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SetHandler(poHandler);
	return Py_BuildNone();
}

PyObject* netSetTCPRecvBufferSize(PyObject* poSelf, PyObject* poArgs)
{
	int bufSize;
	if (!PyTuple_GetInteger(poArgs, 0, &bufSize))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SetRecvBufferSize(bufSize);
	return Py_BuildNone();
}

PyObject* netSetTCPSendBufferSize(PyObject* poSelf, PyObject* poArgs)
{
	int bufSize;
	if (!PyTuple_GetInteger(poArgs, 0, &bufSize))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SetSendBufferSize(bufSize);
	return Py_BuildNone();
}

PyObject* netSetUDPRecvBufferSize(PyObject* poSelf, PyObject* poArgs)
{
	int bufSize;
	if (!PyTuple_GetInteger(poArgs, 0, &bufSize))
		return Py_BuildException();

	//CPythonNetworkDatagram::Instance().SetRecvBufferSize(bufSize);
	return Py_BuildNone();
}

PyObject* netSetMarkServer(PyObject* poSelf, PyObject* poArgs)
{
	char* szAddr;
	if (!PyTuple_GetString(poArgs, 0, &szAddr))
		return Py_BuildException();

	int port;
	if (!PyTuple_GetInteger(poArgs, 1, &port))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SetMarkServer(szAddr, port);
	return Py_BuildNone();
}

PyObject* netConnectTCP(PyObject* poSelf, PyObject* poArgs)
{
	char* szAddr;
	if (!PyTuple_GetString(poArgs, 0, &szAddr))
		return Py_BuildException();

	int port;
	if (!PyTuple_GetInteger(poArgs, 1, &port))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.ConnectLoginServer(szAddr, port);
	return Py_BuildNone();
}

PyObject* netConnectUDP(PyObject* poSelf, PyObject* poArgs)
{
	char * c_szIP;
	if (!PyTuple_GetString(poArgs, 0, &c_szIP))
		return Py_BuildException();
	int iPort;
	if (!PyTuple_GetInteger(poArgs, 1, &iPort))
		return Py_BuildException();

	//CPythonNetworkDatagram::Instance().SetConnection(c_szIP, iPort);
	return Py_BuildNone();
}

PyObject* netConnectToAccountServer(PyObject* poSelf, PyObject* poArgs)
{
	char* addr;
	if (!PyTuple_GetString(poArgs, 0, &addr))
		return Py_BuildException();

	int port;
	if (!PyTuple_GetInteger(poArgs, 1, &port))
		return Py_BuildException();

	char* account_addr;
	if (!PyTuple_GetString(poArgs, 2, &account_addr))
		return Py_BuildException();

	int account_port;
	if (!PyTuple_GetInteger(poArgs, 3, &account_port))
		return Py_BuildException();

	TraceError("DBG cpp ConnectToAccountServer addr=%s port=%d acct=%s/%d", addr, port, account_addr, account_port);
	CAccountConnector & rkAccountConnector = CAccountConnector::Instance();
	bool bDbgRc = rkAccountConnector.Connect(addr, port, account_addr, account_port);
	TraceError("DBG cpp ConnectToAccountServer returned %d", (int)bDbgRc);
	return Py_BuildNone();
}

///////////////////////////////////////////////////////////////////////////////////////////////////

PyObject* netSetLoginInfo(PyObject* poSelf, PyObject* poArgs)
{
	char* szName;
	if (!PyTuple_GetString(poArgs, 0, &szName))
		return Py_BuildException();

	char* szPwd;
	if (!PyTuple_GetString(poArgs, 1, &szPwd))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	CAccountConnector & rkAccountConnector = CAccountConnector::Instance();
	rkNetStream.SetLoginInfo(szName, szPwd);
	rkAccountConnector.SetLoginInfo(szName, szPwd);
	return Py_BuildNone();
}

PyObject* netSetOfflinePhase(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SetOffLinePhase();
	return Py_BuildNone();
}

PyObject* netSendSelectEmpirePacket(PyObject* poSelf, PyObject* poArgs)
{
	int iEmpireIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iEmpireIndex))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendSelectEmpirePacket(iEmpireIndex);
	return Py_BuildNone();
}

PyObject* netSendLoginPacket(PyObject* poSelf, PyObject* poArgs)
{
	char* szName;
	if (!PyTuple_GetString(poArgs, 0, &szName))
		return Py_BuildException();

	char* szPwd;
	if (!PyTuple_GetString(poArgs, 1, &szPwd))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendLoginPacket(szName, szPwd);
	return Py_BuildNone();
}

PyObject* netSendChinaMatrixCardPacket(PyObject* poSelf, PyObject* poArgs)
{
	char* szMatrixCardString;
	if (!PyTuple_GetString(poArgs, 0, &szMatrixCardString))
		return Py_BuildException();

	CAccountConnector & rkAccountConnector = CAccountConnector::Instance();
	rkAccountConnector.SendChinaMatrixCardPacket(szMatrixCardString);
	return Py_BuildNone();
}

PyObject* netSendRunupMatrixCardPacket(PyObject* poSelf, PyObject* poArgs)
{
	char* szMatrixCardString;
	if (!PyTuple_GetString(poArgs, 0, &szMatrixCardString))
		return Py_BuildException();

	CAccountConnector & rkAccountConnector = CAccountConnector::Instance();
	rkAccountConnector.SendRunupMatrixCardPacket(szMatrixCardString);
	return Py_BuildNone();
}

PyObject* netSendNEWCIBNPasspodAnswerPacket(PyObject* poSelf, PyObject* poArgs)
{
	char* szMatrixCardString;
	if (!PyTuple_GetString(poArgs, 0, &szMatrixCardString))
		return Py_BuildException();

	CAccountConnector & rkAccountConnector = CAccountConnector::Instance();
	rkAccountConnector.SendNEWCIBNPasspodAnswerPacket(szMatrixCardString);
	return Py_BuildNone();
}


PyObject* netDirectEnter(PyObject* poSelf, PyObject* poArgs)
{
	int nChrSlot;
	if (!PyTuple_GetInteger(poArgs, 0, &nChrSlot))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.ConnectGameServer(nChrSlot);
	return Py_BuildNone();
}

PyObject* netSendSelectCharacterPacket(PyObject* poSelf, PyObject* poArgs)
{
	int Index;
	if (!PyTuple_GetInteger(poArgs, 0, &Index))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendSelectCharacterPacket((BYTE) Index);
	return Py_BuildNone();
}

PyObject* netSendChangeNamePacket(PyObject* poSelf, PyObject* poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BuildException();
	char* szName;
	if (!PyTuple_GetString(poArgs, 1, &szName))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendChangeNamePacket((BYTE)iIndex, szName);
	return Py_BuildNone();
}

PyObject* netEnableChatInsultFilter(PyObject* poSelf, PyObject* poArgs)
{
	int nEnable;
	if (!PyTuple_GetInteger(poArgs, 0, &nEnable))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.EnableChatInsultFilter(nEnable ? true : false);
	return Py_BuildNone();
}

PyObject* netIsChatInsultIn(PyObject* poSelf, PyObject* poArgs)
{
	char* szMsg;
	if (!PyTuple_GetString(poArgs, 0, &szMsg))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.IsChatInsultIn(szMsg));
}


PyObject* netIsInsultIn(PyObject* poSelf, PyObject* poArgs)
{
	char* szMsg;
	if (!PyTuple_GetString(poArgs, 0, &szMsg))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.IsInsultIn(szMsg));
}

PyObject* netSendWhisperPacket(PyObject* poSelf, PyObject* poArgs)
{
	char* szName;
	char* szLine;

	if (!PyTuple_GetString(poArgs, 0, &szName))
		return Py_BuildException();

	if (!PyTuple_GetString(poArgs, 1, &szLine))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendWhisperPacket(szName, szLine);
	return Py_BuildNone();
}

PyObject* netSendMobileMessagePacket(PyObject* poSelf, PyObject* poArgs)
{
	char* szName;
	char* szLine;
	if (!PyTuple_GetString(poArgs, 0, &szName))
		return Py_BuildException();

	if (!PyTuple_GetString(poArgs, 1, &szLine))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendMobileMessagePacket(szName, szLine);
	return Py_BuildNone();
}

PyObject* netSendCharacterPositionPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iPosition;
	if (!PyTuple_GetInteger(poArgs, 0, &iPosition))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendCharacterPositionPacket((BYTE) iPosition);
	return Py_BuildNone();
}

PyObject* netSendChatPacket(PyObject* poSelf, PyObject* poArgs)
{
	char* szLine;
	if (!PyTuple_GetString(poArgs, 0, &szLine))
		return Py_BuildException();
	int iType;
	if (!PyTuple_GetInteger(poArgs, 1, &iType))
	{
		iType = CHAT_TYPE_TALKING;
	}

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendChatPacket(szLine, iType);
	return Py_BuildNone();
}

PyObject* netSendEmoticon(PyObject* poSelf, PyObject* poArgs)
{
	int eEmoticon;
	if (!PyTuple_GetInteger(poArgs, 0, &eEmoticon))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendEmoticon(eEmoticon);
	return Py_BuildNone();
}

PyObject* netSendCreateCharacterPacket(PyObject* poSelf, PyObject* poArgs)
{
	int index;
	if (!PyTuple_GetInteger(poArgs, 0, &index))
		return Py_BuildException();

	char* name;
	if (!PyTuple_GetString(poArgs, 1, &name))
		return Py_BuildException();

	int job;
	if (!PyTuple_GetInteger(poArgs, 2, &job))
		return Py_BuildException();

	int shape;
	if (!PyTuple_GetInteger(poArgs, 3, &shape))
		return Py_BuildException();

	int stat1;
	if (!PyTuple_GetInteger(poArgs, 4, &stat1))
		return Py_BuildException();
	int stat2;
	if (!PyTuple_GetInteger(poArgs, 5, &stat2))
		return Py_BuildException();
	int stat3;
	if (!PyTuple_GetInteger(poArgs, 6, &stat3))
		return Py_BuildException();
	int stat4;
	if (!PyTuple_GetInteger(poArgs, 7, &stat4))
		return Py_BuildException();

	if (index<0 && index>3)
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendCreateCharacterPacket((BYTE) index, name, (BYTE) job, (BYTE) shape, stat1, stat2, stat3, stat4);
	return Py_BuildNone();
}

PyObject* netSendDestroyCharacterPacket(PyObject* poSelf, PyObject* poArgs)
{
	int index;
	if (!PyTuple_GetInteger(poArgs, 0, &index))
		return Py_BuildException();

	char * szPrivateCode;
	if (!PyTuple_GetString(poArgs, 1, &szPrivateCode))
		return Py_BuildException();

	if (index<0 && index>3)
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendDestroyCharacterPacket((BYTE) index, szPrivateCode);
	return Py_BuildNone();
}

PyObject* netSendEnterGamePacket(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendEnterGame();
	return Py_BuildNone();
}

PyObject* netOnClickPacket(PyObject* poSelf, PyObject* poArgs)
{
	int index;
	if (!PyTuple_GetInteger(poArgs, 0, &index))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendOnClickPacket(index);

	return Py_BuildNone();
}

PyObject* netSendItemUsePacket(PyObject* poSelf, PyObject* poArgs)
{
	TItemPos Cell;
	switch (PyTuple_Size(poArgs))
	{
	case 1:
		if (!PyTuple_GetInteger(poArgs, 0, &Cell.cell))
			return Py_BuildException();
		break;
	case 2:
		if (!PyTuple_GetByte(poArgs, 0, &Cell.window_type))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 1, &Cell.cell))
			return Py_BuildException();
		break;
	default:
		return Py_BuildException();
	}

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendItemUsePacket(Cell);
	return Py_BuildNone();
}

PyObject* netSendItemUseToItemPacket(PyObject* poSelf, PyObject* poArgs)
{
	TItemPos SourceCell;
	TItemPos TargetCell;
	switch (PyTuple_Size(poArgs))
	{
	case 2:
		if (!PyTuple_GetInteger(poArgs, 0, &SourceCell.cell))
			return Py_BuildException();

		if (!PyTuple_GetInteger(poArgs, 1, &TargetCell.cell))
			return Py_BuildException();
		break;
	case 4:
		if (!PyTuple_GetByte(poArgs, 0, &SourceCell.window_type))
			return Py_BuildException();

		if (!PyTuple_GetInteger(poArgs, 1, &SourceCell.cell))
			return Py_BuildException();

		if (!PyTuple_GetByte(poArgs, 2, &TargetCell.window_type))
			return Py_BuildException();

		if (!PyTuple_GetInteger(poArgs, 3, &TargetCell.cell))
			return Py_BuildException();
		break;
	default:
		return Py_BuildException();
	}
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendItemUseToItemPacket(SourceCell, TargetCell);
	return Py_BuildNone();
}

PyObject* netSendItemDropPacket(PyObject* poSelf, PyObject* poArgs)
{
	TItemPos Cell;
	switch (PyTuple_Size(poArgs))
	{
	case 1:
		if (!PyTuple_GetInteger(poArgs, 0, &Cell.cell))
			return Py_BuildException();
		break;
	case 2:
		if (!PyTuple_GetByte(poArgs, 0, &Cell.window_type))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 1, &Cell.cell))
			return Py_BuildException();
		break;
	default:
		return Py_BuildException();
	}


	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
#ifdef ENABLE_CHEQUE_SYSTEM
	rkNetStream.SendItemDropPacket(Cell, 0, 0);
#else
	rkNetStream.SendItemDropPacket(Cell, 0);
#endif
	return Py_BuildNone();
}

PyObject* netSendItemDropPacketNew(PyObject* poSelf, PyObject* poArgs)
{
	TItemPos Cell;
	int count;
	switch (PyTuple_Size(poArgs))
	{
	case 2:
		if (!PyTuple_GetInteger(poArgs, 0, &Cell.cell))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 1, &count))
			return Py_BuildException();

		break;
	case 3:
		if (!PyTuple_GetByte(poArgs, 0, &Cell.window_type))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 1, &Cell.cell))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 2, &count))
			return Py_BuildException();

		break;
	default:
		return Py_BuildException();
	}
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
#ifdef ENABLE_CHEQUE_SYSTEM
	rkNetStream.SendItemDropPacketNew(Cell, 0, count, 0);
#else
	rkNetStream.SendItemDropPacketNew(Cell, 0, count);
#endif
	return Py_BuildNone();
}

PyObject* netSendElkDropPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iElk;
	if (!PyTuple_GetInteger(poArgs, 0, &iElk))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
#ifdef ENABLE_CHEQUE_SYSTEM
	rkNetStream.SendItemDropPacket(TItemPos(RESERVED_WINDOW, 0), (DWORD)iElk, 0);
#else
	rkNetStream.SendItemDropPacket(TItemPos(RESERVED_WINDOW, 0), (DWORD) iElk);
#endif
	return Py_BuildNone();
}

PyObject* netSendGoldDropPacketNew(PyObject* poSelf, PyObject* poArgs)
{
	int iElk;
	if (!PyTuple_GetInteger(poArgs, 0, &iElk))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
#ifdef ENABLE_CHEQUE_SYSTEM
	rkNetStream.SendItemDropPacketNew(TItemPos(RESERVED_WINDOW, 0), (DWORD)iElk, 0, 0);
#else
	rkNetStream.SendItemDropPacketNew(TItemPos (RESERVED_WINDOW, 0), (DWORD) iElk, 0);
#endif
	return Py_BuildNone();
}

#ifdef ENABLE_CHEQUE_SYSTEM
PyObject* netSendChequeDropPacketNew(PyObject* poSelf, PyObject* poArgs)
{
	int Cheque;
	if (!PyTuple_GetInteger(poArgs, 0, &Cheque))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream = CPythonNetworkStream::Instance();
	rkNetStream.SendItemDropPacketNew(TItemPos(RESERVED_WINDOW, 0), 0, 0, (DWORD)Cheque);
	return Py_BuildNone();
}
#endif

PyObject* netSendItemMovePacket(PyObject* poSelf, PyObject* poArgs)
{
	TItemPos Cell;
	TItemPos ChangeCell;
	int num;

	switch (PyTuple_Size(poArgs))
	{
	case 3:
		if (!PyTuple_GetInteger(poArgs, 0, &Cell.cell))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 1, &ChangeCell.cell))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 2, &num))
			return Py_BuildException();
		break;
	case 5:
		{
			if (!PyTuple_GetByte(poArgs, 0, &Cell.window_type))
				return Py_BuildException();
			if (!PyTuple_GetInteger(poArgs, 1, &Cell.cell))
				return Py_BuildException();
			if (!PyTuple_GetByte(poArgs, 2, &ChangeCell.window_type))
				return Py_BuildException();
			if (!PyTuple_GetInteger(poArgs, 3, &ChangeCell.cell))
				return Py_BuildException();
			if (!PyTuple_GetInteger(poArgs, 4, &num))
				return Py_BuildException();
		}
		break;
	default:
		return Py_BuildException();
	}

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendItemMovePacket(Cell, ChangeCell, (BYTE) num);
	return Py_BuildNone();
}

PyObject* netSendItemPickUpPacket(PyObject* poSelf, PyObject* poArgs)
{
	int vid;
	if (!PyTuple_GetInteger(poArgs, 0, &vid))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendItemPickUpPacket(vid);
	return Py_BuildNone();
}

PyObject* netSendGiveItemPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iTargetVID;
	TItemPos Cell;
	int iItemCount;
	switch (PyTuple_Size(poArgs))
	{
	case 3:
		if (!PyTuple_GetInteger(poArgs, 0, &iTargetVID))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 1, &Cell.cell))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 2, &iItemCount))
			return Py_BuildException();
		break;
	case 4:
		if (!PyTuple_GetInteger(poArgs, 0, &iTargetVID))
			return Py_BuildException();
		if (!PyTuple_GetByte(poArgs, 1, &Cell.window_type))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 2, &Cell.cell))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 3, &iItemCount))
			return Py_BuildException();
		break;
	default:
		break;
	}

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendGiveItemPacket(iTargetVID, Cell, iItemCount);
	return Py_BuildNone();
}

PyObject* netSendShopEndPacket(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendShopEndPacket();
	return Py_BuildNone();
}

PyObject* netSendShopBuyPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iCount;
	if (!PyTuple_GetInteger(poArgs, 0, &iCount))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendShopBuyPacket(iCount);
	return Py_BuildNone();
}

PyObject* netSendShopSellPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotNumber;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotNumber))
		return Py_BuildException();
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendShopSellPacket(iSlotNumber);
	return Py_BuildNone();
}

PyObject* netSendShopSellPacketNew(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotNumber;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotNumber))
		return Py_BuildException();
	int iCount;
	if (!PyTuple_GetInteger(poArgs, 1, &iCount))
		return Py_BuildException();
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendShopSellPacketNew(iSlotNumber, iCount);
	return Py_BuildNone();
}

PyObject* netSendExchangeStartPacket(PyObject* poSelf, PyObject* poArgs)
{
	int vid;
	if (!PyTuple_GetInteger(poArgs, 0, &vid))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendExchangeStartPacket(vid);
	return Py_BuildNone();
}

PyObject* netSendExchangeElkAddPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iElk;
	if (!PyTuple_GetInteger(poArgs, 0, &iElk))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendExchangeElkAddPacket(iElk);
	return Py_BuildNone();
}

#ifdef ENABLE_CHEQUE_SYSTEM
PyObject* netSendExchangeChequeAddPacket(PyObject* poSelf, PyObject* poArgs)
{
	int cheque;
	if (!PyTuple_GetInteger(poArgs, 0, &cheque))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream = CPythonNetworkStream::Instance();
	rkNetStream.SendExchangeChequeAddPacket(cheque);
	return Py_BuildNone();
}
#endif

PyObject* netSendExchangeItemAddPacket(PyObject* poSelf, PyObject* poArgs)
{
	BYTE bWindowType;
	if (!PyTuple_GetInteger(poArgs, 0, &bWindowType))
		return Py_BuildException();
	WORD wSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 1, &wSlotIndex))
		return Py_BuildException();
	int iDisplaySlotIndex;
	if (!PyTuple_GetInteger(poArgs, 2, &iDisplaySlotIndex))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendExchangeItemAddPacket(TItemPos(bWindowType, wSlotIndex), iDisplaySlotIndex);
	return Py_BuildNone();
}

PyObject* netSendExchangeItemDelPacket(PyObject* poSelf, PyObject* poArgs)
{
	int pos;
	if (!PyTuple_GetInteger(poArgs, 0, &pos))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendExchangeItemDelPacket((BYTE) pos);
	return Py_BuildNone();
}

PyObject* netSendExchangeAcceptPacket(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendExchangeAcceptPacket();
	return Py_BuildNone();
}

PyObject* netSendExchangeExitPacket(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SendExchangeExitPacket();
	return Py_BuildNone();
}

PyObject* netExitApplication(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.ExitApplication();
	return Py_BuildNone();
}

PyObject* netExitGame(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.ExitGame();
	return Py_BuildNone();
}

PyObject* netLogOutGame(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.LogOutGame();
	return Py_BuildNone();
}

PyObject* netDisconnect(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.SetOffLinePhase();
	rkNetStream.Disconnect();

	return Py_BuildNone();
}

PyObject* netIsConnect(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	return Py_BuildValue("i", rkNetStream.IsOnline());
}

PyObject* netToggleGameDebugInfo(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.ToggleGameDebugInfo();
	return Py_BuildNone();
}

PyObject* netRegisterEmoticonString(PyObject* poSelf, PyObject* poArgs)
{
	char * pcEmoticonString;
	if (!PyTuple_GetString(poArgs, 0, &pcEmoticonString))
		return Py_BuildException();

	CPythonNetworkStream& rkNetStream=CPythonNetworkStream::Instance();
	rkNetStream.RegisterEmoticonString(pcEmoticonString);
	return Py_BuildNone();
}

PyObject* netSendMessengerAddByVIDPacket(PyObject* poSelf, PyObject* poArgs)
{
	int vid;
	if (!PyTuple_GetInteger(poArgs, 0, &vid))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendMessengerAddByVIDPacket(vid);

	return Py_BuildNone();
}

PyObject* netSendMessengerAddByNamePacket(PyObject* poSelf, PyObject* poArgs)
{
	char * szName;
	if (!PyTuple_GetString(poArgs, 0, &szName))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendMessengerAddByNamePacket(szName);

	return Py_BuildNone();
}

PyObject* netSendMessengerRemovePacket(PyObject* poSelf, PyObject* poArgs)
{
	char * szKey;
	if (!PyTuple_GetString(poArgs, 0, &szKey))
		return Py_BuildException();
	char * szName;
	if (!PyTuple_GetString(poArgs, 1, &szName))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendMessengerRemovePacket(szKey, szName);

	return Py_BuildNone();
}

PyObject* netSendPartyInvitePacket(PyObject* poSelf, PyObject* poArgs)
{
	int vid;
	if (!PyTuple_GetInteger(poArgs, 0, &vid))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendPartyInvitePacket(vid);

	return Py_BuildNone();
}

PyObject* netSendPartyInviteAnswerPacket(PyObject* poSelf, PyObject* poArgs)
{
	int vid;
	if (!PyTuple_GetInteger(poArgs, 0, &vid))
		return Py_BuildException();
	int answer;
	if (!PyTuple_GetInteger(poArgs, 1, &answer))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendPartyInviteAnswerPacket(vid, answer);

	return Py_BuildNone();
}

PyObject* netSendPartyExitPacket(PyObject* poSelf, PyObject* poArgs)
{
	IAbstractPlayer& rPlayer=IAbstractPlayer::GetSingleton();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();

	DWORD dwVID = rPlayer.GetMainCharacterIndex();
	DWORD dwPID;
	if (rPlayer.PartyMemberVIDToPID(dwVID, &dwPID))
		rns.SendPartyRemovePacket(dwPID);

	return Py_BuildNone();
}

PyObject* netSendPartyRemovePacketPID(PyObject* poSelf, PyObject* poArgs)
{
	int pid;
	if (!PyTuple_GetInteger(poArgs, 0, &pid))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendPartyRemovePacket(pid);

	return Py_BuildNone();
}

PyObject* netSendPartyRemovePacketVID(PyObject* poSelf, PyObject* poArgs)
{
	int vid;
	if (!PyTuple_GetInteger(poArgs, 0, &vid))
		return Py_BuildException();

	IAbstractPlayer& rPlayer=IAbstractPlayer::GetSingleton();
	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	DWORD dwPID;
	if (rPlayer.PartyMemberVIDToPID(vid, &dwPID))
		rns.SendPartyRemovePacket(dwPID);

	return Py_BuildNone();
}

PyObject* netSendPartySetStatePacket(PyObject* poSelf, PyObject* poArgs)
{
	int iVID;
	if (!PyTuple_GetInteger(poArgs, 0, &iVID))
		return Py_BuildException();
	int iState;
	if (!PyTuple_GetInteger(poArgs, 1, &iState))
		return Py_BuildException();
	int iFlag;
	if (!PyTuple_GetInteger(poArgs, 2, &iFlag))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendPartySetStatePacket(iVID, iState, iFlag);

	return Py_BuildNone();
}

PyObject* netSendPartyUseSkillPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iSkillIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSkillIndex))
		return Py_BuildException();
	int iVID;
	if (!PyTuple_GetInteger(poArgs, 1, &iVID))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendPartyUseSkillPacket(iSkillIndex, iVID);

	return Py_BuildNone();
}

PyObject* netSendPartyParameterPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iMode;
	if (!PyTuple_GetInteger(poArgs, 0, &iMode))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendPartyParameterPacket(iMode);

	return Py_BuildNone();
}

PyObject* netSendSafeboxSaveMoneyPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iMoney;
	if (!PyTuple_GetInteger(poArgs, 0, &iMoney))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendSafeBoxMoneyPacket(SAFEBOX_MONEY_STATE_SAVE, iMoney);

	return Py_BuildNone();
}

PyObject* netSendSafeboxWithdrawMoneyPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iMoney;
	if (!PyTuple_GetInteger(poArgs, 0, &iMoney))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendSafeBoxMoneyPacket(SAFEBOX_MONEY_STATE_WITHDRAW, iMoney);

	return Py_BuildNone();
}

PyObject* netSendSafeboxCheckinPacket(PyObject* poSelf, PyObject* poArgs)
{
	TItemPos InventoryPos;
	int iSafeBoxPos;

	switch (PyTuple_Size(poArgs))
	{
	case 2:
		InventoryPos.window_type = INVENTORY;
		if (!PyTuple_GetInteger(poArgs, 0, &InventoryPos.cell))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 1, &iSafeBoxPos))
			return Py_BuildException();
		break;
	case 3:
		if (!PyTuple_GetInteger(poArgs, 0, &InventoryPos.window_type))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 1, &InventoryPos.cell))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 2, &iSafeBoxPos))
			return Py_BuildException();
		break;

	}

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendSafeBoxCheckinPacket(InventoryPos, iSafeBoxPos);

	return Py_BuildNone();
}

PyObject* netSendSafeboxCheckoutPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iSafeBoxPos;
	TItemPos InventoryPos;

	switch (PyTuple_Size(poArgs))
	{
	case 2:
		if (!PyTuple_GetInteger(poArgs, 0, &iSafeBoxPos))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 1, &InventoryPos.cell))
			return Py_BuildException();
		break;
	case 3:
		if (!PyTuple_GetInteger(poArgs, 0, &iSafeBoxPos))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 1, &InventoryPos.window_type))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 2, &InventoryPos.cell))
			return Py_BuildException();
		break;
	default:
		break;
	}

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendSafeBoxCheckoutPacket(iSafeBoxPos, InventoryPos);

	return Py_BuildNone();
}

PyObject* netSendSafeboxItemMovePacket(PyObject* poSelf, PyObject* poArgs)
{
	int iSourcePos;
	if (!PyTuple_GetInteger(poArgs, 0, &iSourcePos))
		return Py_BuildException();
	int iTargetPos;
	if (!PyTuple_GetInteger(poArgs, 1, &iTargetPos))
		return Py_BuildException();
	int iCount;
	if (!PyTuple_GetInteger(poArgs, 2, &iCount))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendSafeBoxItemMovePacket(iSourcePos, iTargetPos, iCount);

	return Py_BuildNone();
}

PyObject* netSendMallCheckoutPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iMallPos;
	TItemPos InventoryPos;

	switch (PyTuple_Size(poArgs))
	{
	case 2:
		if (!PyTuple_GetInteger(poArgs, 0, &iMallPos))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 1, &InventoryPos.cell))
			return Py_BuildException();
		break;
	case 3:
		if (!PyTuple_GetInteger(poArgs, 0, &iMallPos))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 1, &InventoryPos.window_type))
			return Py_BuildException();
		if (!PyTuple_GetInteger(poArgs, 2, &InventoryPos.cell))
			return Py_BuildException();
		break;
	default:
		return Py_BuildException();
	}
	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendMallCheckoutPacket(iMallPos, InventoryPos);

	return Py_BuildNone();
}

PyObject* netSendAnswerMakeGuildPacket(PyObject* poSelf, PyObject* poArgs)
{
	char * szName;
	if (!PyTuple_GetString(poArgs, 0, &szName))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendAnswerMakeGuildPacket(szName);

	return Py_BuildNone();
}

PyObject* netSendQuestInputStringPacket(PyObject* poSelf, PyObject* poArgs)
{
	char * szString;
	if (!PyTuple_GetString(poArgs, 0, &szString))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendQuestInputStringPacket(szString);

	return Py_BuildNone();
}

PyObject* netSendQuestConfirmPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iAnswer;
	if (!PyTuple_GetInteger(poArgs, 0, &iAnswer))
		return Py_BuildException();
	int iPID;
	if (!PyTuple_GetInteger(poArgs, 1, &iPID))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendQuestConfirmPacket(iAnswer, iPID);

	return Py_BuildNone();
}

PyObject* netSendGuildAddMemberPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iVID;
	if (!PyTuple_GetInteger(poArgs, 0, &iVID))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildAddMemberPacket(iVID);

	return Py_BuildNone();
}

PyObject* netSendGuildRemoveMemberPacket(PyObject* poSelf, PyObject* poArgs)
{
	char * szKey;
	if (!PyTuple_GetString(poArgs, 0, &szKey))
		return Py_BuildException();

	CPythonGuild::TGuildMemberData * pGuildMemberData;
	if (!CPythonGuild::Instance().GetMemberDataPtrByName(szKey, &pGuildMemberData))
	{
		TraceError("netSendGuildRemoveMemberPacket(szKey=%s) - Can't Find Guild Member\n", szKey);
		return Py_BuildNone();
	}

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildRemoveMemberPacket(pGuildMemberData->dwPID);

	return Py_BuildNone();
}

PyObject* netSendGuildChangeGradeNamePacket(PyObject* poSelf, PyObject* poArgs)
{
	int iGradeNumber;
	if (!PyTuple_GetInteger(poArgs, 0, &iGradeNumber))
		return Py_BuildException();
	char * szGradeName;
	if (!PyTuple_GetString(poArgs, 1, &szGradeName))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildChangeGradeNamePacket(iGradeNumber, szGradeName);

	return Py_BuildNone();
}

PyObject* netSendGuildChangeGradeAuthorityPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iGradeNumber;
	if (!PyTuple_GetInteger(poArgs, 0, &iGradeNumber))
		return Py_BuildException();
	int iAuthority;
	if (!PyTuple_GetInteger(poArgs, 1, &iAuthority))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildChangeGradeAuthorityPacket(iGradeNumber, iAuthority);

	return Py_BuildNone();
}

PyObject* netSendGuildOfferPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iExperience;
	if (!PyTuple_GetInteger(poArgs, 0, &iExperience))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildOfferPacket(iExperience);

	return Py_BuildNone();
}

PyObject* netSnedGuildPostCommentPacket(PyObject* poSelf, PyObject* poArgs)
{
	char * szComment;
	if (!PyTuple_GetString(poArgs, 0, &szComment))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildPostCommentPacket(szComment);

	return Py_BuildNone();
}

PyObject* netSnedGuildDeleteCommentPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildDeleteCommentPacket(iIndex);

	return Py_BuildNone();
}

PyObject* netSendGuildRefreshCommentsPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iHightestIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iHightestIndex))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildRefreshCommentsPacket(iHightestIndex);

	return Py_BuildNone();
}

PyObject* netSendGuildChangeMemberGradePacket(PyObject* poSelf, PyObject* poArgs)
{
	int iPID;
	if (!PyTuple_GetInteger(poArgs, 0, &iPID))
		return Py_BuildException();
	int iGradeNumber;
	if (!PyTuple_GetInteger(poArgs, 1, &iGradeNumber))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildChangeMemberGradePacket(iPID, iGradeNumber);

	return Py_BuildNone();
}

PyObject* netSendGuildUseSkillPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iSkillID;
	if (!PyTuple_GetInteger(poArgs, 0, &iSkillID))
		return Py_BuildException();
	int iTargetVID;
	if (!PyTuple_GetInteger(poArgs, 1, &iTargetVID))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildUseSkillPacket(iSkillID, iTargetVID);

	return Py_BuildNone();
}

PyObject* netSendGuildChangeMemberGeneralPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iPID;
	if (!PyTuple_GetInteger(poArgs, 0, &iPID))
		return Py_BuildException();
	int iFlag;
	if (!PyTuple_GetInteger(poArgs, 1, &iFlag))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildChangeMemberGeneralPacket(iPID, iFlag);

	return Py_BuildNone();
}

PyObject* netSendGuildInviteAnswerPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iGuildID;
	if (!PyTuple_GetInteger(poArgs, 0, &iGuildID))
		return Py_BuildException();
	int iAnswer;
	if (!PyTuple_GetInteger(poArgs, 1, &iAnswer))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildInviteAnswerPacket(iGuildID, iAnswer);

	return Py_BuildNone();
}

PyObject* netSendGuildChargeGSPPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iGSP;
	if (!PyTuple_GetInteger(poArgs, 0, &iGSP))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildChargeGSPPacket(iGSP);

	return Py_BuildNone();
}

PyObject* netSendGuildDepositMoneyPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iGSP;
	if (!PyTuple_GetInteger(poArgs, 0, &iGSP))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildDepositMoneyPacket(iGSP);

	return Py_BuildNone();
}

PyObject* netSendGuildWithdrawMoneyPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iGSP;
	if (!PyTuple_GetInteger(poArgs, 0, &iGSP))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendGuildWithdrawMoneyPacket(iGSP);

	return Py_BuildNone();
}

PyObject* netSendRequestRefineInfoPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BuildException();

//	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
//	rns.SendRequestRefineInfoPacket(iSlotIndex);
	assert(!"netSendRequestRefineInfoPacket - This function is not used anymore");

	return Py_BuildNone();
}

PyObject* netSendRefinePacket(PyObject* poSelf, PyObject* poArgs)
{
	int iSlotIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iSlotIndex))
		return Py_BuildException();
	int iType;
	if (!PyTuple_GetInteger(poArgs, 1, &iType))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendRefinePacket(iSlotIndex, iType);

	return Py_BuildNone();
}

PyObject* netSendSelectItemPacket(PyObject* poSelf, PyObject* poArgs)
{
	int iItemPos;
	if (!PyTuple_GetInteger(poArgs, 0, &iItemPos))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.SendSelectItemPacket(iItemPos);

	return Py_BuildNone();
}

PyObject* netSetPacketSequenceMode(PyObject* poSelf, PyObject* poArgs)
{
	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	CAccountConnector & rkAccountConnector = CAccountConnector::Instance();
	rns.SetPacketSequenceMode(true);
	rkAccountConnector.SetPacketSequenceMode(true);

	return Py_BuildNone();
}

PyObject* netSetEmpireLanguageMode(PyObject* poSelf, PyObject* poArgs)
{
	int iMode;
	if (!PyTuple_GetInteger(poArgs, 0, &iMode))
		return Py_BuildException();

	//CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	gs_bEmpireLanuageEnable = iMode;

	return Py_BuildNone();
}

PyObject* netSetSkillGroupFake(PyObject* poSelf, PyObject* poArgs)
{
	int iIndex;
	if (!PyTuple_GetInteger(poArgs, 0, &iIndex))
		return Py_BuildException();

	CPythonNetworkStream& rns=CPythonNetworkStream::Instance();
	rns.__TEST_SetSkillGroupFake(iIndex);

	return Py_BuildNone();
}

#include "GuildMarkUploader.h"
#include "GuildMarkDownloader.h"

PyObject* netSendGuildSymbol(PyObject* poSelf, PyObject* poArgs)
{
	char * szIP;
	if (!PyTuple_GetString(poArgs, 0, &szIP))
		return Py_BuildException();
	int iPort;
	if (!PyTuple_GetInteger(poArgs, 1, &iPort))
		return Py_BuildException();
	char * szFileName;
	if (!PyTuple_GetString(poArgs, 2, &szFileName))
		return Py_BuildException();
	int iGuildID;
	if (!PyTuple_GetInteger(poArgs, 3, &iGuildID))
		return Py_BuildException();

	CNetworkAddress kAddress;
	kAddress.Set(szIP, iPort);

	UINT uiError;

	CGuildMarkUploader& rkGuildMarkUploader=CGuildMarkUploader::Instance();
	if (!rkGuildMarkUploader.ConnectToSendSymbol(kAddress, 0, 0, iGuildID, szFileName, &uiError))
	{
		assert(!"Failed connecting to send symbol");
	}

	return Py_BuildNone();
}

PyObject* netDisconnectUploader(PyObject* poSelf, PyObject* poArgs)
{
	CGuildMarkUploader& rkGuildMarkUploader=CGuildMarkUploader::Instance();
	rkGuildMarkUploader.Disconnect();
	return Py_BuildNone();
}

PyObject* netRecvGuildSymbol(PyObject* poSelf, PyObject* poArgs)
{
	char * szIP;
	if (!PyTuple_GetString(poArgs, 0, &szIP))
		return Py_BuildException();
	int iPort;
	if (!PyTuple_GetInteger(poArgs, 1, &iPort))
		return Py_BuildException();
	int iGuildID;
	if (!PyTuple_GetInteger(poArgs, 2, &iGuildID))
		return Py_BuildException();

	CNetworkAddress kAddress;
	kAddress.Set(szIP, iPort);

	std::vector<DWORD> kVec_dwGuildID;
	kVec_dwGuildID.clear();
	kVec_dwGuildID.push_back(iGuildID);

	// @fixme006
	if (kVec_dwGuildID.size()>0)
	{
		CGuildMarkDownloader& rkGuildMarkDownloader=CGuildMarkDownloader::Instance();
		if (!rkGuildMarkDownloader.ConnectToRecvSymbol(kAddress, 0, 0, kVec_dwGuildID))
		{
			assert(!"Failed connecting to recv symbol");
		}
	}

	return Py_BuildNone();
}

PyObject* netRegisterErrorLog(PyObject* poSelf, PyObject* poArgs)
{
	char * szLog;
	if (!PyTuple_GetString(poArgs, 0, &szLog))
		return Py_BuildException();

	return Py_BuildNone();
}

#ifdef ENABLE_FISH_EVENT
PyObject* netSendFishBoxUse(PyObject* poSelf, PyObject* poArgs)
{
	int iWindow;
	if (!PyTuple_GetInteger(poArgs, 0, &iWindow))
		return Py_BuildException();
	
	int iCell;
	if (!PyTuple_GetInteger(poArgs, 1, &iCell))
		return Py_BuildException();

	CPythonNetworkStream::Instance().SendFishBoxUse(iWindow, iCell);
	return Py_BuildNone();
}
PyObject* netSendFishShapeAdd(PyObject* poSelf, PyObject* poArgs)
{
	int iShapePos;
	if (!PyTuple_GetInteger(poArgs, 0, &iShapePos))
		return Py_BuildException();

	CPythonNetworkStream::Instance().SendFishShapeAdd(iShapePos);

	return Py_BuildNone();
}
#endif

// BUILD-COMPAT (mirror only): the shipped python calls these; log once and return None.
static PyObject* compat_net_ClearServerInfo(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.ClearServerInfo"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_ClosePrivateShopSearchWindow(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.ClosePrivateShopSearchWindow"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_DisableLeftSeatLogOutState(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.DisableLeftSeatLogOutState"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_ExitGameLanguageChange(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.ExitGameLanguageChange"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_GetChannelCount(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.GetChannelCount"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_GetChannelName(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.GetChannelName"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_GetChannelNumber(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.GetChannelNumber"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_GetLoginID(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.GetLoginID"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_GetMapIndex(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.GetMapIndex"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_IsLeftSeatLogOutState(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.IsLeftSeatLogOutState"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_MoveChannelGame(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.MoveChannelGame"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_RegisterEmoticonType(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.RegisterEmoticonType"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_RequestPostAddData(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.RequestPostAddData"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_RequestTargetInfo(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.RequestTargetInfo"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendAcceRefineAccept(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendAcceRefineAccept"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendAcceRefineCancel(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendAcceRefineCancel"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendAcceRefineCheckIn(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendAcceRefineCheckIn"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendAcceRefineCheckOut(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendAcceRefineCheckOut"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendAttr67AddPacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendAttr67AddPacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendAttr67ClosePacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendAttr67ClosePacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendAuraRefineAccept(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendAuraRefineAccept"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendAuraRefineCancel(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendAuraRefineCancel"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendAuraRefineCheckIn(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendAuraRefineCheckIn"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendAuraRefineCheckOut(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendAuraRefineCheckOut"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendChagedItemAttributePacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendChagedItemAttributePacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendChangeLookAccept(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendChangeLookAccept"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendChangeLookCancel(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendChangeLookCancel"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendChangeLookCheckIn(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendChangeLookCheckIn"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendChangeLookCheckInFreeYangItem(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendChangeLookCheckInFreeYangItem"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendChangeLookCheckOut(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendChangeLookCheckOut"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendChangeLookCheckOutFreeYangItem(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendChangeLookCheckOutFreeYangItem"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendCommandPacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendCommandPacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendCubeClose(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendCubeClose"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendCubeMake(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendCubeMake"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendExtendInvenButtonClick(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendExtendInvenButtonClick"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendExtendInvenUpgrade(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendExtendInvenUpgrade"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendFlowerEventExchange(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendFlowerEventExchange"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendFlowerEventRequestInfo(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendFlowerEventRequestInfo"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGemShopBuy(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGemShopBuy"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGemShopClose(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGemShopClose"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGemShopRefresh(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGemShopRefresh"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGemShopSlotAdd(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGemShopSlotAdd"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildAttendancePacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildAttendancePacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildBankCheckOut(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildBankCheckOut"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildBankCheckin(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildBankCheckin"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildBankClose(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildBankClose"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildBankInfoOpen(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildBankInfoOpen"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildBankMove(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildBankMove"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildBankOpen(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildBankOpen"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildChangeMaster(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildChangeMaster"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildDonateClosePacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildDonateClosePacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildDonateOpenPacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildDonateOpenPacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildDonatePacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildDonatePacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildGoldInOut(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildGoldInOut"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildGoldInOutWindowOpen(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildGoldInOutWindowOpen"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildLandAbandon(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildLandAbandon"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendGuildMemberOut(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendGuildMemberOut"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendItemCombinationPacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendItemCombinationPacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendItemCombinationPacketCancel(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendItemCombinationPacketCancel"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendItemDestroyPacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendItemDestroyPacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendLeftSeatOffPacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendLeftSeatOffPacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendLeftSeatWaitTimeIndexPacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendLeftSeatWaitTimeIndexPacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendLootingSettings(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendLootingSettings"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMailBoxClose(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMailBoxClose"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMessengerBlockAddByNamePacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMessengerBlockAddByNamePacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMessengerBlockAddByVIDPacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMessengerBlockAddByVIDPacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMessengerBlockRemoveByVIDPacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMessengerBlockRemoveByVIDPacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMessengerBlockRemovePacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMessengerBlockRemovePacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameCatchKing(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameCatchKing"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameCatchKingRequestQuestFlag(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameCatchKingRequestQuestFlag"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameRouletteClose(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameRouletteClose"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameRouletteEnd(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameRouletteEnd"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameRouletteRequest(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameRouletteRequest"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameRouletteStart(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameRouletteStart"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameRumiDeckCardClick(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameRumiDeckCardClick"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameRumiExit(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameRumiExit"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameRumiFieldCardClick(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameRumiFieldCardClick"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameRumiHandCardClick(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameRumiHandCardClick"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameRumiRequestQuestFlag(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameRumiRequestQuestFlag"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameRumiStart(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameRumiStart"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameYutnoriCharClick(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameYutnoriCharClick"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameYutnoriGiveup(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameYutnoriGiveup"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameYutnoriMove(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameYutnoriMove"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameYutnoriProb(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameYutnoriProb"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameYutnoriRequestComAction(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameYutnoriRequestComAction"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameYutnoriRequestQuestFlag(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameYutnoriRequestQuestFlag"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameYutnoriReward(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameYutnoriReward"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameYutnoriStart(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameYutnoriStart"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMiniGameYutnoriThrow(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMiniGameYutnoriThrow"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMyShopDecoSet(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMyShopDecoSet"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendMyShopDecoState(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendMyShopDecoState"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendPostAllDelete(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendPostAllDelete"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendPostAllGetItems(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendPostAllGetItems"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendPostDelete(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendPostDelete"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendPostGetItems(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendPostGetItems"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendPostWrite(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendPostWrite"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendPostWriteConfirm(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendPostWriteConfirm"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendPrivateShopSearchInfo(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendPrivateShopSearchInfo"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendPrivateShopSearchInfoSub(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendPrivateShopSearchInfoSub"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendPrivateShopSerchBuyItem(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendPrivateShopSerchBuyItem"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendQuestInputStringLongPacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendQuestInputStringLongPacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendRefineElementPacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendRefineElementPacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendRequestApplicant(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendRequestApplicant"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendRequestApplicantGuildList(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendRequestApplicantGuildList"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendRequestApplicantList(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendRequestApplicantList"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendRequestGuildInfos(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendRequestGuildInfos"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendRequestGuildList(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendRequestGuildList"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendRequestSearchGuild(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendRequestSearchGuild"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendSelectMetinStone(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendSelectMetinStone"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendSkillBookCombinationPacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendSkillBookCombinationPacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendSnowflakeStickEventRequestExchangeMount(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendSnowflakeStickEventRequestExchangeMount"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendSnowflakeStickEventRequestExchangePet(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendSnowflakeStickEventRequestExchangePet"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendSnowflakeStickEventRequestExchangeStick(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendSnowflakeStickEventRequestExchangeStick"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendSnowflakeStickEventRequestInfo(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendSnowflakeStickEventRequestInfo"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SendStrangePacket(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SendStrangePacket"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SetChannelName(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SetChannelName"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SetMapIndex(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SetMapIndex"); }
	Py_RETURN_NONE;
}
static PyObject* compat_net_SetServerName(PyObject* /*poSelf*/, PyObject* /*poArgs*/)
{
	static bool s_bReported = false;
	if (!s_bReported) { s_bReported = true; TraceError("python-compat: missing net.SetServerName"); }
	Py_RETURN_NONE;
}

void initnet()
{
	// The modern tree never starts Winsock: WSAStartup exists only in EterLib/NetDevice.cpp and
	// nothing calls it, so the first socket() returns INVALID_SOCKET and every connect fails
	// silently (no socket is ever created, no error is logged). Run 53305353644 proved it: the
	// client called ConnectToAccountServer with the right address and ports, the trace showed
	// keep=1, and not one socket appeared in ten seconds of sampling. Start it here, before any
	// stream can be opened.
	{
		static bool s_bWSAStarted = false;
		if (!s_bWSAStarted)
		{
			WSADATA wsaData;
			if (WSAStartup(MAKEWORD(1, 1), &wsaData) != 0)
				TraceError("initnet: WSAStartup failed err=%d", WSAGetLastError());
			else
			{
				s_bWSAStarted = true;
				TraceError("DBG initnet: WSAStartup ok, winsock=%d.%d", (int)LOBYTE(wsaData.wVersion), (int)HIBYTE(wsaData.wVersion));
			}
		}
	}

	static PyMethodDef s_methods[] =
	{
		{ "GetBettingGuildWarValue",			netGetBettingGuildWarValue,				METH_VARARGS },
		{ "EnableChatInsultFilter",				netEnableChatInsultFilter,				METH_VARARGS },
		{ "SetServerInfo",						netSetServerInfo,						METH_VARARGS },
		{ "GetServerInfo",						netGetServerInfo,						METH_VARARGS },
		{ "PreserveServerCommand",				netPreserveServerCommand,				METH_VARARGS },
		{ "GetPreservedServerCommand",			netGetPreservedServerCommand,			METH_VARARGS },

		{ "StartGame",							netStartGame,							METH_VARARGS },
		{ "Warp",								netWarp,								METH_VARARGS },
		{ "IsTest",								netIsTest,								METH_VARARGS },
		{ "SetMarkServer",						netSetMarkServer,						METH_VARARGS },
		{ "IsChatInsultIn",						netIsChatInsultIn,						METH_VARARGS },
		{ "IsInsultIn",							netIsInsultIn,							METH_VARARGS },
		{ "LoadInsultList",						netLoadInsultList,						METH_VARARGS },
		{ "UploadMark",							netUploadMark,							METH_VARARGS },
		{ "UploadSymbol",						netUploadSymbol,						METH_VARARGS },
		{ "GetGuildID",							netGetGuildID,							METH_VARARGS },
		{ "GetEmpireID",						netGetEmpireID,							METH_VARARGS },
		{ "GetMainActorVID",					netGetMainActorVID,						METH_VARARGS },
		{ "GetMainActorRace",					netGetMainActorRace,					METH_VARARGS },
		{ "GetMainActorEmpire",					netGetMainActorEmpire,					METH_VARARGS },
		{ "GetMainActorSkillGroup",				netGetMainActorSkillGroup,				METH_VARARGS },
		{ "GetAccountCharacterSlotDataInteger",	netGetAccountCharacterSlotDataInteger,	METH_VARARGS },
		{ "GetAccountCharacterSlotDataString",	netGetAccountCharacterSlotDataString,	METH_VARARGS },

		// FIELD_MUSIC
		{ "GetFieldMusicFileName",				netGetFieldMusicFileName,				METH_VARARGS },
		{ "GetFieldMusicVolume",				netGetFieldMusicVolume,					METH_VARARGS },
		// END_OF_FIELD_MUSIC

		{ "ToggleGameDebugInfo",				netToggleGameDebugInfo,					METH_VARARGS },
		{ "SetLoginInfo",						netSetLoginInfo,						METH_VARARGS },
		{ "SetPhaseWindow",						netSetPhaseWindow,						METH_VARARGS },
		{ "ClearPhaseWindow",					netClearPhaseWindow,					METH_VARARGS },
		{ "SetServerCommandParserWindow",		netSetServerCommandParserWindow,		METH_VARARGS },
		{ "SetAccountConnectorHandler",			netSetAccountConnectorHandler,			METH_VARARGS },
		{ "SetHandler",							netSetHandler,							METH_VARARGS },
		{ "SetTCPRecvBufferSize",				netSetTCPRecvBufferSize,				METH_VARARGS },
		{ "SetTCPSendBufferSize",				netSetTCPSendBufferSize,				METH_VARARGS },
		{ "SetUDPRecvBufferSize",				netSetUDPRecvBufferSize,				METH_VARARGS },
		{ "DirectEnter",						netDirectEnter,							METH_VARARGS },

		{ "LogOutGame",							netLogOutGame,							METH_VARARGS },
		{ "ExitGame",							netExitGame,							METH_VARARGS },
		{ "ExitApplication",					netExitApplication,						METH_VARARGS },
		{ "ConnectTCP",							netConnectTCP,							METH_VARARGS },
		{ "ConnectUDP",							netConnectUDP,							METH_VARARGS },
		{ "ConnectToAccountServer",				netConnectToAccountServer,				METH_VARARGS },

		{ "SendLoginPacket",					netSendLoginPacket,						METH_VARARGS },
		{ "SendChinaMatrixCardPacket",			netSendChinaMatrixCardPacket,			METH_VARARGS },
		{ "SendRunupMatrixCardPacket",			netSendRunupMatrixCardPacket,			METH_VARARGS },
		{ "SendNEWCIBNPasspodAnswerPacket",		netSendNEWCIBNPasspodAnswerPacket,		METH_VARARGS },
		{ "SendSelectEmpirePacket",				netSendSelectEmpirePacket,				METH_VARARGS },
		{ "SendSelectCharacterPacket",			netSendSelectCharacterPacket,			METH_VARARGS },
		{ "SendChangeNamePacket",				netSendChangeNamePacket,				METH_VARARGS },
		{ "SendCreateCharacterPacket",			netSendCreateCharacterPacket,			METH_VARARGS },
		{ "SendDestroyCharacterPacket",			netSendDestroyCharacterPacket,			METH_VARARGS },
		{ "SendEnterGamePacket",				netSendEnterGamePacket,					METH_VARARGS },

		{ "SendItemUsePacket",					netSendItemUsePacket,					METH_VARARGS },
		{ "SendItemUseToItemPacket",			netSendItemUseToItemPacket,				METH_VARARGS },
		{ "SendItemDropPacket",					netSendItemDropPacket,					METH_VARARGS },
		{ "SendItemDropPacketNew",				netSendItemDropPacketNew,				METH_VARARGS },
		{ "SendElkDropPacket",					netSendElkDropPacket,					METH_VARARGS },
		{ "SendGoldDropPacketNew",				netSendGoldDropPacketNew,				METH_VARARGS },
#ifdef ENABLE_CHEQUE_SYSTEM
		{ "SendGoldChequePacketNew",			netSendChequeDropPacketNew,				METH_VARARGS },
#endif		
		{ "SendItemMovePacket",					netSendItemMovePacket,					METH_VARARGS },
		{ "SendItemPickUpPacket",				netSendItemPickUpPacket,				METH_VARARGS },
		{ "SendGiveItemPacket",					netSendGiveItemPacket,					METH_VARARGS },

		{ "SetOfflinePhase",					netSetOfflinePhase,						METH_VARARGS },
		{ "Disconnect",							netDisconnect,							METH_VARARGS },
		{ "IsConnect",							netIsConnect,							METH_VARARGS },

		{ "SendChatPacket",						netSendChatPacket,						METH_VARARGS },
		{ "SendEmoticon",						netSendEmoticon,						METH_VARARGS },
		{ "SendWhisperPacket",					netSendWhisperPacket,					METH_VARARGS },
		{ "SendMobileMessagePacket",			netSendMobileMessagePacket,				METH_VARARGS },

		{ "SendCharacterPositionPacket",		netSendCharacterPositionPacket,			METH_VARARGS },

		{ "SendShopEndPacket",					netSendShopEndPacket,					METH_VARARGS },
		{ "SendShopBuyPacket",					netSendShopBuyPacket,					METH_VARARGS },
		{ "SendShopSellPacket",					netSendShopSellPacket,					METH_VARARGS },
		{ "SendShopSellPacketNew",				netSendShopSellPacketNew,				METH_VARARGS },

		{ "SendExchangeStartPacket",			netSendExchangeStartPacket,				METH_VARARGS },
		{ "SendExchangeItemAddPacket",			netSendExchangeItemAddPacket,			METH_VARARGS },
		{ "SendExchangeItemDelPacket",			netSendExchangeItemDelPacket,			METH_VARARGS },
		{ "SendExchangeElkAddPacket",			netSendExchangeElkAddPacket,			METH_VARARGS },
#ifdef ENABLE_CHEQUE_SYSTEM
		{ "SendExchangeChequeAddPacket",		netSendExchangeChequeAddPacket,			METH_VARARGS },
#endif		
		{ "SendExchangeAcceptPacket",			netSendExchangeAcceptPacket,			METH_VARARGS },
		{ "SendExchangeExitPacket",				netSendExchangeExitPacket,				METH_VARARGS },

		{ "SendOnClickPacket",					netOnClickPacket,						METH_VARARGS },

		// Emoticon String
		{ "RegisterEmoticonString",				netRegisterEmoticonString,				METH_VARARGS },

		// Messenger
		{ "SendMessengerAddByVIDPacket",		netSendMessengerAddByVIDPacket,			METH_VARARGS },
		{ "SendMessengerAddByNamePacket",		netSendMessengerAddByNamePacket,		METH_VARARGS },
		{ "SendMessengerRemovePacket",			netSendMessengerRemovePacket,			METH_VARARGS },

		// Party
		{ "SendPartyInvitePacket",				netSendPartyInvitePacket,				METH_VARARGS },
		{ "SendPartyInviteAnswerPacket",		netSendPartyInviteAnswerPacket,			METH_VARARGS },
		{ "SendPartyExitPacket",				netSendPartyExitPacket,					METH_VARARGS },
		{ "SendPartyRemovePacket",				netSendPartyRemovePacketPID,			METH_VARARGS },
		{ "SendPartyRemovePacketPID",			netSendPartyRemovePacketPID,			METH_VARARGS },
		{ "SendPartyRemovePacketVID",			netSendPartyRemovePacketVID,			METH_VARARGS },
		{ "SendPartySetStatePacket",			netSendPartySetStatePacket,				METH_VARARGS },
		{ "SendPartyUseSkillPacket",			netSendPartyUseSkillPacket,				METH_VARARGS },
		{ "SendPartyParameterPacket",			netSendPartyParameterPacket,			METH_VARARGS },

		// Safebox
		{ "SendSafeboxSaveMoneyPacket",			netSendSafeboxSaveMoneyPacket,			METH_VARARGS },
		{ "SendSafeboxWithdrawMoneyPacket",		netSendSafeboxWithdrawMoneyPacket,		METH_VARARGS },
		{ "SendSafeboxCheckinPacket",			netSendSafeboxCheckinPacket,			METH_VARARGS },
		{ "SendSafeboxCheckoutPacket",			netSendSafeboxCheckoutPacket,			METH_VARARGS },
		{ "SendSafeboxItemMovePacket",			netSendSafeboxItemMovePacket,			METH_VARARGS },

		// Mall
		{ "SendMallCheckoutPacket",				netSendMallCheckoutPacket,				METH_VARARGS },

		// Guild
		{ "SendAnswerMakeGuildPacket",				netSendAnswerMakeGuildPacket,				METH_VARARGS },
		{ "SendQuestInputStringPacket",				netSendQuestInputStringPacket,				METH_VARARGS },
		{ "SendQuestConfirmPacket",					netSendQuestConfirmPacket,					METH_VARARGS },
		{ "SendGuildAddMemberPacket",				netSendGuildAddMemberPacket,				METH_VARARGS },
		{ "SendGuildRemoveMemberPacket",			netSendGuildRemoveMemberPacket,				METH_VARARGS },
		{ "SendGuildChangeGradeNamePacket",			netSendGuildChangeGradeNamePacket,			METH_VARARGS },
		{ "SendGuildChangeGradeAuthorityPacket",	netSendGuildChangeGradeAuthorityPacket,		METH_VARARGS },
		{ "SendGuildOfferPacket",					netSendGuildOfferPacket,					METH_VARARGS },
		{ "SendGuildPostCommentPacket",				netSnedGuildPostCommentPacket,				METH_VARARGS },
		{ "SendGuildDeleteCommentPacket",			netSnedGuildDeleteCommentPacket,			METH_VARARGS },
		{ "SendGuildRefreshCommentsPacket",			netSendGuildRefreshCommentsPacket,			METH_VARARGS },
		{ "SendGuildChangeMemberGradePacket",		netSendGuildChangeMemberGradePacket,		METH_VARARGS },
		{ "SendGuildUseSkillPacket",				netSendGuildUseSkillPacket,					METH_VARARGS },
		{ "SendGuildChangeMemberGeneralPacket",		netSendGuildChangeMemberGeneralPacket,		METH_VARARGS },
		{ "SendGuildInviteAnswerPacket",			netSendGuildInviteAnswerPacket,				METH_VARARGS },
		{ "SendGuildChargeGSPPacket",				netSendGuildChargeGSPPacket,				METH_VARARGS },
		{ "SendGuildDepositMoneyPacket",			netSendGuildDepositMoneyPacket,				METH_VARARGS },
		{ "SendGuildWithdrawMoneyPacket",			netSendGuildWithdrawMoneyPacket,			METH_VARARGS },

		// Refine
		{ "SendRequestRefineInfoPacket",			netSendRequestRefineInfoPacket,				METH_VARARGS },
		{ "SendRefinePacket",						netSendRefinePacket,						METH_VARARGS },
		{ "SendSelectItemPacket",					netSendSelectItemPacket,					METH_VARARGS },

		// SYSTEM
		{ "SetPacketSequenceMode",					netSetPacketSequenceMode,					METH_VARARGS },
		{ "SetEmpireLanguageMode",					netSetEmpireLanguageMode,					METH_VARARGS },

		// For Test
		{ "SetSkillGroupFake",						netSetSkillGroupFake,						METH_VARARGS },

		// Guild Symbol
		{ "SendGuildSymbol",						netSendGuildSymbol,							METH_VARARGS },
		{ "DisconnectUploader",						netDisconnectUploader,						METH_VARARGS },
		{ "RecvGuildSymbol",						netRecvGuildSymbol,							METH_VARARGS },

		// Log
		{ "RegisterErrorLog",						netRegisterErrorLog,						METH_VARARGS },

#ifdef ENABLE_FISH_EVENT
		// fish event 17.3
		{ "SendUseFishBox",							netSendFishBoxUse,							METH_VARARGS },
		{ "SendAddFishBox",							netSendFishShapeAdd,						METH_VARARGS },
#endif

		{ "ClearServerInfo",	compat_net_ClearServerInfo,	METH_VARARGS },
		{ "ClosePrivateShopSearchWindow",	compat_net_ClosePrivateShopSearchWindow,	METH_VARARGS },
		{ "DisableLeftSeatLogOutState",	compat_net_DisableLeftSeatLogOutState,	METH_VARARGS },
		{ "ExitGameLanguageChange",	compat_net_ExitGameLanguageChange,	METH_VARARGS },
		{ "GetChannelCount",	compat_net_GetChannelCount,	METH_VARARGS },
		{ "GetChannelName",	compat_net_GetChannelName,	METH_VARARGS },
		{ "GetChannelNumber",	compat_net_GetChannelNumber,	METH_VARARGS },
		{ "GetLoginID",	compat_net_GetLoginID,	METH_VARARGS },
		{ "GetMapIndex",	compat_net_GetMapIndex,	METH_VARARGS },
		{ "IsLeftSeatLogOutState",	compat_net_IsLeftSeatLogOutState,	METH_VARARGS },
		{ "MoveChannelGame",	compat_net_MoveChannelGame,	METH_VARARGS },
		{ "RegisterEmoticonType",	compat_net_RegisterEmoticonType,	METH_VARARGS },
		{ "RequestPostAddData",	compat_net_RequestPostAddData,	METH_VARARGS },
		{ "RequestTargetInfo",	compat_net_RequestTargetInfo,	METH_VARARGS },
		{ "SendAcceRefineAccept",	compat_net_SendAcceRefineAccept,	METH_VARARGS },
		{ "SendAcceRefineCancel",	compat_net_SendAcceRefineCancel,	METH_VARARGS },
		{ "SendAcceRefineCheckIn",	compat_net_SendAcceRefineCheckIn,	METH_VARARGS },
		{ "SendAcceRefineCheckOut",	compat_net_SendAcceRefineCheckOut,	METH_VARARGS },
		{ "SendAttr67AddPacket",	compat_net_SendAttr67AddPacket,	METH_VARARGS },
		{ "SendAttr67ClosePacket",	compat_net_SendAttr67ClosePacket,	METH_VARARGS },
		{ "SendAuraRefineAccept",	compat_net_SendAuraRefineAccept,	METH_VARARGS },
		{ "SendAuraRefineCancel",	compat_net_SendAuraRefineCancel,	METH_VARARGS },
		{ "SendAuraRefineCheckIn",	compat_net_SendAuraRefineCheckIn,	METH_VARARGS },
		{ "SendAuraRefineCheckOut",	compat_net_SendAuraRefineCheckOut,	METH_VARARGS },
		{ "SendChagedItemAttributePacket",	compat_net_SendChagedItemAttributePacket,	METH_VARARGS },
		{ "SendChangeLookAccept",	compat_net_SendChangeLookAccept,	METH_VARARGS },
		{ "SendChangeLookCancel",	compat_net_SendChangeLookCancel,	METH_VARARGS },
		{ "SendChangeLookCheckIn",	compat_net_SendChangeLookCheckIn,	METH_VARARGS },
		{ "SendChangeLookCheckInFreeYangItem",	compat_net_SendChangeLookCheckInFreeYangItem,	METH_VARARGS },
		{ "SendChangeLookCheckOut",	compat_net_SendChangeLookCheckOut,	METH_VARARGS },
		{ "SendChangeLookCheckOutFreeYangItem",	compat_net_SendChangeLookCheckOutFreeYangItem,	METH_VARARGS },
		{ "SendCommandPacket",	compat_net_SendCommandPacket,	METH_VARARGS },
		{ "SendCubeClose",	compat_net_SendCubeClose,	METH_VARARGS },
		{ "SendCubeMake",	compat_net_SendCubeMake,	METH_VARARGS },
		{ "SendExtendInvenButtonClick",	compat_net_SendExtendInvenButtonClick,	METH_VARARGS },
		{ "SendExtendInvenUpgrade",	compat_net_SendExtendInvenUpgrade,	METH_VARARGS },
		{ "SendFlowerEventExchange",	compat_net_SendFlowerEventExchange,	METH_VARARGS },
		{ "SendFlowerEventRequestInfo",	compat_net_SendFlowerEventRequestInfo,	METH_VARARGS },
		{ "SendGemShopBuy",	compat_net_SendGemShopBuy,	METH_VARARGS },
		{ "SendGemShopClose",	compat_net_SendGemShopClose,	METH_VARARGS },
		{ "SendGemShopRefresh",	compat_net_SendGemShopRefresh,	METH_VARARGS },
		{ "SendGemShopSlotAdd",	compat_net_SendGemShopSlotAdd,	METH_VARARGS },
		{ "SendGuildAttendancePacket",	compat_net_SendGuildAttendancePacket,	METH_VARARGS },
		{ "SendGuildBankCheckOut",	compat_net_SendGuildBankCheckOut,	METH_VARARGS },
		{ "SendGuildBankCheckin",	compat_net_SendGuildBankCheckin,	METH_VARARGS },
		{ "SendGuildBankClose",	compat_net_SendGuildBankClose,	METH_VARARGS },
		{ "SendGuildBankInfoOpen",	compat_net_SendGuildBankInfoOpen,	METH_VARARGS },
		{ "SendGuildBankMove",	compat_net_SendGuildBankMove,	METH_VARARGS },
		{ "SendGuildBankOpen",	compat_net_SendGuildBankOpen,	METH_VARARGS },
		{ "SendGuildChangeMaster",	compat_net_SendGuildChangeMaster,	METH_VARARGS },
		{ "SendGuildDonateClosePacket",	compat_net_SendGuildDonateClosePacket,	METH_VARARGS },
		{ "SendGuildDonateOpenPacket",	compat_net_SendGuildDonateOpenPacket,	METH_VARARGS },
		{ "SendGuildDonatePacket",	compat_net_SendGuildDonatePacket,	METH_VARARGS },
		{ "SendGuildGoldInOut",	compat_net_SendGuildGoldInOut,	METH_VARARGS },
		{ "SendGuildGoldInOutWindowOpen",	compat_net_SendGuildGoldInOutWindowOpen,	METH_VARARGS },
		{ "SendGuildLandAbandon",	compat_net_SendGuildLandAbandon,	METH_VARARGS },
		{ "SendGuildMemberOut",	compat_net_SendGuildMemberOut,	METH_VARARGS },
		{ "SendItemCombinationPacket",	compat_net_SendItemCombinationPacket,	METH_VARARGS },
		{ "SendItemCombinationPacketCancel",	compat_net_SendItemCombinationPacketCancel,	METH_VARARGS },
		{ "SendItemDestroyPacket",	compat_net_SendItemDestroyPacket,	METH_VARARGS },
		{ "SendLeftSeatOffPacket",	compat_net_SendLeftSeatOffPacket,	METH_VARARGS },
		{ "SendLeftSeatWaitTimeIndexPacket",	compat_net_SendLeftSeatWaitTimeIndexPacket,	METH_VARARGS },
		{ "SendLootingSettings",	compat_net_SendLootingSettings,	METH_VARARGS },
		{ "SendMailBoxClose",	compat_net_SendMailBoxClose,	METH_VARARGS },
		{ "SendMessengerBlockAddByNamePacket",	compat_net_SendMessengerBlockAddByNamePacket,	METH_VARARGS },
		{ "SendMessengerBlockAddByVIDPacket",	compat_net_SendMessengerBlockAddByVIDPacket,	METH_VARARGS },
		{ "SendMessengerBlockRemoveByVIDPacket",	compat_net_SendMessengerBlockRemoveByVIDPacket,	METH_VARARGS },
		{ "SendMessengerBlockRemovePacket",	compat_net_SendMessengerBlockRemovePacket,	METH_VARARGS },
		{ "SendMiniGameCatchKing",	compat_net_SendMiniGameCatchKing,	METH_VARARGS },
		{ "SendMiniGameCatchKingRequestQuestFlag",	compat_net_SendMiniGameCatchKingRequestQuestFlag,	METH_VARARGS },
		{ "SendMiniGameRouletteClose",	compat_net_SendMiniGameRouletteClose,	METH_VARARGS },
		{ "SendMiniGameRouletteEnd",	compat_net_SendMiniGameRouletteEnd,	METH_VARARGS },
		{ "SendMiniGameRouletteRequest",	compat_net_SendMiniGameRouletteRequest,	METH_VARARGS },
		{ "SendMiniGameRouletteStart",	compat_net_SendMiniGameRouletteStart,	METH_VARARGS },
		{ "SendMiniGameRumiDeckCardClick",	compat_net_SendMiniGameRumiDeckCardClick,	METH_VARARGS },
		{ "SendMiniGameRumiExit",	compat_net_SendMiniGameRumiExit,	METH_VARARGS },
		{ "SendMiniGameRumiFieldCardClick",	compat_net_SendMiniGameRumiFieldCardClick,	METH_VARARGS },
		{ "SendMiniGameRumiHandCardClick",	compat_net_SendMiniGameRumiHandCardClick,	METH_VARARGS },
		{ "SendMiniGameRumiRequestQuestFlag",	compat_net_SendMiniGameRumiRequestQuestFlag,	METH_VARARGS },
		{ "SendMiniGameRumiStart",	compat_net_SendMiniGameRumiStart,	METH_VARARGS },
		{ "SendMiniGameYutnoriCharClick",	compat_net_SendMiniGameYutnoriCharClick,	METH_VARARGS },
		{ "SendMiniGameYutnoriGiveup",	compat_net_SendMiniGameYutnoriGiveup,	METH_VARARGS },
		{ "SendMiniGameYutnoriMove",	compat_net_SendMiniGameYutnoriMove,	METH_VARARGS },
		{ "SendMiniGameYutnoriProb",	compat_net_SendMiniGameYutnoriProb,	METH_VARARGS },
		{ "SendMiniGameYutnoriRequestComAction",	compat_net_SendMiniGameYutnoriRequestComAction,	METH_VARARGS },
		{ "SendMiniGameYutnoriRequestQuestFlag",	compat_net_SendMiniGameYutnoriRequestQuestFlag,	METH_VARARGS },
		{ "SendMiniGameYutnoriReward",	compat_net_SendMiniGameYutnoriReward,	METH_VARARGS },
		{ "SendMiniGameYutnoriStart",	compat_net_SendMiniGameYutnoriStart,	METH_VARARGS },
		{ "SendMiniGameYutnoriThrow",	compat_net_SendMiniGameYutnoriThrow,	METH_VARARGS },
		{ "SendMyShopDecoSet",	compat_net_SendMyShopDecoSet,	METH_VARARGS },
		{ "SendMyShopDecoState",	compat_net_SendMyShopDecoState,	METH_VARARGS },
		{ "SendPostAllDelete",	compat_net_SendPostAllDelete,	METH_VARARGS },
		{ "SendPostAllGetItems",	compat_net_SendPostAllGetItems,	METH_VARARGS },
		{ "SendPostDelete",	compat_net_SendPostDelete,	METH_VARARGS },
		{ "SendPostGetItems",	compat_net_SendPostGetItems,	METH_VARARGS },
		{ "SendPostWrite",	compat_net_SendPostWrite,	METH_VARARGS },
		{ "SendPostWriteConfirm",	compat_net_SendPostWriteConfirm,	METH_VARARGS },
		{ "SendPrivateShopSearchInfo",	compat_net_SendPrivateShopSearchInfo,	METH_VARARGS },
		{ "SendPrivateShopSearchInfoSub",	compat_net_SendPrivateShopSearchInfoSub,	METH_VARARGS },
		{ "SendPrivateShopSerchBuyItem",	compat_net_SendPrivateShopSerchBuyItem,	METH_VARARGS },
		{ "SendQuestInputStringLongPacket",	compat_net_SendQuestInputStringLongPacket,	METH_VARARGS },
		{ "SendRefineElementPacket",	compat_net_SendRefineElementPacket,	METH_VARARGS },
		{ "SendRequestApplicant",	compat_net_SendRequestApplicant,	METH_VARARGS },
		{ "SendRequestApplicantGuildList",	compat_net_SendRequestApplicantGuildList,	METH_VARARGS },
		{ "SendRequestApplicantList",	compat_net_SendRequestApplicantList,	METH_VARARGS },
		{ "SendRequestGuildInfos",	compat_net_SendRequestGuildInfos,	METH_VARARGS },
		{ "SendRequestGuildList",	compat_net_SendRequestGuildList,	METH_VARARGS },
		{ "SendRequestSearchGuild",	compat_net_SendRequestSearchGuild,	METH_VARARGS },
		{ "SendSelectMetinStone",	compat_net_SendSelectMetinStone,	METH_VARARGS },
		{ "SendSkillBookCombinationPacket",	compat_net_SendSkillBookCombinationPacket,	METH_VARARGS },
		{ "SendSnowflakeStickEventRequestExchangeMount",	compat_net_SendSnowflakeStickEventRequestExchangeMount,	METH_VARARGS },
		{ "SendSnowflakeStickEventRequestExchangePet",	compat_net_SendSnowflakeStickEventRequestExchangePet,	METH_VARARGS },
		{ "SendSnowflakeStickEventRequestExchangeStick",	compat_net_SendSnowflakeStickEventRequestExchangeStick,	METH_VARARGS },
		{ "SendSnowflakeStickEventRequestInfo",	compat_net_SendSnowflakeStickEventRequestInfo,	METH_VARARGS },
		{ "SendStrangePacket",	compat_net_SendStrangePacket,	METH_VARARGS },
		{ "SetChannelName",	compat_net_SetChannelName,	METH_VARARGS },
		{ "SetMapIndex",	compat_net_SetMapIndex,	METH_VARARGS },
		{ "SetServerName",	compat_net_SetServerName,	METH_VARARGS },
		{ NULL,										NULL,										NULL },
	};

	PyObject* poModule = Py_InitModule("net", s_methods);

	PyModule_AddIntConstant(poModule, "ERROR_NONE", CPythonNetworkStream::ERROR_NONE);
	PyModule_AddIntConstant(poModule, "ERROR_CONNECT_MARK_SERVER", CPythonNetworkStream::ERROR_CONNECT_MARK_SERVER);
	PyModule_AddIntConstant(poModule, "ERROR_LOAD_MARK", CPythonNetworkStream::ERROR_LOAD_MARK);
	PyModule_AddIntConstant(poModule, "ERROR_MARK_WIDTH", CPythonNetworkStream::ERROR_MARK_WIDTH);
	PyModule_AddIntConstant(poModule, "ERROR_MARK_HEIGHT", CPythonNetworkStream::ERROR_MARK_HEIGHT);

	// MARK_BUG_FIX
	PyModule_AddIntConstant(poModule, "ERROR_MARK_UPLOAD_NEED_RECONNECT", CPythonNetworkStream::ERROR_MARK_UPLOAD_NEED_RECONNECT);
	PyModule_AddIntConstant(poModule, "ERROR_MARK_CHECK_NEED_RECONNECT", CPythonNetworkStream::ERROR_MARK_CHECK_NEED_RECONNECT);
	// END_OF_MARK_BUG_FIX

	PyModule_AddIntConstant(poModule, "PHASE_WINDOW_LOGIN", CPythonNetworkStream::PHASE_WINDOW_LOGIN);
	PyModule_AddIntConstant(poModule, "PHASE_WINDOW_SELECT", CPythonNetworkStream::PHASE_WINDOW_SELECT);
	PyModule_AddIntConstant(poModule, "PHASE_WINDOW_CREATE", CPythonNetworkStream::PHASE_WINDOW_CREATE);
	PyModule_AddIntConstant(poModule, "PHASE_WINDOW_LOAD", CPythonNetworkStream::PHASE_WINDOW_LOAD);
	PyModule_AddIntConstant(poModule, "PHASE_WINDOW_GAME", CPythonNetworkStream::PHASE_WINDOW_GAME);
	PyModule_AddIntConstant(poModule, "PHASE_WINDOW_EMPIRE", CPythonNetworkStream::PHASE_WINDOW_EMPIRE);
	PyModule_AddIntConstant(poModule, "PHASE_WINDOW_LOGO", CPythonNetworkStream::PHASE_WINDOW_LOGO);

	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_ID", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_ID);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_NAME", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_NAME);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_RACE", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_RACE);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_LEVEL", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_LEVEL);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_STR", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_STR);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_DEX", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_DEX);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_INT", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_INT);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_HTH", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_HTH);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_PLAYTIME", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_PLAYTIME);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_FORM", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_FORM);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_ADDR", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_ADDR);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_PORT", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_PORT);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_GUILD_ID", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_GUILD_ID);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_GUILD_NAME", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_GUILD_NAME);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_CHANGE_NAME_FLAG", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_CHANGE_NAME_FLAG);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_HAIR", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_HAIR);
#ifdef ENABLE_ACCE_COSTUME_SYSTEM
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_ACCE", CPythonNetworkStream::ACCOUNT_CHARACTER_SLOT_ACCE);
#endif	

	PyModule_AddIntConstant(poModule, "SERVER_COMMAND_LOG_OUT",	CPythonNetworkStream::SERVER_COMMAND_LOG_OUT);
	PyModule_AddIntConstant(poModule, "SERVER_COMMAND_RETURN_TO_SELECT_CHARACTER",	CPythonNetworkStream::SERVER_COMMAND_RETURN_TO_SELECT_CHARACTER);
	PyModule_AddIntConstant(poModule, "SERVER_COMMAND_QUIT",	CPythonNetworkStream::SERVER_COMMAND_QUIT);

	PyModule_AddIntConstant(poModule, "EMPIRE_A", 1);
	PyModule_AddIntConstant(poModule, "EMPIRE_B", 2);
	PyModule_AddIntConstant(poModule, "EMPIRE_C", 3);
	PyModule_AddIntConstant(poModule, "DS_SUB_HEADER_REFINE_FAIL", DS_SUB_HEADER_REFINE_FAIL);
	PyModule_AddIntConstant(poModule, "DS_SUB_HEADER_REFINE_FAIL_MAX_REFINE", DS_SUB_HEADER_REFINE_FAIL_MAX_REFINE);
	PyModule_AddIntConstant(poModule, "DS_SUB_HEADER_REFINE_FAIL_INVALID_MATERIAL", DS_SUB_HEADER_REFINE_FAIL_INVALID_MATERIAL);
	PyModule_AddIntConstant(poModule, "DS_SUB_HEADER_REFINE_FAIL_NOT_ENOUGH_MONEY", DS_SUB_HEADER_REFINE_FAIL_NOT_ENOUGH_MONEY);
	PyModule_AddIntConstant(poModule, "DS_SUB_HEADER_REFINE_FAIL_NOT_ENOUGH_MATERIAL", DS_SUB_HEADER_REFINE_FAIL_NOT_ENOUGH_MATERIAL);
	PyModule_AddIntConstant(poModule, "DS_SUB_HEADER_REFINE_FAIL_TOO_MUCH_MATERIAL", DS_SUB_HEADER_REFINE_FAIL_TOO_MUCH_MATERIAL);
	PyModule_AddIntConstant(poModule, "DS_SUB_HEADER_REFINE_SUCCEED", DS_SUB_HEADER_REFINE_SUCCEED);


	// BUILD-FIX (mirror only): names the shipped python reads that this build did not add.
	// literal values come from the archive's own module; the rest are 0 (feature off).
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_CONQUEROR_LEVEL", 0);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_LAST_PLAYTIME", 0);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_SUNGMA_HP", 0);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_SUNGMA_IMMUNE", 0);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_SUNGMA_MOVE", 0);
	PyModule_AddIntConstant(poModule, "ACCOUNT_CHARACTER_SLOT_SUNGMA_STR", 0);
	PyModule_AddIntConstant(poModule, "FLOWER_EVENT_SUBHEADER_GC_GET_INFO", 0);
	PyModule_AddIntConstant(poModule, "FLOWER_EVENT_SUBHEADER_GC_INFO_ALL", 0);
	PyModule_AddIntConstant(poModule, "FLOWER_EVENT_SUBHEADER_GC_UPDATE_INFO", 0);
	PyModule_AddIntConstant(poModule, "PLAYER_CMD_SELECT_REWARD_BOX", 0);
	PyModule_AddIntConstant(poModule, "SNOWFLAKE_STICK_EVENT_GC_SUBHEADER_ADD_SNOW_BALL", 0);
	PyModule_AddIntConstant(poModule, "SNOWFLAKE_STICK_EVENT_GC_SUBHEADER_ADD_TREE_BRANCH", 0);
	PyModule_AddIntConstant(poModule, "SNOWFLAKE_STICK_EVENT_GC_SUBHEADER_ENABLE", 0);
	PyModule_AddIntConstant(poModule, "SNOWFLAKE_STICK_EVENT_GC_SUBHEADER_EVENT_INFO", 0);
	PyModule_AddIntConstant(poModule, "SNOWFLAKE_STICK_EVENT_GC_SUBHEADER_MESSAGE_GET_RANK_BUFF", 0);
	PyModule_AddIntConstant(poModule, "SNOWFLAKE_STICK_EVENT_GC_SUBHEADER_MESSAGE_GET_SNOWFLAKE_BUFF", 0);
	PyModule_AddIntConstant(poModule, "SNOWFLAKE_STICK_EVENT_GC_SUBHEADER_MESSAGE_SNOW_BALL_MAX", 0);
	PyModule_AddIntConstant(poModule, "SNOWFLAKE_STICK_EVENT_GC_SUBHEADER_MESSAGE_TREE_BRANCH_MAX", 0);
	PyModule_AddIntConstant(poModule, "SNOWFLAKE_STICK_EVENT_GC_SUBHEADER_MESSAGE_USE_STICK_FAILED", 0);

}
