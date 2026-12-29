BattleFrontier_BattleArenaLobby_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, BattleFrontier_CheckIntermission
	map_script MAP_SCRIPT_ON_FRAME_TABLE, BattleFrontier_IntermissionOnFrame
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, BattleFrontier_BattleArenaLobby_OnWarp
	.byte 0

BattleFrontier_BattleArenaLobby_OnWarp:
	map_script_2 VAR_TEMP_1, 0, BattleFrontier_BattleArenaLobby_EventScript_TurnPlayerNorth
	.2byte 0

BattleFrontier_BattleArenaLobby_EventScript_TurnPlayerNorth::
	setvar VAR_TEMP_1, 1
	turnobject LOCALID_PLAYER, DIR_NORTH
	end

EventScript_OpenGrandCasino::
	lockall
	msgbox BattleFrontier_BattleArenaLobby_Text_Welcome, MSGBOX_DEFAULT
	goto_if_eq VAR_GRAND_CASINO_CLEAR_STREAK, 0, BattleFrontier_BattleArenaLobby_AskEnter
	copyvar VAR_0x8008, VAR_GRAND_CASINO_CLEAR_STREAK
	call BattleFrontier_EventScript_AnnounceWinningRuns
BattleFrontier_BattleArenaLobby_AskEnter:
	msgbox BattleFrontier_BattleArenaLobby_Text_Enter, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, BattleFrontier_BattleArenaLobby_ExitMenu
	msgbox BattleFrontier_BattleArenaLobby_Text_ChooseRegulation, MSGBOX_DEFAULT
	closemessage
	multichoice 0, 0, MULTI_GRAND_CASINO_REGULATION, FALSE
	goto_if_ge VAR_RESULT, CASINO_REG_COUNT, BattleFrontier_BattleArenaLobby_ExitMenu
	copyvar VAR_0x8004, VAR_RESULT
	specialvar VAR_RESULT, ValidateGrandCasinoParty
	goto_if_eq VAR_RESULT, FALSE, BattleFrontier_BattleArenaLobby_IllegalParty
	special StartGrandCasino
	setvar VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_ARENA
	call BattleFrontier_BattleArenaLobby_EventScript_WalkToDoor
	warp MAP_BATTLE_FRONTIER_BATTLE_ARENA_CORRIDOR, 9, 13
	waitstate
	end

BattleFrontier_BattleArenaLobby_IllegalParty:
	call_if_eq VAR_0x8007, TRUE, BattleFrontier_BattleArenaLobby_NeedSix
	goto_if_eq VAR_0x8005, FALSE, BattleFrontier_BattleArenaLobby_CheckItems
	msgbox BattleFrontier_BattleArenaLobby_Text_IllegalParty, MSGBOX_DEFAULT
	goto_if_eq VAR_0x8006, FALSE, BattleFrontier_BattleArenaLobby_Retry
	msgbox BattleFrontier_BattleArenaLobby_Text_AlsoItems, MSGBOX_DEFAULT
	goto BattleFrontier_BattleArenaLobby_Retry

BattleFrontier_BattleArenaLobby_CheckItems:
	goto_if_eq VAR_0x8006, FALSE, BattleFrontier_BattleArenaLobby_Retry
	msgbox BattleFrontier_BattleArenaLobby_Text_ItemsOnly, MSGBOX_DEFAULT
BattleFrontier_BattleArenaLobby_Retry:
	msgbox BattleFrontier_BattleArenaLobby_Text_ChangeTeam, MSGBOX_DEFAULT

BattleFrontier_BattleArenaLobby_ExitMenu:
	closemessage
	releaseall
	end

BattleFrontier_BattleArenaLobby_NeedSix:
	msgbox BattleFrontier_BattleArenaLobby_Text_NeedSix, MSGBOX_DEFAULT
	return

BattleFrontier_EventScript_AnnounceWinningRuns::
	buffernumberstring STR_VAR_1, VAR_0x8008
	goto_if_eq VAR_0x8008, 1, BattleFrontier_EventScript_FirstWinningRun
	msgbox BattleFrontier_Text_WinningRuns, MSGBOX_DEFAULT
	return

BattleFrontier_EventScript_FirstWinningRun:
	msgbox BattleFrontier_Text_FirstWinningRun, MSGBOX_DEFAULT
	return

BattleFrontier_Text_FirstWinningRun:
	.string "Welcome back! You've won your first\n"
	.string "challenge.$"

BattleFrontier_Text_WinningRuns:
	.string "Welcome back! You've won\n"
	.string "{STR_VAR_1} challenges in a row.$"

BattleFrontier_BattleArenaLobby_Text_Welcome:
	.string "Welcome to the Battle Casino,\n"
	.string "where luck reigns supreme!$"

BattleFrontier_BattleArenaLobby_Text_Enter:
	.string "Would you like to enter the Casino?$"

BattleFrontier_BattleArenaLobby_Text_ChooseRegulation:
	.string "Excellent! Which regulation\n"
	.string "would you like to try?$"

BattleFrontier_BattleArenaLobby_Text_NeedSix:
	.string "You'll need a full team of six\n"
	.string "Pokémon to enter the Casino.$"

BattleFrontier_BattleArenaLobby_Text_IllegalParty:
	.string "Sorry, these team members can't\n"
	.string "enter together under this\l"
	.string "regulation.\p"
	.string "{STR_VAR_1}.\p"
	.string "Check the restricted limit and\n"
	.string "bring six different species.\l"
	.string "Eggs can't enter.$"

BattleFrontier_BattleArenaLobby_Text_AlsoItems:
	.string "Also, no two Pokémon may hold\n"
	.string "the same item.$"

BattleFrontier_BattleArenaLobby_Text_ItemsOnly:
	.string "Sorry, these Pokémon are holding\n"
	.string "duplicate items.\p"
	.string "{STR_VAR_1}.\p"
	.string "No two Pokémon may hold the\n"
	.string "same item.$"

BattleFrontier_BattleArenaLobby_Text_ChangeTeam:
	.string "Please make the necessary changes\n"
	.string "or choose a different regulation.$"

BattleFrontier_BattleArenaLobby_EventScript_WalkToDoor::
	applymovement LOCALID_ARENA_ATTENDANT, BattleFrontier_BattleArenaLobby_Movement_AttendantWalkToLeftDoor
	applymovement LOCALID_PLAYER, BattleFrontier_BattleArenaLobby_Movement_PlayerWalkToLeftDoor
	waitmovement 0
	opendoor 2, 2
	waitdooranim
	applymovement LOCALID_ARENA_ATTENDANT, BattleFrontier_BattleArenaLobby_Movement_AttendantEnterDoor
	applymovement LOCALID_PLAYER, BattleFrontier_BattleArenaLobby_Movement_PlayerEnterDoor
	waitmovement 0
	closedoor 2, 2
	waitdooranim
	return

BattleFrontier_BattleArenaLobby_Movement_AttendantWalkToLeftDoor:
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	step_end

BattleFrontier_BattleArenaLobby_Movement_AttendantEnterDoor:
	walk_up
	set_invisible
	step_end

BattleFrontier_BattleArenaLobby_Movement_PlayerWalkToLeftDoor:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_in_place_faster_up
	step_end

BattleFrontier_BattleArenaLobby_Movement_PlayerEnterDoor:
	walk_up
	walk_up
	set_invisible
	step_end

BattleFrontier_BattleArenaLobby_EventScript_RulesBoard::
	msgbox BattleFrontier_BattleArenaLobby_Text_RulesBoard, MSGBOX_SIGN
	end

BattleFrontier_BattleArenaLobby_Text_RulesBoard:
	.string "Bring six different Pokémon and make\n"
	.string "sure no two hold the same item.\p"
	.string "The reels decide the rules! After each\n"
	.string "spin, choose four Pokémon for a Double\l"
	.string "Battle at Level 50.\p"
	.string "Win all five rounds to beat the house!\p"
	.string "Going for your third or sixth straight\n"
	.string "win at the Casino? Greta, the Arena\l"
	.string "Tycoon, will take the last spin!$"

BattleFrontier_BattleArenaLobby_EventScript_Regulations::
	msgbox BattleFrontier_BattleArenaLobby_Text_Regulations, MSGBOX_SIGN
	end

BattleFrontier_BattleArenaLobby_Text_Regulations:
	.string "Choose a regulation at the desk! You\n"
	.string "can enter with a limit of one or two\l"
	.string "restricted Pokémon, or with none at\l"
	.string "all.\p"
	.string "Mythical Pokémon count toward that\n"
	.string "limit. Our strictest regulation also\l"
	.string "bars sublegendary Pokémon, Ultra\l"
	.string "Beasts and Paradox Pokémon.$"

BattleFrontier_BattleArenaLobby_EventScript_Woman::
	msgbox BattleFrontier_BattleArenaLobby_Text_Woman, MSGBOX_NPC
	end

BattleFrontier_BattleArenaLobby_Text_Woman:
	.string "The reels traded away my best pair!\n"
	.string "I won with my opponent's instead.$"

BattleFrontier_BattleArenaLobby_EventScript_Man::
	msgbox BattleFrontier_BattleArenaLobby_Text_Man, MSGBOX_NPC
	end

BattleFrontier_BattleArenaLobby_Text_Man:
	.string "Just one spin in each round…\n"
	.string "Then three rules in the final!\p"
	.string "Greta's a genius!$"

BattleFrontier_BattleArenaLobby_EventScript_Camper::
	msgbox BattleFrontier_BattleArenaLobby_Text_Camper, MSGBOX_NPC
	end

BattleFrontier_BattleArenaLobby_Text_Camper:
	.string "I rolled endless sun, and so\n"
	.string "my Cherrim put on quite a show!$"

BattleFrontier_BattleArenaLobby_EventScript_Youngster::
	msgbox BattleFrontier_BattleArenaLobby_Text_Youngster, MSGBOX_NPC
	end

BattleFrontier_BattleArenaLobby_Text_Youngster:
	.string "I thought my team was too slow,\n"
	.string "but then I spun Trick Room!$"
