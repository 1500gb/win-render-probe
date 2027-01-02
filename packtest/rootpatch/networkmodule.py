###################################################################################################
# Network

import app
import dbg
import net
import snd

import chr
import chrmgr
import background
import player
import playerSettingModule

import ui
import uiPhaseCurtain

import localeInfo
if app.ENABLE_LOCALE_CLIENT:
	import uiScriptLocale

import osfInfo

class PopupDialog(ui.ScriptWindow):
	def __init__(self):
		#print "NEW POPUP DIALOG ----------------------------------------------------------------------------"
		ui.ScriptWindow.__init__(self)
		self.CloseEvent = 0

	def __del__(self):
		#print "---------------------------------------------------------------------------- DELETE POPUP DIALOG "
		ui.ScriptWindow.__del__(self)

	def LoadDialog(self):
		PythonScriptLoader = ui.PythonScriptLoader()
		PythonScriptLoader.LoadScriptFile(self, "UIScript/PopupDialog.py")

	def Open(self, Message, event = 0, ButtonName = localeInfo.UI_CANCEL):
		if True == self.IsShow():
			self.Close()

		self.Lock()
		self.SetTop()
		self.CloseEvent = event

		AcceptButton = self.GetChild("accept")
		AcceptButton.SetText(ButtonName)
		AcceptButton.SetEvent(ui.__mem_func__(self.Close))

		if app.WJ_MULTI_TEXTLINE:
			TextLine = self.GetChild("message")
			TextLine.SetText(Message)
			TextLine.SetMultiLine()
			TextLine.SetLimitWidth(250)
			TextLine.SetLineHeight(14)

			MaxLineWidth = max(app.GetTextWidth(Text) for Text in Message.split("\n"))
			Width = max(self.GetWidth(), MaxLineWidth) ## MaxLineWidth + 50

			TextLine.SetLimitWidth(max(1, Width))

			TextLineCount = TextLine.GetTextLineCount()
			TextLineHeight = TextLine.GetLineHeight() * TextLineCount
			Height = max(self.GetHeight(), TextLineHeight + 75)

			if TextLineCount > 1:
				TextLine.SetPosition(0, 30)
			else:
				TextLine.SetPosition(0, 38)

			Board = self.GetChild("board")
			Board.SetSize(Width, Height)

			self.SetSize(Width, Height)
			self.SetCenterPosition()

			AcceptButtonX, AcceptButtonY = AcceptButton.GetLocalPosition()
			AcceptButton.SetPosition(AcceptButtonX, Height - 42)
		else:
			self.GetChild("message").SetText(Message)

		self.Show()

	def Close(self):
		if False == self.IsShow():
			self.CloseEvent = 0
			return

		self.Unlock()
		self.Hide()

		if 0 != self.CloseEvent:
			self.CloseEvent()
			self.CloseEvent = 0

	def Destroy(self):
		self.Close()
		self.ClearDictionary()

	def OnPressEscapeKey(self):
		self.Close()
		return True

	def OnIMEReturn(self):
		self.Close()
		return True

##
## Main Stream
##
class MainStream(object):
	isChrData = 0

	if app.ENABLE_LOCALE_CLIENT:
		def multi_language_decorator_setphase(original_function):
			def wrapper_setphase(self, *args, **kwargs):
				if not app.GetReloadLocale():
					return original_function(self, *args, **kwargs)

				app.ReloadLocaConfig()

				localeInfo.ReloadLocaleFile()
				uiScriptLocale.ReloadLocaleFile()

				app.SetDefaultFontName(localeInfo.UI_DEF_FONT)

				import emotion
				emotion.ReloadEmotionDict()

				import textTail
				textTail.Initialize()

				if app.ENABLE_FLOWER_EVENT:
					import uiFlowerEvent
					uiFlowerEvent.FlowerEventUtil.InitializeLoca()

				if app.ENABLE_SNOWFLAKE_STICK_EVENT:
					import uiSnowflakeStickEvent
					uiSnowflakeStickEvent.SnowflakeStickEventUtil.InitializeLoca()

				if app.ENABLE_STATUS_EFFECT_SHOWER:
					import uiStatusEffectShower
					uiStatusEffectShower.Util.InitializeLoca()

				if app.ENABLE_USER_REPORT_SYSTEM:
					import uiUserReport
					uiUserReport.UserReport.InitializeLoca()

				if app.ENABLE_CONQUEROR_LEVEL:
					import uiGuild
					uiGuild.GuildUtil.InitializeLoca()

				func = original_function(self, *args, **kwargs)
				app.SetReloadLocale(False)

				return func

			return wrapper_setphase
	else:
		def multi_language_decorator_setphase(original_function):
			def wrapper_setphase(self, *args, **kwargs):
				return original_function(self, *args, **kwargs)

	def __init__(self):
		#print "NEWMAIN STREAM ----------------------------------------------------------------------------"
		net.SetHandler(self)
		net.SetTCPRecvBufferSize(128 * 1024)
		net.SetTCPSendBufferSize(4096)
		net.SetUDPRecvBufferSize(4096)

		self.id = ""
		self.pwd = ""
		self.addr = ""
		self.port = 0
		self.account_addr = 0
		self.account_port = 0
		self.slot = 0
		self.isAutoSelect = 0
		self.isAutoLogin = 0

		self.curtain = 0
		self.curPhaseWindow = 0
		self.newPhaseWindow = 0

	def __del__(self):
		import uiQuest
		if uiQuest.QuestDialog:
			if uiQuest.QuestDialog.__dict__.has_key("QuestCurtain"):
				del uiQuest.QuestDialog.QuestCurtain

	def Destroy(self):
		if self.curPhaseWindow:
			self.curPhaseWindow.Close()
			self.curPhaseWindow = 0

		if self.newPhaseWindow:
			self.newPhaseWindow.Close()
			self.newPhaseWindow = 0

		self.popupWindow.Destroy()
		self.popupWindow = 0

		self.curtain = 0

	def Create(self):
		self.CreatePopupDialog()

		self.curtain = uiPhaseCurtain.PhaseCurtain()

	def SetPhaseWindow(self, newPhaseWindow):
		if self.newPhaseWindow:
			#print "이미 새로운 윈도우로 바꾼상태에서 또 바꿈", newPhaseWindow
			self.__ChangePhaseWindow()

		self.newPhaseWindow = newPhaseWindow

		if self.curPhaseWindow:
			#print "페이드 아웃되면 바꿈"
			self.curtain.FadeOut(self.__ChangePhaseWindow)
		else:
			#print "현재 윈도우가 없는 상태라 바로 바꿈"
			self.__ChangePhaseWindow()

	def __ChangePhaseWindow(self):
		oldPhaseWindow = self.curPhaseWindow
		newPhaseWindow = self.newPhaseWindow
		self.curPhaseWindow = 0
		self.newPhaseWindow = 0

		if oldPhaseWindow:
			oldPhaseWindow.Close()

		if newPhaseWindow:
			newPhaseWindow.Open()

		self.curPhaseWindow = newPhaseWindow

		if self.curPhaseWindow:
			self.curtain.FadeIn()
		else:
			app.Exit()

	def CreatePopupDialog(self):
		self.popupWindow = PopupDialog()
		self.popupWindow.LoadDialog()
		self.popupWindow.SetCenterPosition()
		self.popupWindow.Hide()

	## SelectPhase
	##########################################################################################
	def SetLogoPhase(self):
		net.Disconnect()

		import introLogo
		self.SetPhaseWindow(introLogo.LogoWindow(self))

	@multi_language_decorator_setphase
	def SetLoginPhase(self):
		net.Disconnect()

		import introLogin
		self.SetPhaseWindow(introLogin.LoginWindow(self))

	@multi_language_decorator_setphase
	def SameLogin_SetLoginPhase(self):
		net.Disconnect()

		import introLogin
		introInst = introLogin.LoginWindow(self)
		self.SetPhaseWindow(introInst)
		introInst.SameLogin_OpenUI()

	@multi_language_decorator_setphase
	def SetSelectEmpirePhase(self):
		try:
			import introEmpire
			self.SetPhaseWindow(introEmpire.SelectEmpireWindow(self))
		except:
			import exception
			exception.Abort("networkModule.SetSelectEmpirePhase")

	@multi_language_decorator_setphase
	def SetReselectEmpirePhase(self):
		try:
			import introEmpire
			self.SetPhaseWindow(introEmpire.ReselectEmpireWindow(self))
		except:
			import exception
			exception.Abort("networkModule.SetReselectEmpirePhase")

	@multi_language_decorator_setphase
	def SetSelectCharacterPhase(self):
		try:
			localeInfo.LoadLocaleData()
			self.popupWindow.Close()

			if app.ENABLE_SHARED_PACK_CHANGE_MALL_ICON:
				app.LoadSharedData()

			if app.ENABLE_SELECT_RENEWAL:
				import New_introSelect
				self.SetPhaseWindow(New_introSelect.SelectCharacterWindow(self))
			else:
				import introSelect
				self.SetPhaseWindow(introSelect.SelectCharacterWindow(self))
		except:
			import exception
			exception.Abort("networkModule.SetSelectCharacterPhase")

	@multi_language_decorator_setphase
	def SetCreateCharacterPhase(self):
		try:
			if app.ENABLE_CREATE_RENEWAL:
				import New_introCreate
				self.SetPhaseWindow(New_introCreate.CreateCharacterWindow(self))
			else:
				import introCreate
				self.SetPhaseWindow(introCreate.CreateCharacterWindow(self))
		except:
			import exception
			exception.Abort("networkModule.SetCreateCharacterPhase")

	def SetTestGamePhase(self, x, y):
		try:
			import introLoading
			loadingPhaseWindow = introLoading.LoadingWindow(self)
			loadingPhaseWindow.LoadData(x, y)
			self.SetPhaseWindow(loadingPhaseWindow)
		except:
			import exception
			exception.Abort("networkModule.SetLoadingPhase")

	def SetLoadingPhase(self):
		try:
			import introLoading
			self.SetPhaseWindow(introLoading.LoadingWindow(self))
		except:
			import exception
			exception.Abort("networkModule.SetLoadingPhase")

	def SetGamePhase(self):
		try:
			import game
			self.popupWindow.Close()
			self.SetPhaseWindow(game.GameWindow(self))
		except:
			#raise
			import exception
			exception.Abort("networkModule.SetGamePhase")

	################################
	# Functions used in python

	## Login
	def Connect(self):
		import constInfo
		import sys
		sys.stderr.write("DBG Connect addr=%s port=%s acct=%s/%s keep=%s cd=%s\n" % (str(self.addr), str(self.port), str(self.account_addr), str(self.account_port), str(constInfo.KEEP_ACCOUNT_CONNETION_ENABLE), str(app.LOGIN_COUNT_DOWN_UI_MODIFY)))
		try:
			import serverInfo, localeInfo
			sys.stderr.write("DBG authdict=%s\n" % (repr(serverInfo.REGION_AUTH_SERVER_DICT)))
			sys.stderr.write("DBG regiondict_keys=%s\n" % (repr(serverInfo.REGION_DICT.keys())))
			sys.stderr.write("DBG region_name=%s\n" % (repr(getattr(localeInfo, "REGION_NAME", None))))
		except Exception, e:
			sys.stderr.write("DBG dict probe failed: %s\n" % (str(e)))
		try:
			_loca = open("loca.cfg", "r").read()
			sys.stderr.write("DBG loca.cfg=%s\n" % (repr(_loca[:200])))
		except Exception, e:
			sys.stderr.write("DBG loca.cfg unreadable: %s\n" % (str(e)))
		if app.LOGIN_COUNT_DOWN_UI_MODIFY:
			result = False
			if constInfo.KEEP_ACCOUNT_CONNETION_ENABLE:
				result = net.ConnectToAccountServer(self.addr, self.port, self.account_addr, self.account_port)
			else:
				result = net.ConnectTCP(self.addr, self.port)

			return result
		else:
			if constInfo.KEEP_ACCOUNT_CONNETION_ENABLE:
				net.ConnectToAccountServer(self.addr, self.port, self.account_addr, self.account_port)
			else:
				net.ConnectTCP(self.addr, self.port)

		#net.ConnectUDP(IP, Port)

	def SetConnectInfo(self, addr, port, account_addr = 0, account_port = 0):
		import sys
		sys.stderr.write("DBG SetConnectInfo addr=%s port=%s acct=%s/%s\n" % (str(addr), str(port), str(account_addr), str(account_port)))
		self.addr = addr
		self.port = port
		self.account_addr = account_addr
		self.account_port = account_port

	def GetConnectAddr(self):
		return self.addr

	def SetLoginInfo(self, id, pwd):
		self.id = id
		self.pwd = pwd
		net.SetLoginInfo(id, pwd)

	def CancelEnterGame(self):
		pass

	## Select
	def SetCharacterSlot(self, slot):
		self.slot = slot

	def GetCharacterSlot(self):
		return self.slot

	## Empty
	def EmptyFunction(self):
		pass
