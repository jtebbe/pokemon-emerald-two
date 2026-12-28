BattleFrontier_BattlePalaceBattleRoom_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, BattleFrontier_BattlePalaceBattleRoom_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, BattleFrontier_BattlePalaceBattleRoom_OnFrame
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, BattleFrontier_BattlePalaceBattleRoom_OnWarp
	.byte 0

BattleFrontier_BattlePalaceBattleRoom_OnTransition:
	setflag FLAG_TEMP_HIDE_FOLLOWER
	setflag FLAG_TEMP_1
	setflag FLAG_TEMP_2
	call BattleFrontier_BattleDomeBattleRoom_EventScript_SetPlayerGfx
	specialvar VAR_TEMP_0, IsDraftHouseGauntletActive
	end

@ The real player anchors the camera. The stand-in walks onto the field.
BattleFrontier_BattlePalaceBattleRoom_OnWarp:
	map_script_2 VAR_TEMP_1, 0, BattleFrontier_BattlePalaceBattleRoom_SetUpRoomObjects
	.2byte 0

BattleFrontier_BattlePalaceBattleRoom_SetUpRoomObjects:
	setvar VAR_TEMP_1, 1
	hideobjectat LOCALID_PALACE_BATTLE_PLAYER, MAP_BATTLE_FRONTIER_BATTLE_PALACE_BATTLE_ROOM
	applymovement LOCALID_PLAYER, BattleFrontier_BattleDomeBattleRoom_Movement_SetInvisible
	end

BattleFrontier_BattlePalaceBattleRoom_OnFrame:
	map_script_2 VAR_TEMP_0, FALSE, BattleFrontier_BattlePalaceBattleRoom_ReturnToLobby
	map_script_2 VAR_TEMP_0, TRUE, BattleFrontier_BattlePalaceBattleRoom_EnterRoom
	.2byte 0

BattleFrontier_BattlePalaceBattleRoom_ReturnToLobby:
	warp MAP_BATTLE_FRONTIER_BATTLE_PALACE_LOBBY, 5, 7
	waitstate
	end

BattleFrontier_BattlePalaceBattleRoom_EnterRoom:
	lockall
	setvar VAR_TEMP_0, 2
	showobjectat LOCALID_PALACE_BATTLE_PLAYER, MAP_BATTLE_FRONTIER_BATTLE_PALACE_BATTLE_ROOM
	applymovement LOCALID_PALACE_BATTLE_PLAYER, BattleFrontier_BattlePalaceBattleRoom_Movement_PlayerEnterRoom
	waitmovement 0
	setobjectxyperm LOCALID_PALACE_BATTLE_PLAYER, 1, 5
	setobjectmovementtype LOCALID_PALACE_BATTLE_PLAYER, MOVEMENT_TYPE_FACE_RIGHT

BattleFrontier_BattlePalaceBattleRoom_NextOpponent:
	special PrepareDraftHouseOpponent
	playse SE_DOOR
	clearflag FLAG_TEMP_1
	addobject LOCALID_PALACE_BATTLE_OPPONENT
	applymovement LOCALID_PALACE_BATTLE_OPPONENT, BattleFrontier_BattlePalaceBattleRoom_Movement_OpponentEnter
	waitmovement LOCALID_PALACE_BATTLE_OPPONENT
	setobjectxyperm LOCALID_PALACE_BATTLE_OPPONENT, 13, 5
	setobjectmovementtype LOCALID_PALACE_BATTLE_OPPONENT, MOVEMENT_TYPE_FACE_LEFT
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_Entry, MSGBOX_DEFAULT
	frontier_speak FRONTIER_BEFORE_TEXT
	closemessage

BattleFrontier_BattlePalaceBattleRoom_PlayGame:
	special PrepareDraftHouseGame
	msgbox FrontierFacility_Text_ChooseFour, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	special ChoosePreparedFrontierParty
	waitstate
	goto_if_eq VAR_RESULT, FALSE, BattleFrontier_BattlePalaceBattleRoom_Finish
	fadescreen FADE_TO_BLACK
	special LaunchPreparedFrontierBattle
	waitstate
	frontier_getsymbols
	copyvar VAR_TEMP_3, VAR_RESULT
	specialvar VAR_RESULT, RecordDraftHouseGame
	switch VAR_RESULT
	case DRAFT_HOUSE_MATCH_LOST, BattleFrontier_BattlePalaceBattleRoom_Lost
	case DRAFT_HOUSE_GAME_ABORTED, BattleFrontier_BattlePalaceBattleRoom_Finish
	case DRAFT_HOUSE_GAME_REMATCH, BattleFrontier_BattlePalaceBattleRoom_Rematch
	copyvar VAR_TEMP_2, VAR_RESULT
	frontier_speak FRONTIER_PLAYER_WON_TEXT
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_MatchWon, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PALACE_BATTLE_OPPONENT, BattleFrontier_BattlePalaceBattleRoom_Movement_OpponentExit
	waitmovement LOCALID_PALACE_BATTLE_OPPONENT
	playse SE_EXIT
	setflag FLAG_TEMP_1
	removeobject LOCALID_PALACE_BATTLE_OPPONENT
	setobjectxyperm LOCALID_PALACE_BATTLE_OPPONENT, 13, 1
	setobjectmovementtype LOCALID_PALACE_BATTLE_OPPONENT, MOVEMENT_TYPE_FACE_DOWN
	goto_if_eq VAR_TEMP_2, DRAFT_HOUSE_BRACKET_WON, BattleFrontier_BattlePalaceBattleRoom_Won
	delay 45
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_Continue, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, BattleFrontier_BattlePalaceBattleRoom_Finish
	goto BattleFrontier_BattlePalaceBattleRoom_NextOpponent

BattleFrontier_BattlePalaceBattleRoom_Rematch:
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_Score, MSGBOX_DEFAULT
	closemessage
	special PrepareDraftHouseOpponent
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_Challenge, MSGBOX_DEFAULT
	closemessage
	goto BattleFrontier_BattlePalaceBattleRoom_PlayGame

BattleFrontier_BattlePalaceBattleRoom_Lost:
	frontier_speak FRONTIER_PLAYER_LOST_TEXT
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_Lost, MSGBOX_DEFAULT
	goto BattleFrontier_BattlePalaceBattleRoom_Finish

BattleFrontier_BattlePalaceBattleRoom_Won:
	buffernumberstring STR_VAR_1, VAR_DRAFT_HOUSE_CLEAR_STREAK
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_Won, MSGBOX_DEFAULT
	frontier_getsymbols
	goto_if_eq VAR_RESULT, VAR_TEMP_3, BattleFrontier_BattlePalaceBattleRoom_Finish
	playfanfare MUS_OBTAIN_SYMBOL
	goto_if_eq VAR_RESULT, 2, BattleFrontier_BattlePalaceBattleRoom_Gold
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_Silver, MSGBOX_DEFAULT
	waitfanfare
	goto BattleFrontier_BattlePalaceBattleRoom_Finish

BattleFrontier_BattlePalaceBattleRoom_Gold:
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_Gold, MSGBOX_DEFAULT
	waitfanfare

BattleFrontier_BattlePalaceBattleRoom_Finish:
	closemessage
	special FinishDraftHouseGauntlet
	end

BattleFrontier_BattlePalaceBattleRoom_Movement_PlayerEnterRoom:
	set_visible
	walk_up
	walk_up
	walk_up
	walk_up
BattleFrontier_BattlePalaceBattleRoom_Movement_FaceRight:
	face_right
	step_end

BattleFrontier_BattlePalaceBattleRoom_Movement_OpponentEnter:
	walk_down
	walk_down
	walk_down
	walk_down
	face_left
	step_end

BattleFrontier_BattlePalaceBattleRoom_Movement_OpponentExit:
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

BattleFrontier_BattlePalaceBattleRoom_Text_Entry:
	.string "{STR_VAR_2}\n"
	.string "Your opponent is {STR_VAR_1}.$"

BattleFrontier_BattlePalaceBattleRoom_Text_Challenge:
	.string "Trainers, take your places.\n"
	.string "Let the battle begin.$"

BattleFrontier_BattlePalaceBattleRoom_Text_Score:
	.string "The score so far…\n"
	.string "You {STR_VAR_1}, your opponent\l"
	.string "{STR_VAR_2}.$"

BattleFrontier_BattlePalaceBattleRoom_Text_MatchWon:
	.string "The match is yours, {STR_VAR_1} to\n"
	.string "{STR_VAR_2}.$"

BattleFrontier_BattlePalaceBattleRoom_Text_Lost:
	.string "You lost the match, {STR_VAR_1} to\n"
	.string "{STR_VAR_2}.\l"
	.string "Your challenge ends here.$"

BattleFrontier_BattlePalaceBattleRoom_Text_Won:
	.string "The Palace title is yours.\n"
	.string "Congratulations, {PLAYER}!\p"
	.string "Titles in a row: {STR_VAR_1}\n"
	.string "You earned 9 Battle Points.$"

BattleFrontier_BattlePalaceBattleRoom_Text_Continue:
	.string "Will you face your next opponent?$"

BattleFrontier_BattlePalaceBattleRoom_Text_Silver:
	.string "You earned the Silver Spirits Symbol!$"

BattleFrontier_BattlePalaceBattleRoom_Text_Gold:
	.string "You earned the Gold Spirits Symbol!$"
