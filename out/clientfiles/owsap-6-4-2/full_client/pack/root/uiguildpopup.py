import ui
import localeInfo
import app
import ime
import uiScriptLocale
import uiCommon
import net

class GuildPopupDialog(ui.ScriptWindow):
	def __init__(self):
		ui.ScriptWindow.__init__(self)
		self.__LoadDialog()
		self.acceptEvent = lambda *arg: None

	def __del__(self):
		ui.ScriptWindow.__del__(self)

	def __LoadDialog(self):
		try:
			PythonScriptLoader = ui.PythonScriptLoader()
			PythonScriptLoader.LoadScriptFile(self, "UIScript/GuildPopupDialog.py")
		except:
			import exception
			exception.Abort("GuildPopupDialog.LoadDialog.BindObject")

		self.board = self.GetChild("board")
		self.titlebar = self.GetChild("titlename")
		self.GetChild("titlebar").SetCloseEvent(ui.__mem_func__(self.Close))
		self.message1 = self.GetChild("message1")
		self.message2 = self.GetChild("message2")

		if localeInfo.IsARABIC():
			self.message1.SetHorizontalAlignCenter()
			self.message1.SetVerticalAlignCenter()
			self.message1.SetPosition(self.GetWidth() / 2, 45)
			self.message2.SetHorizontalAlignCenter()
			self.message2.SetVerticalAlignCenter()
			self.message2.SetPosition(self.GetWidth() / 2, 60)

		self.LeftButton = self.GetChild("Lbutton")
		self.LeftButton.SetEvent(ui.__mem_func__(self.__OnAcceptEventButton))
		self.RightButton = self.GetChild("Rbutton")
		self.RightButton.SetEvent(ui.__mem_func__(self.Close))

	def Open(self):
		self.SetCenterPosition()
		self.SetTop()
		self.Show()

	def Close(self):
		self.Hide()

	def Destroy(self):
		self.Close()

	def SetText1(self, text):
		self.message1.SetText(text)

	def SetText2(self, text):
		self.message2.SetText(text)

	def SetWidth(self, width):
		height = self.GetHeight()
		self.SetSize(width, height)
		self.board.SetSize(width, height)
		self.SetCenterPosition()
		self.UpdateRect()

	def SetTitleBarText(self, text):
		self.titlebar.SetText(text)

	def SetNormalButton(self):
		self.LeftButton.SetText(uiScriptLocale.OK)
		self.RightButton.SetText(uiScriptLocale.NO)

	def SetAcceptEvent(self, event):
		self.acceptEvent = event

	def __OnAcceptEventButton(self):
		self.acceptEvent()
