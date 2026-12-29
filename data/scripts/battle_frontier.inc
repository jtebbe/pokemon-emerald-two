BattleFrontier_ShowCaughtBannedSpecies::
	goto_if_eq VAR_0x8005, 0, BattleFrontier_ShowCaughtBannedSpeciesEnd
	msgbox BattleFrontier_DoYouWantToSeeTheListOfCaughtBannedSpecies, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, BattleFrontier_ShowCaughtBannedSpeciesEnd
	callnative ShowBattleFrontierCaughtBannedSpecies
	waitstate
BattleFrontier_ShowCaughtBannedSpeciesEnd:
	return


BattleFrontier_DoYouWantToSeeTheListOfCaughtBannedSpecies:
	.string "Do you want to see the list of\n"
	.string "Pokémon species you can't bring?$"

FrontierFacility_Text_ChooseFour::
	.string "Choose four Pokémon in battle order.\n"
	.string "Press Start to battle.$"

@ Only reached between opponents, never between games in a series.
BattleFrontier_Intermission::
	goto_if_eq VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_ARENA, BattleFrontier_CasinoIntermission
	message BattleFrontier_BattlePalaceBattleRoom_Text_Continue
	goto BattleFrontier_IntermissionMenu

BattleFrontier_CasinoIntermission:
	message BattleFrontier_BattleArenaBattleRoom_Text_Continue

BattleFrontier_IntermissionMenu:
	waitmessage
	multichoice 16, 6, MULTI_FRONTIER_INTERMISSION, FALSE
	goto_if_eq VAR_RESULT, 1, BattleFrontier_ConfirmRest
	goto_if_eq VAR_RESULT, 2, BattleFrontier_ConfirmRetirement
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, BattleFrontier_Intermission
	closemessage
	setvar VAR_RESULT, YES
	return

BattleFrontier_ConfirmRetirement:
	msgbox BattleFrontier_Text_EndRun, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, BattleFrontier_Intermission
	closemessage
	setvar VAR_RESULT, NO
	return

BattleFrontier_ConfirmRest:
	msgbox BattleFrontier_Text_SaveAndQuit, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, BattleFrontier_Intermission
	message BattleFrontier_Text_SavingRest
	waitmessage
	specialvar VAR_RESULT, SaveFrontierRest
	goto_if_eq VAR_RESULT, FALSE, BattleFrontier_RestFailed
	playse SE_SAVE
	waitse
	fadescreen FADE_TO_BLACK
	frontier_reset
	end

BattleFrontier_RestFailed:
	msgbox BattleFrontier_Text_CouldNotSave, MSGBOX_DEFAULT
	goto BattleFrontier_Intermission

BattleFrontier_CheckIntermission::
	specialvar VAR_TEMP_CHALLENGE_STATUS, GetFrontierRestStatus
	end

BattleFrontier_IntermissionOnFrame::
	map_script_2 VAR_TEMP_CHALLENGE_STATUS, CHALLENGE_STATUS_PAUSED, BattleFrontier_ResumeRest
	map_script_2 VAR_TEMP_CHALLENGE_STATUS, CHALLENGE_STATUS_SAVING, BattleFrontier_InterruptedRun
	.2byte 0

BattleFrontier_ResumeRest:
	lockall
	setvar VAR_TEMP_CHALLENGE_STATUS, 0
	msgbox BattleFrontier_Text_ResumeRest, MSGBOX_DEFAULT
	message BattleFrontier_Text_SavingRest
	waitmessage
	specialvar VAR_RESULT, ResumeFrontierRest
	goto_if_eq VAR_RESULT, FALSE, BattleFrontier_ResumeFailed
	playse SE_SAVE
	waitse
	closemessage
	goto_if_eq VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_ARENA, BattleFrontier_ResumeCasino
	warp MAP_BATTLE_FRONTIER_BATTLE_PALACE_BATTLE_ROOM, 7, 4
	waitstate
	end

BattleFrontier_ResumeCasino:
	warp MAP_BATTLE_FRONTIER_BATTLE_ARENA_BATTLE_ROOM, 7, 5
	waitstate
	end

BattleFrontier_ResumeFailed:
	msgbox BattleFrontier_Text_ResumeFailed, MSGBOX_DEFAULT
	fadescreen FADE_TO_BLACK
	frontier_reset
	end

BattleFrontier_InterruptedRun:
	lockall
	setvar VAR_TEMP_CHALLENGE_STATUS, 0
	msgbox BattleFrontier_Text_InterruptedRun, MSGBOX_DEFAULT
	releaseall
	end

BattleFrontier_Text_EndRun:
	.string "Retire from the challenge?\n"
	.string "Your winning streak will end.$"

BattleFrontier_Text_SaveAndQuit:
	.string "Save and quit for now?\p"
	.string "Choose Continue on the title screen\n"
	.string "to face your next opponent.$"

BattleFrontier_Text_SavingRest:
	.string "Saving…\n"
	.string "Don't turn off the power.$"

BattleFrontier_Text_CouldNotSave:
	.string "We couldn't save your progress.\n"
	.string "Your challenge is still underway.$"

BattleFrontier_Text_ResumeRest:
	.string "Welcome back! Your next opponent\n"
	.string "is waiting for you.\p"
	.string "We'll save before you return.\n"
	.string "If you quit without saving again,\l"
	.string "your winning streak will end.$"

BattleFrontier_Text_ResumeFailed:
	.string "We couldn't resume your challenge.\n"
	.string "Please try again from the title screen.$"

BattleFrontier_Text_InterruptedRun:
	.string "You left without saving, so your\n"
	.string "challenge and winning streak ended.$"
