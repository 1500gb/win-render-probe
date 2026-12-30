#
# Filename: uiUserReport.py
# Author: Owsap
# Description: User Report System
#

import app
import chat
import exception
import grp
import localeInfo
import net
import player
import ui
import uiCommon
import uiToolTip
import wndMgr

#app.ENABLE_USER_REPORT_SYSTEM
class UserReport(ui.ScriptWindow):

	QUESTION_DIALOG_NAME_LINE = 1
	REPORT_COOL_TIME = 500
	REPORT_NAME_COLOR = -923968

	USER_REPORT_MESSAGE = {
		1 : localeInfo.USER_REPORT_SYSTEM_FAIL_MESSAGE_GM,
		2 : localeInfo.USER_REPORT_SYSTEM_FAIL_MESSAGE_UNDER_30,
		3 : localeInfo.USER_REPORT_SYSTEM_FAIL_MESSAGE_OFFLINE,
		4 : localeInfo.USER_REPORT_SYSTEM_MESSAGE_REPORT_SUCCESS,
	}

	@classmethod
	def InitializeLoca(cls):
		cls.USER_REPORT_MESSAGE = dict(UserReport.USER_REPORT_MESSAGE)

	@classmethod
	def EndUserReport(cls, result_type):
		if result_type in cls.USER_REPORT_MESSAGE:
			chat.AppendChat(chat.CHAT_TYPE_INFO, cls.USER_REPORT_MESSAGE[result_type])

	def __init__(self):
		ui.ScriptWindow.__init__(self)
		self.__Initialize()
		self.__LoadWindow()

	def __del__(self):
		ui.ScriptWindow.__del__(self)

	def __Initialize(self):
		self.report_board = None
		self.target_board = None
		self.target_name = ""
		self.report_button_dict = {}
		self.report_reason = 0
		self.button_send = None
		self.button_close = None
		self.tooltip = None
		self.question_dialog = None

	def __LoadWindow(self):
		try:
			loader = ui.PythonScriptLoader()
			loader.LoadScriptFile(self, "UIScript/UserReportWindow.py")

			self.target_board = self.GetChild("name_slot")

			self.GetChild("board").SetCloseEvent(ui.__mem_func__(self.__SafeClose))

			self.report_button_dict[player.ILLEGAL_SELLER] = self.GetChild("button_illegal_seller")
			self.report_button_dict[player.ILLEGAL_SELLER].SetToggleUpEvent(ui.__mem_func__(self.__ClickReasonButton), player.ILLEGAL_SELLER)
			self.report_button_dict[player.ILLEGAL_SELLER].SetToggleDownEvent(ui.__mem_func__(self.__ClickReasonButton), player.ILLEGAL_SELLER)
			self.report_button_dict[player.ILLEGAL_SELLER].SetShowToolTipEvent(ui.__mem_func__(self.__ShowToolTip), localeInfo.USER_REPORT_SYSTEM_TOOLTIP_ILLEGAL_SELLER)
			self.report_button_dict[player.ILLEGAL_SELLER].SetHideToolTipEvent(ui.__mem_func__(self.__HideToolTip))

			self.report_button_dict[player.BOT_USING] = self.GetChild("button_bot_using")
			self.report_button_dict[player.BOT_USING].SetToggleUpEvent(ui.__mem_func__(self.__ClickReasonButton), player.BOT_USING)
			self.report_button_dict[player.BOT_USING].SetToggleDownEvent(ui.__mem_func__(self.__ClickReasonButton), player.BOT_USING)
			self.report_button_dict[player.BOT_USING].SetShowToolTipEvent(ui.__mem_func__(self.__ShowToolTip), localeInfo.USER_REPORT_SYSTEM_TOOLTIP_BOT_USING)
			self.report_button_dict[player.BOT_USING].SetHideToolTipEvent(ui.__mem_func__(self.__HideToolTip))

			self.report_button_dict[player.CHEATING] = self.GetChild("button_cheating")
			self.report_button_dict[player.CHEATING].SetEvent(ui.__mem_func__(self.__ClickReasonButton), player.CHEATING)
			self.report_button_dict[player.CHEATING].SetToggleUpEvent(ui.__mem_func__(self.__ClickReasonButton), player.CHEATING)
			self.report_button_dict[player.CHEATING].SetToggleDownEvent(ui.__mem_func__(self.__ClickReasonButton), player.CHEATING)
			self.report_button_dict[player.CHEATING].SetShowToolTipEvent(ui.__mem_func__(self.__ShowToolTip), localeInfo.USER_REPORT_SYSTEM_TOOLTIP_CHEATING)
			self.report_button_dict[player.CHEATING].SetHideToolTipEvent(ui.__mem_func__(self.__HideToolTip))

			self.button_send = self.GetChild("send_button")
			self.button_send.SetEvent(ui.__mem_func__(self.__SendUserReport))

			self.button_close = self.GetChild("close_button")
			self.button_close.SetEvent(ui.__mem_func__(self.__SafeClose))

		except:
			exception.Abort("UserReport.LoadWindow.LoadWindow")

		self.tooltip = uiToolTip.ToolTip()
		self.tooltip.ClearToolTip()

	def __ClickReasonButton(self, reason_type):
		if self.report_reason == reason_type:
			self.report_button_dict[reason_type].SetUp()
			self.report_reason = None
			return

		for btn in self.report_button_dict.values():
			btn.SetUp()

		self.report_reason = reason_type
		self.report_button_dict[reason_type].Down()

	def __ClearReason(self):
		for btn in self.report_button_dict.values():
			btn.SetUp()

		self.report_reason = None

	def __OpenConfirmDialog(self):
		dlg = uiCommon.MultilineQuestionDialog()
		dlg.SetAutoControlSize(dlg.GetWidth())
		dlg.SetLineInterval(25)

		dlg.AppendTextToList(localeInfo.USER_REPORT_SYSTEM_DIALOG_TITLE)
		dlg.AppendTextToList(self.target_name)
		dlg.AppendTextToList(localeInfo.USER_REPORT_SYSTEM_DIALOG_REPORT_SURE)
		dlg.AppendTextToList(localeInfo.USER_REPORT_SYSTEM_DIALOG_WARN_SANCTIONS)

		dlg.SetTextFontColorRange(self.QUESTION_DIALOG_NAME_LINE, self.REPORT_NAME_COLOR)

		dlg.SetAcceptText(localeInfo.USER_REPORT_SYSTEM_DIALOG_BUTTON_YES)
		dlg.SetAcceptEvent(lambda arg = True : self.__CloseConfirmDialog(arg))

		dlg.SetCancelText(localeInfo.USER_REPORT_SYSTEM_DIALOG_BUTTON_NO)
		dlg.SetCancelEvent(lambda arg = False : self.__CloseConfirmDialog(arg))

		dlg.Open()
		self.question_dialog = dlg

	def __CloseConfirmDialog(self, arg):
		try:
			if player.IsUserReportExist(self.target_name):
				chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.USER_REPORT_SYSTEM_FAIL_MESSAGE_ALREADY_REPORTED)
			elif arg:
				net.SendCommandPacket("/user_report %s %d" % (self.target_name, self.report_reason))

			self.Close()
		finally:
			if self.question_dialog:
				self.question_dialog.Close()
				self.question_dialog = None

	def __SafeClose(self):
		if not self.question_dialog:
			self.Close()

	def __SendUserReport(self):
		if self.report_reason not in (player.ILLEGAL_SELLER, player.BOT_USING, player.CHEATING):
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.USER_REPORT_SYSTEM_FAIL_MESSAGE_NOT_SELECTED)
			return

		self.__OpenConfirmDialog()

	def __ShowToolTip(self, text):
		if not self.tooltip:
			return

		self.tooltip.ClearToolTip()
		self.tooltip.SetThinBoardSize(app.GetTextWidth(text) + 40)
		self.tooltip.AppendTextLine(text)
		self.tooltip.Show()

	def __HideToolTip(self):
		if self.tooltip:
			self.tooltip.Hide()

	def Open(self, name):
		if self.target_board:
			self.target_name = name
			self.target_board.SetText(name)

		self.Show()

	def Close(self):
		self.__ClearReason()

		if self.question_dialog:
			self.question_dialog.Close()
			self.question_dialog = None

		if self.tooltip:
			self.tooltip.Hide()

		self.Hide()

	def OnPressEscapeKey(self):
		self.__SafeClose()
		return True
