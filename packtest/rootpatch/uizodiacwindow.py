# -*- coding: utf-8 -*-
##
## Zodiac Temple reward window (ported from GForge, server side in server/patch/owsap-6.4.2)
##
## Server -> client : CHAT_TYPE_COMMAND "OpenUI12zi <markLo> <markHi> <yellowReward> <greenReward> <goldReward>"
## Client -> server : /cz_reward 1|2|3   and   /cz_check_box <cell>
##
## Official table: 12 guardian columns x 10 zodiac rows, checkerboard, 60 cells.
## A cell exists where (column + row) is even. Even rows are Aureolin (yellow),
## odd rows are Aventurine (green). cell = row * 6 + column / 2.
## Each cell costs 50 Guardian Insignia (33001 + column) and 50 Zodiac Insignia (33013 + row).
##
import app
import ui
import net
import uiScriptLocale

ROOT_PATH = "d:/ymir work/ui/game/12zi/reward/"
CHECK_YELLOW_IMAGE = ROOT_PATH + "check_yellow.sub"
CHECK_GREEN_IMAGE = ROOT_PATH + "check_green.sub"

COL_COUNT = 12
ROW_COUNT = 10
CELLS_PER_ROW = COL_COUNT / 2
CELL_COUNT = CELLS_PER_ROW * ROW_COUNT  # 60

class ZodiacWindow(ui.ScriptWindow):
	def __init__(self):
		ui.ScriptWindow.__init__(self)
		self.markLo = 0
		self.markHi = 0
		self.yellowReward = 0
		self.greenReward = 0
		self.goldReward = 0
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

		for row in range(ROW_COUNT):
			for index in range(CELLS_PER_ROW):
				column = index * 2 + (row % 2)
				cell = row * CELLS_PER_ROW + index
				x = column * cellWidth
				y = row * cellHeight

				window = ui.Window()
				window.SetParent(self.checkWindow)
				window.SetPosition(x, y)
				window.SetSize(cellWidth, cellHeight)
				window.SetMouseLeftButtonDownEvent(ui.__mem_func__(self.__MakeClickEvent(cell)))
				window.Show()

				check = ui.Image()
				check.SetParent(self.checkWindow)
				check.LoadImage(CHECK_YELLOW_IMAGE if row % 2 == 0 else CHECK_GREEN_IMAGE)
				check.SetPosition(x, y)
				check.Hide()

				self.cellList.append(window)
				self.yellowCheckList.append(check)

	def __MakeClickEvent(self, cell):
		return lambda : self.__OnClickCell(cell)

	def __OnClickCell(self, cell):
		net.SendChatPacket("/cz_check_box %d" % cell)

	def __OnClickYellowReward(self):
		net.SendChatPacket("/cz_reward 1")

	def __OnClickGreenReward(self):
		net.SendChatPacket("/cz_reward 2")

	def __OnClickGoldReward(self):
		net.SendChatPacket("/cz_reward 3")

	def SetValues(self, markLo, markHi, yellowReward, greenReward, goldReward):
		self.markLo = markLo
		self.markHi = markHi
		self.yellowReward = yellowReward
		self.greenReward = greenReward
		self.goldReward = goldReward
		self.Refresh()

	def __IsCellSet(self, cell):
		if cell < 32:
			return (self.markLo >> cell) & 1
		return (self.markHi >> (cell - 32)) & 1

	def Refresh(self):
		for cell in range(CELL_COUNT):
			if self.__IsCellSet(cell):
				self.yellowCheckList[cell].Show()
			else:
				self.yellowCheckList[cell].Hide()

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
