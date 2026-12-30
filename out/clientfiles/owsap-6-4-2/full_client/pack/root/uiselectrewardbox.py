##
## Filename: uiSelectRewardBox.py
## Author: Owsap
##

import app
import chat
import chr
import constInfo
import dbg
import grp
import guildbank
import item
import localeInfo
import net
import mouseModule
import os
import player
import selectRewardBox
import shop
import ui
import uiCommon
import uiScriptLocale
import uiToolTip
import wndMgr

from _weakref import proxy

DISABLE_COLOR = -10921639
NORMAL_COLOR = -4079167
RED_COLOR = -1738635
ITEM_NAME_COLOR = -923968

EMPTY_SPACE_FOR_OPEN = 3

FIRST_PAGE = 0
MAX_SHOWING_PAGE_BUTTON_COUNT = 5

SLOT_X_COUNT = 7
SLOT_Y_COUNT = 9
SLOT_COUNT_BY_PAGE = SLOT_X_COUNT * SLOT_Y_COUNT

class SelectRewardBox(ui.ScriptWindow):

	@staticmethod
	def CanUseSelectRewardBox(interface):
		if not selectRewardBox.IsPassedLastClosedTimeDelay():
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.SELECT_REWARD_BOX_USE_AFTER_TIME_LIMIT)
			return False

		if player.CountEmptyInventory() < EMPTY_SPACE_FOR_OPEN:
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.SELECT_REWARD_BOX_NEED_INVENTORY_SPACE_1)
			return

		if player.IsSetAffectFlag(chr.AFF_POLYMORPH):
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.SELECT_REWARD_BOX_CANT_USE_POLYMORPHING)
			return False

		if interface.IsOpenPrivateShopBuilder():
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.SELECT_REWARD_BOX_CANT_USE_OTHER_WINDOW)
			return False

		if app.ENABLE_PRIVATESHOP_SEARCH_SYSTEM:
			if interface.IsPrivateShopSearchOpen():
				chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.SELECT_REWARD_BOX_CANT_USE_OTHER_WINDOW)
				return False

		if interface.IsExchangeOpen():
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.SELECT_REWARD_BOX_CANT_USE_OTHER_WINDOW)
			return False

		if player.IsOpenSafeBox():
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.SELECT_REWARD_BOX_CANT_USE_OTHER_WINDOW)
			return False

		if player.IsOpenMall():
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.SELECT_REWARD_BOX_CANT_USE_OTHER_WINDOW)
			return False

		if shop.IsOpen():
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.SELECT_REWARD_BOX_CANT_USE_OTHER_WINDOW)
			return False

		return True

	def __init__(self):
		ui.ScriptWindow.__init__(self)
		selectRewardBox.SetHandler(self)

		self.__Initialize()
		self.__LoadWindow()

	def __del__(self):
		selectRewardBox.ClearHandler()
		ui.ScriptWindow.__del__(self)
		self.__Initialize()

	def __Initialize(self):
		self.is_loaded = False

		self.board = None
		self.check_box_uncheck_image = None
		self.check_box_check_image = None
		self.reward_slot = None
		self.selected_item_text = None
		self.left_arrow_button = None
		self.right_arrow_button = None
		self.recv_button = None
		self.cancel_button = None
		self.rewind_button = None

		self.page_button_list = []
		self.is_show_only_usable_item_mode = False
		self.showing_page_button_dict = {}
		self.select_box_vnum = 0
		self.slot_size_by_item = 0
		self.max_item_count_by_page = 0
		self.current_viewing_page = FIRST_PAGE
		self.select_box_inven_pos = selectRewardBox.EXCEPTION_POSITION
		self.selected_reward_item_global_pos = selectRewardBox.EXCEPTION_POSITION
		self.reward_item_data = []
		self.usable_reward_item_data = []

		self.recv_question_dialog = None

		self.interface = None
		self.inventory = None
		self.tooltip = None

		selectRewardBox.SetUsingSelectBoxInvenPos(self.select_box_inven_pos)
		selectRewardBox.SetShowOnlyUsableMode(self.is_show_only_usable_item_mode)
		selectRewardBox.SetBoxLastClosedTime()

	def __InitializeBoxInfo(self):
		self.selected_reward_item_global_pos = selectRewardBox.EXCEPTION_POSITION

		self.slot_size_by_item = selectRewardBox.GetSlotSizeByItem(self.select_box_vnum)
		self.max_item_count_by_page = (SLOT_Y_COUNT // self.slot_size_by_item) * SLOT_X_COUNT

		self.reward_item_data = selectRewardBox.GetRewardItemInfo(self.select_box_vnum)
		self.usable_reward_item_data = selectRewardBox.GetUsableRewardItemInfo(self.select_box_vnum)

	def __LoadWindow(self):
		if self.is_loaded:
			return

		try:
			loader = ui.PythonScriptLoader()
			loader.LoadScriptFile(self, "UIScript/SelectRewardBox.py")
		except:
			import exception
			exception.Abort("SelectRewardBox.__LoadWindow() was failed.")

		self.board = self.GetChild("board")
		self.board.SetCloseEvent(ui.__mem_func__(self.Close))

		self.check_box_uncheck_image = self.GetChild("check_box_uncheck_image")
		self.check_box_uncheck_image.SetEvent(ui.__mem_func__(self.__ChangeViewMode), "mouse_click")
		self.check_box_uncheck_image.SetEvent(ui.__mem_func__(self.__OverInCheckBox), "mouse_over_in")
		self.check_box_uncheck_image.SetEvent(ui.__mem_func__(self.__OverOutCheckBox), "mouse_over_out")

		self.check_box_check_image = self.GetChild("check_box_check_image")
		self.check_box_check_image.SetEvent(ui.__mem_func__(self.__ChangeViewMode), "mouse_click")
		self.check_box_check_image.SetEvent(ui.__mem_func__(self.__OverInCheckBox), "mouse_over_in")
		self.check_box_check_image.SetEvent(ui.__mem_func__(self.__OverOutCheckBox), "mouse_over_out")

		self.left_arrow_button = self.GetChild("left_arrow_button")
		self.left_arrow_button.SetEvent(ui.__mem_func__(self.__OnClickLeftArrowButton))

		self.right_arrow_button = self.GetChild("right_arrow_button")
		self.right_arrow_button.SetEvent(ui.__mem_func__(self.__OnClickRightArrowButton))
		self.right_arrow_button.LeftRightReverse()

		self.cancel_button = self.GetChild("cancel_button")
		self.cancel_button.SetEvent(ui.__mem_func__(self.Close))

		self.rewind_button = self.GetChild("rewind_button")
		self.rewind_button.SetEvent(ui.__mem_func__(self.__OnClickRewindButton))

		self.recv_button = self.GetChild("recv_button")
		self.recv_button.SetEvent(ui.__mem_func__(self.__OnClickRecvButton))

		self.reward_slot = self.GetChild("reward_slot")
		self.reward_slot.SetOverInItemEvent(ui.__mem_func__(self.__OverInItem))
		self.reward_slot.SetOverOutItemEvent(ui.__mem_func__(self.__OverOutItem))
		self.reward_slot.SetSelectItemSlotEvent(ui.__mem_func__(self.__OnSelectItem))

		self.selected_item_text = self.GetChild("selected_item_text")

		self.is_loaded = True

	def Show(self, use_inven_pos):
		self.select_box_inven_pos = use_inven_pos
		self.select_box_vnum = player.GetItemIndex(use_inven_pos)

		selectRewardBox.SetUsingSelectBoxInvenPos(use_inven_pos)

		self.__InitializeBoxInfo()
		self.__ChangePage(FIRST_PAGE)

		if self.is_show_only_usable_item_mode:
			self.check_box_check_image.Show()
			self.check_box_uncheck_image.Hide()
		else:
			self.check_box_check_image.Hide()
			self.check_box_uncheck_image.Show()

		if app.WJ_ENABLE_TRADABLE_ICON:
			if self.interface:
				self.interface.SetOnTopWindow(player.ON_TOP_WND_SELECT_REWARD_BOX)
				self.interface.RefreshMarkInventoryBag()

			if self.inventory:
				self.inventory.wndItem.SetCantMouseEventSlot(self.select_box_inven_pos)

		self.SetTop()
		ui.ScriptWindow.Show(self)

	def Close(self):
		self.__OnCloseQuestionDialog()

		if app.WJ_ENABLE_TRADABLE_ICON:
			if self.interface:
				self.interface.SetOnTopWindow(player.ON_TOP_WND_NONE)
				self.interface.RefreshMarkInventoryBag()

			if self.inventory:
				self.inventory.wndItem.SetCanMouseEventSlot(self.select_box_inven_pos)

		self.select_box_inven_pos = selectRewardBox.EXCEPTION_POSITION
		self.selected_reward_item_global_pos = selectRewardBox.EXCEPTION_POSITION
		self.is_show_only_usable_item_mode = False

		selectRewardBox.SetUsingSelectBoxInvenPos(self.select_box_inven_pos)
		selectRewardBox.SetShowOnlyUsableMode(self.is_show_only_usable_item_mode)
		selectRewardBox.SetBoxLastClosedTime()

		#net.SendCommandPacket(net.PLAYER_CMD_SELECT_REWARD_BOX, selectRewardBox.SUB_CMD_CLOSE_UI, "0 0")
		net.SendCommandPacket("/select_reward_box %d 0 0" % selectRewardBox.SUB_CMD_CLOSE_UI)

		self.Hide()

	def OnPressEscapeKey(self):
		self.Close()
		return True

	def BindInterface(self, interface):
		self.interface = proxy(interface)

	def BindInventory(self, inventory):
		self.inventory = proxy(inventory)

	def BindItemToolTip(self, tooltip):
		self.tooltip = proxy(tooltip)

	def __ChangeViewMode(self):
		self.is_show_only_usable_item_mode = not self.is_show_only_usable_item_mode
		selectRewardBox.SetShowOnlyUsableMode(self.is_show_only_usable_item_mode)

		if self.is_show_only_usable_item_mode:
			self.check_box_check_image.Show()
			self.check_box_uncheck_image.Hide()
		else:
			self.check_box_check_image.Hide()
			self.check_box_uncheck_image.Show()

		self.__InitializeBoxInfo()
		self.__ChangePage(FIRST_PAGE)

		self.__RefreshItemGuideText()

	def __OverInCheckBox(self):
		if not self.tooltip:
			return

		self.tooltip.ClearToolTip()
		self.tooltip.AutoAppendTextLine(uiScriptLocale.SELECT_BOX_TOOLTIP_ONLY_USABLE_ITEM)
		self.tooltip.AlignHorizonalCenter()
		self.tooltip.ShowToolTip()

	def __OverOutCheckBox(self):
		if self.tooltip:
			self.tooltip.HideToolTip()

	def __OnSelectItem(self, target_slot_local_pos):
		self.__OnCloseQuestionDialog()

		items = self.__GetRewardItemDataByCurrentViewMode()
		if not items:
			return

		start = self.current_viewing_page * self.max_item_count_by_page
		end = min(len(items), start + self.max_item_count_by_page)

		global_pos = selectRewardBox.EXCEPTION_POSITION

		item_order = 0
		for pos in xrange(start, end):
			local_pos = self.__GetLocalSlotPosByLocalItemOrder(item_order)
			if local_pos == target_slot_local_pos:
				global_pos = pos
				break
			item_order += 1

		if global_pos == selectRewardBox.EXCEPTION_POSITION:
			return

		if self.selected_reward_item_global_pos == global_pos:
			self.reward_slot.DeactivateSlot(target_slot_local_pos)
			self.selected_reward_item_global_pos = selectRewardBox.EXCEPTION_POSITION
			self.__RefreshItemGuideText()
			return

		for i in xrange(SLOT_COUNT_BY_PAGE):
			self.reward_slot.DeactivateSlot(i)

		self.reward_slot.ActivateSlot(target_slot_local_pos)
		self.selected_reward_item_global_pos = global_pos

		if self.selected_reward_item_global_pos != selectRewardBox.EXCEPTION_POSITION:
			if self.__GetSelectedItemPage() != self.current_viewing_page:
				self.rewind_button.Show()
			else:
				self.rewind_button.Hide()
		else:
			self.rewind_button.Hide()

		self.__RefreshItemGuideText()

	def __OverInItem(self, target_slot_local_pos):
		if not self.tooltip:
			return

		item_data = self.__GetRewardItemDataByLocalSlotPos(target_slot_local_pos)
		if not item_data:
			return

		item_vnum, item_count = item_data

		metin_slot = [0 for i in xrange(player.METIN_SOCKET_MAX_NUM)]
		attr_slot = [(0, 0) for i in xrange(player.ATTRIBUTE_SLOT_MAX_NUM)]

		self.tooltip.ClearToolTip()
		self.tooltip.AddItemData(item_vnum, metin_slot, attr_slot)
		self.tooltip.ShowToolTip()

	def __OverOutItem(self):
		if self.tooltip:
			self.tooltip.HideToolTip()

	def __OnClickLeftArrowButton(self):
		item_count = len(self.__GetRewardItemDataByCurrentViewMode())
		if item_count <= 0:
			return

		page_count = (item_count + self.max_item_count_by_page - 1) // self.max_item_count_by_page
		if page_count <= 1:
			return

		current_group = self.current_viewing_page // MAX_SHOWING_PAGE_BUTTON_COUNT
		if current_group <= 0:
			return

		new_page = (current_group - 1) * MAX_SHOWING_PAGE_BUTTON_COUNT
		self.__ChangePage(new_page)

	def __OnClickRightArrowButton(self):
		item_count = len(self.__GetRewardItemDataByCurrentViewMode())
		if item_count <= 0:
			return

		page_count = (item_count + self.max_item_count_by_page - 1) // self.max_item_count_by_page
		if page_count <= 1:
			return

		current_group = self.current_viewing_page // MAX_SHOWING_PAGE_BUTTON_COUNT
		next_group_start = (current_group + 1) * MAX_SHOWING_PAGE_BUTTON_COUNT

		if next_group_start >= page_count:
			return

		self.__ChangePage(next_group_start)

	def __OnClickRewindButton(self):
		if self.selected_reward_item_global_pos == selectRewardBox.EXCEPTION_POSITION:
			return

		page = self.__GetSelectedItemPage()
		if page != self.current_viewing_page:
			self.__ChangePage(page)

	def __OnClickRecvButton(self):
		if self.selected_reward_item_global_pos == selectRewardBox.EXCEPTION_POSITION:
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.SELECT_REWARD_BOX_SELECT_ITEM_FIRST)
			return

		items = self.__GetRewardItemDataByCurrentViewMode()
		if not items:
			return

		global_pos = self.selected_reward_item_global_pos
		if global_pos < 0 or global_pos >= len(items):
			return

		item_vnum, item_count = items[global_pos]

		item.SelectItem(item_vnum)
		item_name = item.GetItemName()

		dlg = uiCommon.MultilineQuestionDialog()
		dlg.SetAutoControlSize(dlg.GetWidth())
		dlg.SetLineInterval(25)

		dlg.AppendTextToList(uiScriptLocale.SELECT_BOX_QUESTION_RECV_ITEM_1)
		dlg.AppendTextToList(item_name)
		dlg.AppendTextToList(str(item_count))
		dlg.AppendTextToList(uiScriptLocale.SELECT_BOX_QUESTION_RECV_ITEM_3)
		dlg.SetTextFontColorRange(1, ITEM_NAME_COLOR)

		dlg.SetAcceptEvent(ui.__mem_func__(self.__OnAcceptQuestionDialog))
		dlg.SetCancelEvent(ui.__mem_func__(self.__OnCloseQuestionDialog))

		dlg.AddFlag("not_capture")
		dlg.Lock()
		dlg.Open()

		self.recv_question_dialog = dlg

	def __OnAcceptQuestionDialog(self):
		self.__OnCloseQuestionDialog()

		if player.CountEmptyInventory() < EMPTY_SPACE_FOR_OPEN:
			chat.AppendChat(chat.CHAT_TYPE_INFO, localeInfo.SELECT_REWARD_BOX_NEED_INVENTORY_SPACE_2)
			return

		if self.selected_reward_item_global_pos != selectRewardBox.EXCEPTION_POSITION:
			selected_reward_item_global_pos = self.selected_reward_item_global_pos
			if self.is_show_only_usable_item_mode:
				usable_item = self.usable_reward_item_data[self.selected_reward_item_global_pos]

				for i in xrange(len(self.reward_item_data)):
					if self.reward_item_data[i][0] == usable_item[0] and self.reward_item_data[i][1] == usable_item[1]:
						selected_reward_item_global_pos = i
						break

			#net.SendCommandPacket(net.PLAYER_CMD_SELECT_REWARD_BOX, selectRewardBox.SUB_CMD_RECEIVE_REWARD_ITEM, "%d %d" %\
			#	(self.select_box_inven_pos, selected_reward_item_global_pos))
			net.SendCommandPacket("/select_reward_box %d %d %d" %\
				(selectRewardBox.SUB_CMD_RECEIVE_REWARD_ITEM, self.select_box_inven_pos, selected_reward_item_global_pos))

		self.Close()

	def __OnCloseQuestionDialog(self):
		if self.recv_question_dialog:
			self.recv_question_dialog.Unlock()
			self.recv_question_dialog.Close()
			self.recv_question_dialog = None

	def __ChangePage(self, view_page_index):
		self.__OnCloseQuestionDialog()

		self.current_viewing_page = view_page_index

		items = self.__GetRewardItemDataByCurrentViewMode()
		for i in xrange(SLOT_COUNT_BY_PAGE):
			self.reward_slot.ClearSlot(i)

		if items:
			start = view_page_index * self.max_item_count_by_page
			end = min(len(items), start + self.max_item_count_by_page)

			item_order = 0
			for global_pos in xrange(start, end):
				local_slot_pos = self.__GetLocalSlotPosByLocalItemOrder(item_order)
				if local_slot_pos == -1:
					break

				item_vnum, item_count = items[global_pos]
				self.reward_slot.SetItemSlot(local_slot_pos, item_vnum, item_count)

				if selectRewardBox.IsPlayerUsableItem(item_vnum):
					self.reward_slot.SetUsableSlotOnTopWnd(local_slot_pos)
				else:
					self.reward_slot.SetUnusableSlotOnTopWnd(local_slot_pos)

				item_order += 1

		local_pos = self.__GetLocalPosByGlobalPos(self.selected_reward_item_global_pos)
		if local_pos != selectRewardBox.EXCEPTION_POSITION:
			self.reward_slot.ActivateSlot(local_pos)

		self.__RefreshButtonList(view_page_index)

	def __GetSelectedItemPage(self):
		if self.selected_reward_item_global_pos == selectRewardBox.EXCEPTION_POSITION:
			return FIRST_PAGE

		return self.selected_reward_item_global_pos // self.max_item_count_by_page

	def __RefreshButtonList(self, view_page_index):
		item_count = len(self.__GetRewardItemDataByCurrentViewMode())

		if item_count <= 0:
			page_count = 1
		else:
			page_count = (item_count + self.max_item_count_by_page - 1) // self.max_item_count_by_page

		current_group = view_page_index // MAX_SHOWING_PAGE_BUTTON_COUNT

		min_showing_button_index = current_group * MAX_SHOWING_PAGE_BUTTON_COUNT
		max_showing_button_index = min(page_count, min_showing_button_index + MAX_SHOWING_PAGE_BUTTON_COUNT)

		for btn in self.page_button_list:
			btn.Hide()

		self.page_button_list = []
		self.showing_page_button_dict = {}

		for page_index in xrange(min_showing_button_index, max_showing_button_index):
			btn = ui.Button()
			btn.SetParent(self.board)
			btn.SetUpVisual("d:/ymir work/ui/game/select_reward_box/page_button_default.sub")
			btn.SetOverVisual("d:/ymir work/ui/game/select_reward_box/page_button_over.sub")
			btn.SetDownVisual("d:/ymir work/ui/game/select_reward_box/page_button_down.sub")
			btn.SetPosition(40 + (page_index - min_showing_button_index) * 36, 360)

			btn.SetText(str(page_index + 1))
			btn.SetEvent(ui.__mem_func__(self.__ChangePage), page_index)

			if page_index == self.current_viewing_page:
				btn.Down()
				btn.Disable()
			else:
				btn.SetUp()
				btn.Enable()

			btn.Show()

			self.page_button_list.append(btn)
			self.showing_page_button_dict[page_index] = btn

		if min_showing_button_index > 0:
			self.left_arrow_button.Show()
		else:
			self.left_arrow_button.Hide()

		if max_showing_button_index < page_count:
			self.right_arrow_button.Show()
		else:
			self.right_arrow_button.Hide()

		if self.selected_reward_item_global_pos != selectRewardBox.EXCEPTION_POSITION:
			if self.__GetSelectedItemPage() != self.current_viewing_page:
				self.rewind_button.Show()
			else:
				self.rewind_button.Hide()
		else:
			self.rewind_button.Hide()

	def __RefreshItemGuideText(self):
		if self.selected_reward_item_global_pos == selectRewardBox.EXCEPTION_POSITION:
			self.selected_item_text.SetText(uiScriptLocale.SELECT_BOX_SELECTED_ITEM_TEXT_1)
			return

		items = self.__GetRewardItemDataByCurrentViewMode()
		if not items:
			self.selected_item_text.SetText(uiScriptLocale.SELECT_BOX_SELECTED_ITEM_TEXT_1)
			return

		global_pos = self.selected_reward_item_global_pos
		if global_pos < 0 or global_pos >= len(items):
			self.selected_item_text.SetText(uiScriptLocale.SELECT_BOX_SELECTED_ITEM_TEXT_1)
			return

		item_vnum, item_count = items[global_pos]

		item.SelectItem(item_vnum)

		self.selected_item_text.SetText("%s, %d" % (item.GetItemName(), item_count))

	def __GetRewardItemDataByLocalSlotPos(self, local_slot_pos):
		items = self.__GetRewardItemDataByCurrentViewMode()
		if not items:
			return None

		start = self.current_viewing_page * self.max_item_count_by_page
		end = min(len(items), start + self.max_item_count_by_page)

		item_order = 0
		for global_pos in xrange(start, end):
			local_pos = self.__GetLocalSlotPosByLocalItemOrder(item_order)
			if local_pos == local_slot_pos:
				return items[global_pos]
			item_order += 1

		return None

	def __GetLocalPosByGlobalPos(self, global_pos):
		start = self.current_viewing_page * self.max_item_count_by_page
		end = start + self.max_item_count_by_page

		if global_pos < start or global_pos >= end:
			return selectRewardBox.EXCEPTION_POSITION

		local_item_order = global_pos - start
		return self.__GetLocalSlotPosByLocalItemOrder(local_item_order)

	def __GetLocalSlotPosByLocalItemOrder(self, item_order):
		x = 0
		y = 0
		current_order = 0

		while True:
			if y + self.slot_size_by_item > SLOT_Y_COUNT:
				return selectRewardBox.EXCEPTION_POSITION

			if current_order == item_order:
				return y * SLOT_X_COUNT + x

			x += 1
			if x >= SLOT_X_COUNT:
				x = 0
				y += self.slot_size_by_item

			current_order += 1

	def __GetRewardItemDataByCurrentViewMode(self):
		if self.is_show_only_usable_item_mode:
			return self.usable_reward_item_data
		return self.reward_item_data
