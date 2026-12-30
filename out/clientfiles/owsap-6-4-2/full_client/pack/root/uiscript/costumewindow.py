import uiScriptLocale
import item
import app

if app.ENABLE_ADDITIONAL_EQUIPMENT_PAGE:
	COSTUME_START_INDEX = 0
else:
	COSTUME_START_INDEX = item.COSTUME_SLOT_START

window = {
	"name" : "CostumeWindow",

	"x" : SCREEN_WIDTH - 175 - 140,
	"y" : SCREEN_HEIGHT - 37 - 565,

	"style" : ("movable", "float",),

	"width" : 140,
	"height" : (180 + 47), #기존보다 47 길어짐

	"children" :
	(
		{
			"name" : "board",
			"type" : "board",
			"style" : ("attach",),

			"x" : 0,
			"y" : 0,

			"width" : 140,
			"height" : (180 + 47),
		
			"children" :
			(
				## Title
				{
					"name" : "TitleBar",
					"type" : "titlebar",
					"style" : ("attach",),

					"x" : 6,
					"y" : 6,

					"width" : 130,
					"color" : "yellow",

					"children" :
					(
						{ "name":"TitleName", "type":"text", "x":60, "y":3, "text":uiScriptLocale.COSTUME_WINDOW_TITLE, "text_horizontal_align":"center" },
					),
				},

				## Equipment Slot
				{
					"name" : "Costume_Base",
					"type" : "image",

					"x" : 13,
					"y" : 38,
				
					# ENABLE_SHARED_PACK_CHANGE_LOCALE_PATH : shared 경로 변경
					#"image" : uiScriptLocale.LOCALE_UISCRIPT_PATH + "costume/new_costume_bg.jpg",					
					"image" : "shared/common/ui/costume/new_costume_bg.jpg",				

					"children" :
					(

						{
							"name" : "CostumeSlot",
							"type" : "slot",

							"x" : 3,
							"y" : 3,

							"width" : 127,
							"height" : 145 + 47,

							"slot" : (
										{"index":item.COSTUME_SLOT_BODY, "x":62, "y":45, "width":32, "height":64},#몸
										{"index":item.COSTUME_SLOT_HAIR, "x":62, "y": 9, "width":32, "height":32},#머리
										{"index":item.COSTUME_SLOT_MOUNT, "x":5, "y":126, "width":32, "height":32},#마운트
										{"index":item.COSTUME_SLOT_ACCE, "x":70, "y":126, "width":32, "height":32},#악세서리
										{"index":item.COSTUME_SLOT_WEAPON, "x":13, "y":13, "width":32, "height":96},#무기
										{"index":item.COSTUME_SLOT_AURA, "x":37, "y":126, "width":32, "height":32},#영기
									),
						},
					),
				},
			),
		},
	),
}