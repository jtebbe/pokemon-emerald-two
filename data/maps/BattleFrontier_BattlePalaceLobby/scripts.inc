BattleFrontier_BattlePalaceLobby_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, BattleFrontier_CheckIntermission
	map_script MAP_SCRIPT_ON_FRAME_TABLE, BattleFrontier_IntermissionOnFrame
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, BattleFrontier_BattlePalaceLobby_OnWarp
	.byte 0

BattleFrontier_BattlePalaceLobby_OnWarp:
	map_script_2 VAR_TEMP_1, 0, BattleFrontier_BattlePalaceLobby_EventScript_TurnPlayerNorth
	.2byte 0

BattleFrontier_BattlePalaceLobby_EventScript_TurnPlayerNorth::
	setvar VAR_TEMP_1, 1
	turnobject LOCALID_PLAYER, DIR_NORTH
	end

EventScript_OpenDraftHouse::
	lockall
	msgbox BattleFrontier_BattlePalaceLobby_Text_Welcome, MSGBOX_DEFAULT
	goto_if_eq VAR_DRAFT_HOUSE_CLEAR_STREAK, 0, BattleFrontier_BattlePalaceLobby_AskEnter
	copyvar VAR_0x8008, VAR_DRAFT_HOUSE_CLEAR_STREAK
	call BattleFrontier_EventScript_AnnounceWinningRuns
BattleFrontier_BattlePalaceLobby_AskEnter:
	goto_if_eq VAR_LAST_TALKED, LOCALID_PALACE_ATTENDANT_RIGHT, BattleFrontier_BattlePalaceLobby_AskOpen
	setvar VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_SINGLES
	msgbox BattleFrontier_BattlePalaceLobby_Text_Enter, MSGBOX_YESNO
	goto BattleFrontier_BattlePalaceLobby_Confirm

BattleFrontier_BattlePalaceLobby_AskOpen:
	setvar VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_DOUBLES
	msgbox BattleFrontier_BattlePalaceLobby_Text_EnterOpen, MSGBOX_YESNO

BattleFrontier_BattlePalaceLobby_Confirm:
	goto_if_ne VAR_RESULT, YES, BattleFrontier_BattlePalaceLobby_Decline
	msgbox BattleFrontier_BattlePalaceLobby_Text_StartDraft, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	special ShowDraftHouse
	waitstate
	specialvar VAR_RESULT, IsDraftHouseGauntletActive
	goto_if_eq VAR_RESULT, FALSE, BattleFrontier_BattlePalaceLobby_Decline
	setvar VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_PALACE
	getplayerxy VAR_0x8004, VAR_0x8005
	goto_if_eq VAR_0x8004, 19, BattleFrontier_BattlePalaceLobby_RightDesk
	setvar VAR_LAST_TALKED, LOCALID_PALACE_ATTENDANT_LEFT
	goto BattleFrontier_BattlePalaceLobby_WalkToDoor

BattleFrontier_BattlePalaceLobby_RightDesk:
	setvar VAR_LAST_TALKED, LOCALID_PALACE_ATTENDANT_RIGHT

BattleFrontier_BattlePalaceLobby_WalkToDoor:
	applymovement VAR_LAST_TALKED, BattleFrontier_BattlePalaceLobby_Movement_WalkToDoor
	applymovement LOCALID_PLAYER, BattleFrontier_BattlePalaceLobby_Movement_WalkToDoor
	waitmovement 0
	opendoor VAR_0x8004, 4
	waitdooranim
	applymovement VAR_LAST_TALKED, BattleFrontier_BattlePalaceLobby_Movement_AttendantEnterDoor
	applymovement LOCALID_PLAYER, BattleFrontier_BattlePalaceLobby_Movement_PlayerEnterDoor
	waitmovement 0
	closedoor VAR_0x8004, 4
	waitdooranim
	warp MAP_BATTLE_FRONTIER_BATTLE_PALACE_CORRIDOR, 8, 13
	waitstate
	end

BattleFrontier_BattlePalaceLobby_Decline:
	releaseall
	end

BattleFrontier_BattlePalaceLobby_Text_Welcome:
	.string "Where the hearts of Trainers are put\n"
	.string "to the test…\p"
	.string "I welcome you to the Battle Palace.$"

BattleFrontier_BattlePalaceLobby_Text_Enter:
	.string "This draft is held without restricted\n"
	.string "or Mythical Pokémon.\p"
	.string "Will you enter the tournament?$"

BattleFrontier_BattlePalaceLobby_Text_EnterOpen:
	.string "In this draft, you may choose\n"
	.string "restricted and Mythical Pokémon.\p"
	.string "Will you enter the tournament?$"

BattleFrontier_BattlePalaceLobby_Text_StartDraft:
	.string "Choose your six Pokémon with care.\n"
	.string "Four will battle in each game.\p"
	.string "Let the draft begin.$"

BattleFrontier_BattlePalaceLobby_Movement_WalkToDoor:
	walk_up
	step_end

BattleFrontier_BattlePalaceLobby_Movement_AttendantEnterDoor:
	walk_up
	set_invisible
	step_end

BattleFrontier_BattlePalaceLobby_Movement_PlayerEnterDoor:
	walk_up
	walk_up
	set_invisible
	step_end

BattleFrontier_BattlePalaceLobby_EventScript_RulesBoard::
	msgbox BattleFrontier_BattlePalaceLobby_Text_RulesBoard, MSGBOX_SIGN
	end

BattleFrontier_BattlePalaceLobby_Text_RulesBoard:
	.string "At the Battle Palace, you choose your\n"
	.string "partners in a draft.\p"
	.string "The attendant on the right conducts a\n"
	.string "draft that includes restricted and\l"
	.string "Mythical Pokémon.\p"
	.string "The attendant on the left holds a\n"
	.string "draft without them.\p"
	.string "Win three matches to claim the title.\n"
	.string "Each match is best of three.$"

BattleFrontier_BattlePalaceLobby_EventScript_Draft::
	msgbox BattleFrontier_BattlePalaceLobby_Text_Draft, MSGBOX_SIGN
	end

BattleFrontier_BattlePalaceLobby_Text_Draft:
	.string "Eight Trainers will choose from a\n"
	.string "field of 72 Pokémon.\p"
	.string "Use L and R to browse all three\n"
	.string "pages when it's your turn.\p"
	.string "Once each Trainer has chosen six,\n"
	.string "the draft is over!\p"
	.string "The last Trainer to choose in one\n"
	.string "round will be the first to choose in\l"
	.string "the next.$"

BattleFrontier_BattlePalaceLobby_EventScript_Bracket::
	msgbox BattleFrontier_BattlePalaceLobby_Text_Bracket, MSGBOX_SIGN
	end

BattleFrontier_BattlePalaceLobby_Text_Bracket:
	.string "Three matches stand between you and\n"
	.string "the title. Win two games to advance in\l"
	.string "each match.\p"
	.string "Before each game, choose four of your\n"
	.string "six Pokémon to battle.\p"
	.string "When you seek your second or fourth\n"
	.string "title in a row, Spenser, the Palace\l"
	.string "Maven, will join the draft.$"

BattleFrontier_BattlePalaceLobby_EventScript_BlackBelt::
	msgbox BattleFrontier_BattlePalaceLobby_Text_BlackBelt, MSGBOX_NPC
	end

BattleFrontier_BattlePalaceLobby_Text_BlackBelt:
	.string "My first pick got all the cheers.\n"
	.string "My last pick won the final!$"

BattleFrontier_BattlePalaceLobby_EventScript_Maniac::
	msgbox BattleFrontier_BattlePalaceLobby_Text_Maniac, MSGBOX_NPC
	end

BattleFrontier_BattlePalaceLobby_Text_Maniac:
	.string "When I pick last, I get two turns\n"
	.string "in a row. What a steal!$"

BattleFrontier_BattlePalaceLobby_EventScript_Man::
	msgbox BattleFrontier_BattlePalaceLobby_Text_Man, MSGBOX_NPC
	end

BattleFrontier_BattlePalaceLobby_Text_Man:
	.string "That board shook up my whole plan!\n"
	.string "I couldn't find a rain setter.$"

BattleFrontier_BattlePalaceLobby_EventScript_Beauty::
	msgbox BattleFrontier_BattlePalaceLobby_Text_Beauty, MSGBOX_NPC
	end

BattleFrontier_BattlePalaceLobby_Text_Beauty:
	.string "In game two, I switched my leads.\n"
	.string "My opponent never saw it coming!$"
