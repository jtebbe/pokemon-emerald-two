DraftHouseRoom_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, DraftHouseRoom_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, DraftHouseRoom_OnFrame
	.byte 0

DraftHouseRoom_OnTransition:
	setflag FLAG_TEMP_1
	specialvar VAR_TEMP_0, IsDraftHouseGauntletActive
	end

DraftHouseRoom_OnFrame:
	map_script_2 VAR_TEMP_0, TRUE, DraftHouseRoom_BeginBracket
	.2byte 0

DraftHouseRoom_BeginBracket:
	lockall
	setvar VAR_TEMP_0, FALSE
	applymovement LOCALID_PLAYER, DraftHouseRoom_Movement_PlayerEnters
	waitmovement LOCALID_PLAYER

DraftHouseRoom_NextOpponent:
	special PrepareDraftHouseOpponent
	playse SE_DOOR
	clearflag FLAG_TEMP_1
	addobject LOCALID_DRAFT_HOUSE_OPPONENT
	applymovement LOCALID_DRAFT_HOUSE_OPPONENT, DraftHouseRoom_Movement_OpponentEnters
	waitmovement LOCALID_DRAFT_HOUSE_OPPONENT
	setobjectxyperm LOCALID_DRAFT_HOUSE_OPPONENT, 10, 5
	setobjectmovementtype LOCALID_DRAFT_HOUSE_OPPONENT, MOVEMENT_TYPE_FACE_LEFT
	msgbox DraftHouseRoom_Text_Entry, MSGBOX_DEFAULT
	closemessage

DraftHouseRoom_PlayGame:
	fadescreen FADE_TO_BLACK
	special StartDraftHouseGame
	specialvar VAR_RESULT, RecordDraftHouseGame
	switch VAR_RESULT
	case DRAFT_HOUSE_MATCH_LOST, DraftHouseRoom_Lost
	case DRAFT_HOUSE_GAME_ABORTED, DraftHouseRoom_Finish
	case DRAFT_HOUSE_GAME_REMATCH, DraftHouseRoom_Rematch
	copyvar VAR_TEMP_1, VAR_RESULT
	msgbox DraftHouseRoom_Text_MatchWon, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_DRAFT_HOUSE_OPPONENT, DraftHouseRoom_Movement_OpponentLeaves
	waitmovement LOCALID_DRAFT_HOUSE_OPPONENT
	playse SE_EXIT
	removeobject LOCALID_DRAFT_HOUSE_OPPONENT
	setobjectxyperm LOCALID_DRAFT_HOUSE_OPPONENT, 12, 8
	setobjectmovementtype LOCALID_DRAFT_HOUSE_OPPONENT, MOVEMENT_TYPE_FACE_UP
	goto_if_eq VAR_TEMP_1, DRAFT_HOUSE_BRACKET_WON, DraftHouseRoom_Won
	delay 45
	goto DraftHouseRoom_NextOpponent

DraftHouseRoom_Rematch:
	msgbox DraftHouseRoom_Text_Score, MSGBOX_DEFAULT
	closemessage
	special PrepareDraftHouseOpponent
	msgbox DraftHouseRoom_Text_Challenge, MSGBOX_DEFAULT
	closemessage
	goto DraftHouseRoom_PlayGame

DraftHouseRoom_Lost:
	msgbox DraftHouseRoom_Text_Lost, MSGBOX_DEFAULT
	goto DraftHouseRoom_Finish

DraftHouseRoom_Won:
	msgbox DraftHouseRoom_Text_Won, MSGBOX_DEFAULT

DraftHouseRoom_Finish:
	closemessage
	special FinishDraftHouseGauntlet
	end

DraftHouseRoom_Movement_PlayerEnters:
	walk_up
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	step_end

DraftHouseRoom_Movement_OpponentEnters:
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	face_left
	step_end

DraftHouseRoom_Movement_OpponentLeaves:
	walk_right
	walk_right
	walk_down
	walk_down
	walk_down
	step_end

DraftHouseRoom_Text_Entry:
	.string "{STR_VAR_2} against {STR_VAR_1}.\n"
	.string "First to win two games advances!\p"

DraftHouseRoom_Text_Challenge:
	.string "{STR_VAR_1}: Let's battle!$"

DraftHouseRoom_Text_Score:
	.string "Series score:\n"
	.string "You {STR_VAR_1}, opponent {STR_VAR_2}.$"

DraftHouseRoom_Text_MatchWon:
	.string "You won the match, {STR_VAR_1}-{STR_VAR_2}!$"

DraftHouseRoom_Text_Lost:
	.string "You lost the match, {STR_VAR_1}-{STR_VAR_2}.\n"
	.string "Your run is over.$"

DraftHouseRoom_Text_Won:
	.string "You won the Draft House bracket!$"
