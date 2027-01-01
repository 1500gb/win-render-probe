# -*- coding: utf-8 -*-
##
## Zodiac Temple reward window (ported from GForge, server side in server/patch/owsap-6.4.2)
##
## Server -> client : CHAT_TYPE_COMMAND "OpenUI12zi <yellowmark> <greenmark> <yellowreward> <greenreward> <goldreward>"
## Client -> server : /cz_reward 1|2|3   and   /cz_check_box <type> <value>
##
## Layout and art are the official 12zi assets that owsap already ships
## ("d:/ymir work/ui/game/12zi/reward/*.sub" + UIScript/12zirewardwindow.py).
## The grid itself is built here, because the server's grid is 6 columns x 5 rows = 30 cells
## (value = row * 6 + col, mark bit = 1 << value) while the shipped uiscript only carries
## the 12zi (12) and 10gan (10) count labels of the original layout.
##
import app
import ui
import net
import uiScriptLocale

ROOT_PATH = "d:/ymir work/ui/game/12zi/reward/"
CHECK_YELLOW_IMAGE = ROOT_PATH + "check_yellow.sub"
CHECK_GREEN_IMAGE = ROOT_PATH + "check_green.sub"

COL_COUNT = 6
ROW_COUNT = 5
CELL_COUNT = COL_COUNT * ROW_COUNT

class _ZodiacCellClick:
	"""Bound-method callable so ui.__mem_func__ can wrap a per-cell click."""
	def __init__(self, window, type, value):
		self.window = window
		self.type = type
		self.value = value

	def __call__(self):
		self.window.OnCellClick(self.type, self.value)


class ZodiacWindow(ui.ScriptWindow):
	def __init__(self):
		ui.ScriptWindow.__init__(self)
		self.yellowMark = 0
		self.greenMark = 0
		self.yellowReward = 0
		self.greenReward = 0
		self.goldReward = 0
		self.demoMode = False
		self.cellList = []
		self.yellowCheckList = []
		self.greenCheckList = []
		self.__LoadWindow()

	def __del__(self):
		ui.ScriptWindow.__del__(self)

	def __LoadWindow(self):
		try:
			pyScrLoader = ui.PythonScriptLoader()
			pyScrLoader.LoadScriptFile(self, "UIScript/12zirewardwindow.py")
		except:
			import exception
			exception.Abort("ZodiacWindow.__LoadWindow.LoadScriptFile")

		try:
			self.board = self.GetChild("board")
			self.titleBar = self.GetChild("TitleBar")
			self.checkWindow = self.GetChild("CheckButtonWindow")
			self.yellowButton = self.GetChild("YellowButton")
			self.greenButton = self.GetChild("GreenButton")
			self.allClearButton = self.GetChild("AllClearButton")
			self.yellowRewardCount = self.GetChild("YellowRewardCount")
			self.greenRewardCount = self.GetChild("GreenRewardCount")
		except:
			import exception
			exception.Abort("ZodiacWindow.__LoadWindow.GetChild")

		self.titleBar.SetCloseEvent(ui.__mem_func__(self.Close))
		self.yellowButton.SetEvent(ui.__mem_func__(self.__OnClickYellowReward))
		self.greenButton.SetEvent(ui.__mem_func__(self.__OnClickGreenReward))
		self.allClearButton.SetEvent(ui.__mem_func__(self.__OnClickGoldReward))

		self.__BuildCheckGrid()
		self.Refresh()

	def __BuildCheckGrid(self):
		width, height = self.checkWindow.GetWidth(), self.checkWindow.GetHeight()
		cellWidth = width / COL_COUNT
		cellHeight = height / ROW_COUNT

		for value in range(CELL_COUNT):
			col = value % COL_COUNT
			row = value / COL_COUNT

			cell = ui.Window()
			cell.SetParent(self.checkWindow)
			cell.SetPosition(col * cellWidth, row * cellHeight)
			cell.SetSize(cellWidth, cellHeight)
			self.__BindCellClick(cell, value)
			cell.Show()

			yellowCheck = ui.Image()
			yellowCheck.SetParent(self.checkWindow)
			yellowCheck.LoadImage(CHECK_YELLOW_IMAGE)
			yellowCheck.SetPosition(col * cellWidth, row * cellHeight)
			yellowCheck.Hide()

			greenCheck = ui.Image()
			greenCheck.SetParent(self.checkWindow)
			greenCheck.LoadImage(CHECK_GREEN_IMAGE)
			greenCheck.SetPosition(col * cellWidth, row * cellHeight)
			greenCheck.Hide()

			self.cellList.append(cell)
			self.yellowCheckList.append(yellowCheck)
			self.greenCheckList.append(greenCheck)

	# ZODIAC_TEMPLE_DEMO_COMPAT - owsap 6.4.2 has no SetMouseLeftButtonDownEvent and
	# its ui.__mem_func__ only accepts bound methods (a lambda has no im_func), so the
	# click is bound through a bound method of a tiny binder object and the api that
	# worked is written to syserr.
	def OnCellClick(self, type, value):
		self.__OnClickCell(type, value)

	def __BindCellClick(self, cell, value):
		yellow = ui.__mem_func__(_ZodiacCellClick(self, 0, value).__call__)
		green = ui.__mem_func__(_ZodiacCellClick(self, 1, value).__call__)
		mode = "none"
		if hasattr(cell, "SetMouseLeftButtonDownEvent"):
			try:
				cell.SetMouseLeftButtonDownEvent(yellow)
				cell.SetMouseRightButtonDownEvent(green)
				mode = "leftright"
			except:
				mode = "leftright-failed"
		elif hasattr(cell, "SetMouseEvent"):
			try:
				cell.SetMouseEvent(ui.MOUSE_LEFT_BUTTON_DOWN, yellow)
				cell.SetMouseEvent(ui.MOUSE_RIGHT_BUTTON_DOWN, green)
				mode = "mouseevent"
			except:
				mode = "mouseevent-failed"
		elif hasattr(cell, "SetMouseLeftButtonDownEventHandler"):
			try:
				cell.SetMouseLeftButtonDownEventHandler(yellow)
				cell.SetMouseRightButtonDownEventHandler(green)
				mode = "handler"
			except:
				mode = "handler-failed"
		if not hasattr(self, "bindModeLogged"):
			self.bindModeLogged = True
			try:
				import dbg
				dbg.TraceError("zodiac cell click bind: " + mode)
			except:
				pass
		return mode

	def __MakeYellowClickEvent(self, value):
		return lambda : self.__OnClickCell(0, value)

	def __MakeGreenClickEvent(self, value):
		return lambda : self.__OnClickCell(1, value)

	def __OnClickCell(self, type, value):
		if self.demoMode:
			# f9-hook demo: toggle the mark locally so a click is visible without a server
			bit = 1 << value
			if type == 0:
				self.yellowMark ^= bit
			else:
				self.greenMark ^= bit
			self.Refresh()
			return

		net.SendChatPacket("/cz_check_box %d %d" % (type, value))

	def __OnClickYellowReward(self):
		net.SendChatPacket("/cz_reward 1")

	def __OnClickGreenReward(self):
		net.SendChatPacket("/cz_reward 2")

	def __OnClickGoldReward(self):
		net.SendChatPacket("/cz_reward 3")

	def SetDemoMode(self, flag):
		self.demoMode = flag

	def SetValues(self, yellowMark, greenMark, yellowReward, greenReward, goldReward):
		self.yellowMark = yellowMark
		self.greenMark = greenMark
		self.yellowReward = yellowReward
		self.greenReward = greenReward
		self.goldReward = goldReward
		self.Refresh()

	def Refresh(self):
		for value in range(CELL_COUNT):
			bit = 1 << value

			if self.yellowMark & bit:
				self.yellowCheckList[value].Show()
			else:
				self.yellowCheckList[value].Hide()

			if self.greenMark & bit:
				self.greenCheckList[value].Show()
			else:
				self.greenCheckList[value].Hide()

		self.yellowRewardCount.SetNumber(self.yellowReward)
		self.greenRewardCount.SetNumber(self.greenReward)

	def Open(self):
		self.Refresh()
		self.Show()

	def Close(self):
		self.Hide()

	def OnPressEscapeKey(self):
		self.Close()
		return True
