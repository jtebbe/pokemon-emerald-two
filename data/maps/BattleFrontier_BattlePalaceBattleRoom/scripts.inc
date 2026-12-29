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
	goto_if_ne VAR_TEMP_5, FRONTIER_BRAIN_NOT_READY, BattleFrontier_BattlePalaceBattleRoom_MeetSpenser
	frontier_speak FRONTIER_BEFORE_TEXT
	goto BattleFrontier_BattlePalaceBattleRoom_BeginMatch

BattleFrontier_BattlePalaceBattleRoom_MeetSpenser:
	@ A Silver rematch must not mark the Gold introduction as heard.
	goto_if_ge VAR_TEMP_5, FRONTIER_BRAIN_STREAK, BattleFrontier_BattlePalaceBattleRoom_SpenserChallenge
	frontier_get FRONTIER_DATA_HEARD_BRAIN_SPEECH
	goto_if_ne VAR_RESULT, FALSE, BattleFrontier_BattlePalaceBattleRoom_SpenserChallenge
	goto_if_eq VAR_TEMP_5, FRONTIER_BRAIN_GOLD, BattleFrontier_BattlePalaceBattleRoom_SpenserGoldIntro
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_SpenserIntro, MSGBOX_DEFAULT
	goto BattleFrontier_BattlePalaceBattleRoom_SpenserHeard

BattleFrontier_BattlePalaceBattleRoom_SpenserGoldIntro:
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_SpenserGoldIntro, MSGBOX_DEFAULT

BattleFrontier_BattlePalaceBattleRoom_SpenserHeard:
	frontier_set FRONTIER_DATA_HEARD_BRAIN_SPEECH

BattleFrontier_BattlePalaceBattleRoom_SpenserChallenge:
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_SpenserChallenge, MSGBOX_DEFAULT

BattleFrontier_BattlePalaceBattleRoom_BeginMatch:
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
	specialvar VAR_RESULT, RecordDraftHouseGame
	switch VAR_RESULT
	case DRAFT_HOUSE_MATCH_LOST, BattleFrontier_BattlePalaceBattleRoom_Lost
	case DRAFT_HOUSE_GAME_ABORTED, BattleFrontier_BattlePalaceBattleRoom_Finish
	case DRAFT_HOUSE_GAME_REMATCH, BattleFrontier_BattlePalaceBattleRoom_Rematch
	copyvar VAR_TEMP_2, VAR_RESULT
	goto_if_ne VAR_TEMP_5, FRONTIER_BRAIN_NOT_READY, BattleFrontier_BattlePalaceBattleRoom_DefeatedSpenser
	frontier_speak FRONTIER_PLAYER_WON_TEXT
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_MatchWon, MSGBOX_DEFAULT
	goto_if_ne VAR_TEMP_2, DRAFT_HOUSE_BRACKET_WON, BattleFrontier_BattlePalaceBattleRoom_OpponentExit
	special FinishPreparedFrontierClear
	goto BattleFrontier_BattlePalaceBattleRoom_OpponentExit

BattleFrontier_BattlePalaceBattleRoom_DefeatedSpenser:
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_MatchWon, MSGBOX_DEFAULT
	goto_if_eq VAR_TEMP_5, FRONTIER_BRAIN_SILVER, BattleFrontier_BattlePalaceBattleRoom_SpenserSilver
	goto_if_eq VAR_TEMP_5, FRONTIER_BRAIN_GOLD, BattleFrontier_BattlePalaceBattleRoom_SpenserGold
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_SpenserRematch, MSGBOX_DEFAULT
	goto BattleFrontier_BattlePalaceBattleRoom_SpenserFarewell

BattleFrontier_BattlePalaceBattleRoom_SpenserSilver:
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_SpenserDefeated, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_SYMBOL
	message BattleFrontier_BattlePalaceBattleRoom_Text_Silver
	goto BattleFrontier_BattlePalaceBattleRoom_ReceiveSymbol

BattleFrontier_BattlePalaceBattleRoom_SpenserGold:
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_SpenserDefeatedGold, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_SYMBOL
	message BattleFrontier_BattlePalaceBattleRoom_Text_Gold

BattleFrontier_BattlePalaceBattleRoom_ReceiveSymbol:
	waitmessage
	waitfanfare

BattleFrontier_BattlePalaceBattleRoom_SpenserFarewell:
	special FinishPreparedFrontierClear
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_SpenserFarewell, MSGBOX_DEFAULT

BattleFrontier_BattlePalaceBattleRoom_OpponentExit:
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
	call BattleFrontier_Intermission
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
	goto_if_ne VAR_TEMP_5, FRONTIER_BRAIN_NOT_READY, BattleFrontier_BattlePalaceBattleRoom_SpenserWon
	frontier_speak FRONTIER_PLAYER_LOST_TEXT
	goto BattleFrontier_BattlePalaceBattleRoom_AnnounceLoss

BattleFrontier_BattlePalaceBattleRoom_SpenserWon:
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_SpenserWon, MSGBOX_DEFAULT

BattleFrontier_BattlePalaceBattleRoom_AnnounceLoss:
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_Lost, MSGBOX_DEFAULT
	goto BattleFrontier_BattlePalaceBattleRoom_Finish

BattleFrontier_BattlePalaceBattleRoom_Won:
	buffernumberstring STR_VAR_1, VAR_DRAFT_HOUSE_CLEAR_STREAK
	msgbox BattleFrontier_BattlePalaceBattleRoom_Text_Won, MSGBOX_DEFAULT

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
	.string "You {STR_VAR_1}, your opponent {STR_VAR_2}.$"

BattleFrontier_BattlePalaceBattleRoom_Text_MatchWon:
	.string "The match is yours, {STR_VAR_1} to {STR_VAR_2}.$"

BattleFrontier_BattlePalaceBattleRoom_Text_Lost:
	.string "You lost the match, {STR_VAR_1} to {STR_VAR_2}.\n"
	.string "Your challenge ends here.$"

BattleFrontier_BattlePalaceBattleRoom_Text_Won:
	.string "The Palace title is yours.\n"
	.string "Congratulations, {PLAYER}!\p"
	.string "Titles in a row: {STR_VAR_1}\n"
	.string "You earned 9 Battle Points.$"

BattleFrontier_BattlePalaceBattleRoom_Text_Continue::
	.string "Will you face your next opponent?$"

BattleFrontier_BattlePalaceBattleRoom_Text_SpenserIntro:
	.string "Spenser: Hohoho… So it is you.\p"
	.string "I am Spenser, the Palace Maven.\n"
	.string "Some call me the king of the draft.\p"
	.string "Would you like to know my secret?\p"
	.string "With every pick, I ask myself…\n"
	.string "Which of these Pokémon would my\l"
	.string "last choice wish to stand beside?$"

BattleFrontier_BattlePalaceBattleRoom_Text_SpenserGoldIntro:
	.string "Spenser: Ah, {PLAYER}. Did you notice?\p"
	.string "Twice I reached for a Pokémon,\n"
	.string "and twice you chose it before me.\p"
	.string "Hohoho! It has been many years\n"
	.string "since I so enjoyed a draft.$"

BattleFrontier_BattlePalaceBattleRoom_Text_SpenserChallenge:
	.string "Spenser: Our choices are made.\n"
	.string "Now let us hear what the Pokémon\l"
	.string "themselves have to say.$"

BattleFrontier_BattlePalaceBattleRoom_Text_SpenserDefeated:
	.string "Spenser: Well, well… I see it now.\p"
	.string "Six strangers sat down beside you.\n"
	.string "They leave here as friends.\p"
	.string "That is the spirit I hoped to see.\n"
	.string "May I see your Frontier Pass?$"

BattleFrontier_BattlePalaceBattleRoom_Text_SpenserDefeatedGold:
	.string "Spenser: Hohoho! Splendid!\p"
	.string "I thought I knew your plan with\n"
	.string "the very first pick. How wrong I was!\p"
	.string "This old king yields his crown.\n"
	.string "Your Frontier Pass, if you please.$"

BattleFrontier_BattlePalaceBattleRoom_Text_Silver:
	.string "{PLAYER} received the Spirits Symbol!$"

BattleFrontier_BattlePalaceBattleRoom_Text_Gold:
	.string "The Spirits Symbol on the Frontier\n"
	.string "Pass took on a golden shine!$"

BattleFrontier_BattlePalaceBattleRoom_Text_SpenserRematch:
	.string "Spenser: Even now you surprise me.\n"
	.string "What a fine team you have raised\l"
	.string "in so short a time!$"

BattleFrontier_BattlePalaceBattleRoom_Text_SpenserFarewell:
	.string "Spenser: Come sit across from me\n"
	.string "again, {PLAYER}.\p"
	.string "I wonder which six friends will\n"
	.string "choose you next time…$"

BattleFrontier_BattlePalaceBattleRoom_Text_SpenserWon:
	.string "Spenser: Hohoho… Do not be downcast.\p"
	.string "When next you sit at the table,\n"
	.string "think back on this match.$"
