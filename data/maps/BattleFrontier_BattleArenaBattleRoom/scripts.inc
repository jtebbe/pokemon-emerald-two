BattleFrontier_BattleArenaBattleRoom_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, BattleFrontier_BattleArenaBattleRoom_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, BattleFrontier_BattleArenaBattleRoom_OnFrame
	map_script MAP_SCRIPT_ON_WARP_INTO_MAP_TABLE, BattleFrontier_BattleArenaBattleRoom_OnWarp
	map_script MAP_SCRIPT_ON_RESUME, BattleFrontier_BattleArenaBattleRoom_OnResume
	.byte 0

BattleFrontier_BattleArenaBattleRoom_OnResume:
	special OffsetCameraForBattle
	end

BattleFrontier_BattleArenaBattleRoom_OnTransition:
	setflag FLAG_TEMP_HIDE_FOLLOWER
	setflag FLAG_TEMP_1
	call BattleFrontier_BattleDomeBattleRoom_EventScript_SetPlayerGfx
	specialvar VAR_TEMP_0, IsGrandCasinoActive
	end

@ The real player anchors the camera. The stand-in walks onto the field.
BattleFrontier_BattleArenaBattleRoom_OnWarp:
	map_script_2 VAR_TEMP_1, 0, BattleFrontier_BattleArenaBattleRoom_SetUpRoomObjects
	.2byte 0

BattleFrontier_BattleArenaBattleRoom_SetUpRoomObjects:
	setvar VAR_TEMP_1, 1
	hideobjectat LOCALID_ARENA_BATTLE_PLAYER, MAP_BATTLE_FRONTIER_BATTLE_ARENA_BATTLE_ROOM
	applymovement LOCALID_PLAYER, BattleFrontier_BattleDomeBattleRoom_Movement_SetInvisible
	end

BattleFrontier_BattleArenaBattleRoom_OnFrame:
	map_script_2 VAR_TEMP_0, FALSE, BattleFrontier_BattleArenaBattleRoom_ReturnToLobby
	map_script_2 VAR_TEMP_0, TRUE, BattleFrontier_BattleArenaBattleRoom_EnterRoom
	.2byte 0

BattleFrontier_BattleArenaBattleRoom_ReturnToLobby:
	warp MAP_BATTLE_FRONTIER_BATTLE_ARENA_LOBBY, 7, 8
	waitstate
	end

BattleFrontier_BattleArenaBattleRoom_EnterRoom:
	lockall
	setvar VAR_TEMP_0, 2
	showobjectat LOCALID_ARENA_BATTLE_PLAYER, MAP_BATTLE_FRONTIER_BATTLE_ARENA_BATTLE_ROOM
	applymovement LOCALID_ARENA_BATTLE_PLAYER, BattleFrontier_BattleArenaBattleRoom_Movement_PlayerEnter
	waitmovement 0

BattleFrontier_BattleArenaBattleRoom_NextRound:
	specialvar VAR_RESULT, PrepareGrandCasinoRound
	goto_if_eq VAR_RESULT, FALSE, BattleFrontier_BattleArenaBattleRoom_Finish
	playse SE_DOOR
	clearflag FLAG_TEMP_1
	addobject LOCALID_ARENA_BATTLE_OPPONENT
	applymovement LOCALID_ARENA_BATTLE_OPPONENT, BattleFrontier_BattleArenaBattleRoom_Movement_OpponentEnter
	waitmovement 0
	applymovement LOCALID_ARENA_BATTLE_ANNOUNCER, BattleFrontier_BattleArenaBattleRoom_Movement_JumpInPlaceDown
	playse SE_M_BELLY_DRUM
	waitse
	waitmovement 0
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_Round, MSGBOX_DEFAULT
	goto_if_ne VAR_TEMP_5, FRONTIER_BRAIN_NOT_READY, BattleFrontier_BattleArenaBattleRoom_MeetGreta
	frontier_speak FRONTIER_BEFORE_TEXT
	goto BattleFrontier_BattleArenaBattleRoom_StartSpin

BattleFrontier_BattleArenaBattleRoom_MeetGreta:
	@ A Silver rematch must not mark the Gold introduction as heard.
	goto_if_ge VAR_TEMP_5, FRONTIER_BRAIN_STREAK, BattleFrontier_BattleArenaBattleRoom_GretaChallenge
	frontier_get FRONTIER_DATA_HEARD_BRAIN_SPEECH
	goto_if_ne VAR_RESULT, FALSE, BattleFrontier_BattleArenaBattleRoom_GretaChallenge
	goto_if_eq VAR_TEMP_5, FRONTIER_BRAIN_GOLD, BattleFrontier_BattleArenaBattleRoom_GretaGoldIntro
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_GretaIntro, MSGBOX_DEFAULT
	goto BattleFrontier_BattleArenaBattleRoom_GretaHeard

BattleFrontier_BattleArenaBattleRoom_GretaGoldIntro:
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_GretaGoldIntro, MSGBOX_DEFAULT

BattleFrontier_BattleArenaBattleRoom_GretaHeard:
	frontier_set FRONTIER_DATA_HEARD_BRAIN_SPEECH

BattleFrontier_BattleArenaBattleRoom_GretaChallenge:
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_GretaChallenge, MSGBOX_DEFAULT

BattleFrontier_BattleArenaBattleRoom_StartSpin:
	closemessage
	applymovement LOCALID_ARENA_BATTLE_PLAYER, BattleFrontier_BattleArenaBattleRoom_Movement_PlayerStepForwardLong
	applymovement LOCALID_ARENA_BATTLE_OPPONENT, BattleFrontier_BattleArenaBattleRoom_Movement_OpponentStepForwardLong
	waitmovement 0
	setobjectxyperm LOCALID_ARENA_BATTLE_PLAYER, 6, 6
	setobjectxyperm LOCALID_ARENA_BATTLE_OPPONENT, 9, 6
	fadescreen FADE_TO_BLACK
	special SpinGrandCasinoReels
	waitstate
	specialvar VAR_RESULT, BufferGrandCasinoRules
	goto_if_eq VAR_RESULT, TRUE, BattleFrontier_BattleArenaBattleRoom_FinalRules
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_OneRule, MSGBOX_DEFAULT
	goto BattleFrontier_BattleArenaBattleRoom_Battle

BattleFrontier_BattleArenaBattleRoom_FinalRules:
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_ThreeRules, MSGBOX_DEFAULT

BattleFrontier_BattleArenaBattleRoom_Battle:
	closemessage
	special PrepareGrandCasinoGame
	msgbox FrontierFacility_Text_ChooseFour, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	special ChoosePreparedFrontierParty
	waitstate
	goto_if_eq VAR_RESULT, FALSE, BattleFrontier_BattleArenaBattleRoom_Finish
	fadescreen FADE_TO_BLACK
	special LaunchPreparedFrontierBattle
	waitstate
	specialvar VAR_RESULT, RecordGrandCasinoGame
	switch VAR_RESULT
	case CASINO_ROUND_STOP, BattleFrontier_BattleArenaBattleRoom_Finish
	case CASINO_ROUND_LOST, BattleFrontier_BattleArenaBattleRoom_Lost
	copyvar VAR_TEMP_2, VAR_RESULT
	goto_if_ne VAR_TEMP_5, FRONTIER_BRAIN_NOT_READY, BattleFrontier_BattleArenaBattleRoom_DefeatedGreta
	frontier_speak FRONTIER_PLAYER_WON_TEXT
	closemessage
	goto_if_eq VAR_TEMP_2, CASINO_ROUND_CLEAR, BattleFrontier_BattleArenaBattleRoom_Cleared
	call BattleFrontier_BattleArenaBattleRoom_Cheer
	applymovement LOCALID_ARENA_BATTLE_PLAYER, BattleFrontier_BattleArenaBattleRoom_Movement_PlayerWalkBackToLine
	applymovement LOCALID_ARENA_BATTLE_OPPONENT, BattleFrontier_BattleArenaBattleRoom_Movement_OpponentExit
	waitmovement 0
	playse SE_EXIT
	setflag FLAG_TEMP_1
	removeobject LOCALID_ARENA_BATTLE_OPPONENT
	setobjectxyperm LOCALID_ARENA_BATTLE_OPPONENT, 15, 6
	setobjectxyperm LOCALID_ARENA_BATTLE_PLAYER, 4, 6
	delay 45
	call BattleFrontier_Intermission
	goto_if_ne VAR_RESULT, YES, BattleFrontier_BattleArenaBattleRoom_Finish
	goto BattleFrontier_BattleArenaBattleRoom_NextRound

BattleFrontier_BattleArenaBattleRoom_Lost:
	goto_if_ne VAR_TEMP_5, FRONTIER_BRAIN_NOT_READY, BattleFrontier_BattleArenaBattleRoom_GretaWon
	frontier_speak FRONTIER_PLAYER_LOST_TEXT
	goto BattleFrontier_BattleArenaBattleRoom_AnnounceLoss

BattleFrontier_BattleArenaBattleRoom_GretaWon:
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_GretaWon, MSGBOX_DEFAULT

BattleFrontier_BattleArenaBattleRoom_AnnounceLoss:
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_Lost, MSGBOX_DEFAULT
	goto BattleFrontier_BattleArenaBattleRoom_Finish

BattleFrontier_BattleArenaBattleRoom_DefeatedGreta:
	goto_if_eq VAR_TEMP_5, FRONTIER_BRAIN_SILVER, BattleFrontier_BattleArenaBattleRoom_GretaSilver
	goto_if_eq VAR_TEMP_5, FRONTIER_BRAIN_GOLD, BattleFrontier_BattleArenaBattleRoom_GretaGold
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_GretaRematch, MSGBOX_DEFAULT
	goto BattleFrontier_BattleArenaBattleRoom_GretaFarewell

BattleFrontier_BattleArenaBattleRoom_GretaSilver:
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_GretaDefeated, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_SYMBOL
	message BattleFrontier_BattleArenaBattleRoom_Text_Silver
	goto BattleFrontier_BattleArenaBattleRoom_ReceiveSymbol

BattleFrontier_BattleArenaBattleRoom_GretaGold:
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_GretaDefeatedGold, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_SYMBOL
	message BattleFrontier_BattleArenaBattleRoom_Text_Gold

BattleFrontier_BattleArenaBattleRoom_ReceiveSymbol:
	waitmessage
	waitfanfare

BattleFrontier_BattleArenaBattleRoom_GretaFarewell:
	special FinishPreparedFrontierClear
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_GretaFarewell, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ARENA_BATTLE_OPPONENT, BattleFrontier_BattleArenaBattleRoom_Movement_OpponentExit
	waitmovement LOCALID_ARENA_BATTLE_OPPONENT
	playse SE_EXIT
	removeobject LOCALID_ARENA_BATTLE_OPPONENT
	goto BattleFrontier_BattleArenaBattleRoom_AnnounceClear

BattleFrontier_BattleArenaBattleRoom_Cleared:
	special FinishPreparedFrontierClear

BattleFrontier_BattleArenaBattleRoom_AnnounceClear:
	call BattleFrontier_BattleArenaBattleRoom_Cheer
	buffernumberstring STR_VAR_1, VAR_GRAND_CASINO_CLEAR_STREAK
	msgbox BattleFrontier_BattleArenaBattleRoom_Text_Cleared, MSGBOX_DEFAULT

BattleFrontier_BattleArenaBattleRoom_Finish:
	closemessage
	special FinishGrandCasino
	end

BattleFrontier_BattleArenaBattleRoom_Cheer:
	applymovement LOCALID_ARENA_BATTLE_ANNOUNCER, BattleFrontier_BattleArenaBattleRoom_Movement_JumpInPlaceDown
	applymovement LOCALID_ARENA_BATTLE_BLACK_BELT_1, BattleFrontier_BattleArenaBattleRoom_Movement_JumpInPlaceDown
	applymovement LOCALID_ARENA_BATTLE_BLACK_BELT_2, BattleFrontier_BattleArenaBattleRoom_Movement_JumpInPlaceDown
	applymovement LOCALID_ARENA_BATTLE_BLACK_BELT_3, BattleFrontier_BattleArenaBattleRoom_Movement_JumpInPlaceUp
	applymovement LOCALID_ARENA_BATTLE_BLACK_BELT_4, BattleFrontier_BattleArenaBattleRoom_Movement_JumpInPlaceUp
	playse SE_M_BELLY_DRUM
	waitse
	waitmovement 0
	return

BattleFrontier_BattleArenaBattleRoom_Movement_PlayerEnter:
	walk_right
	walk_right
BattleFrontier_BattleArenaBattleRoom_Movement_PlayerStepForwardLong:
	walk_right
BattleFrontier_BattleArenaBattleRoom_Movement_PlayerStepForward:
	walk_right
	step_end

BattleFrontier_BattleArenaBattleRoom_Movement_PlayerWalkBackToLine:
	walk_left
	walk_left
	walk_in_place_faster_right
	step_end

BattleFrontier_BattleArenaBattleRoom_Movement_OpponentEnter:
	walk_left
	walk_left
BattleFrontier_BattleArenaBattleRoom_Movement_OpponentStepForwardLong:
	walk_left
BattleFrontier_BattleArenaBattleRoom_Movement_OpponentStepForward:
	walk_left
	step_end

BattleFrontier_BattleArenaBattleRoom_Movement_OpponentExit:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

BattleFrontier_BattleArenaBattleRoom_Movement_JumpInPlaceDown:
	disable_jump_landing_ground_effect
	jump_in_place_down
	step_end

BattleFrontier_BattleArenaBattleRoom_Movement_JumpInPlaceUp:
	disable_jump_landing_ground_effect
	jump_in_place_up
	step_end

BattleFrontier_BattleArenaBattleRoom_Text_Round:
	.string "Round {STR_VAR_2} of {STR_VAR_3}!\n"
	.string "Your opponent is {STR_VAR_1}!$"

BattleFrontier_BattleArenaBattleRoom_Text_OneRule:
	.string "Here's the twist for this round…\n"
	.string "{STR_VAR_1}!$"

BattleFrontier_BattleArenaBattleRoom_Text_ThreeRules:
	.string "The final round has three rules!\p"
	.string "{STR_VAR_1},\n"
	.string "{STR_VAR_2},\l"
	.string "and {STR_VAR_3}!$"

BattleFrontier_BattleArenaBattleRoom_Text_Lost:
	.string "The house takes this one!\n"
	.string "Better luck next time!$"

BattleFrontier_BattleArenaBattleRoom_Text_Cleared:
	.string "A clean sweep! You've won all five\n"
	.string "rounds at the Battle Casino!\p"
	.string "Winning streak: {STR_VAR_1}\n"
	.string "You've earned 6 Battle Points!$"

BattleFrontier_BattleArenaBattleRoom_Text_Continue::
	.string "Ready to try your luck again?$"

BattleFrontier_BattleArenaBattleRoom_Text_GretaIntro:
	.string "Greta: Hey! Over here!\n"
	.string "I'm Greta, the Arena Tycoon!\p"
	.string "I came in for one little spin.\n"
	.string "That was three days ago!\p"
	.string "I even bet the announcer you'd make\n"
	.string "it this far. Pay up, big guy!$"

BattleFrontier_BattleArenaBattleRoom_Text_GretaGoldIntro:
	.string "Greta: There you are, {PLAYER}!\p"
	.string "Every time I close my eyes, I see\n"
	.string "that last battle playing out again.\p"
	.string "I know I said I was done betting…\n"
	.string "But how about double or nothing?!$"

BattleFrontier_BattleArenaBattleRoom_Text_GretaChallenge:
	.string "Greta: Three reels, three twists!\n"
	.string "Come on, come on… Let 'em spin!$"

BattleFrontier_BattleArenaBattleRoom_Text_GretaDefeated:
	.string "Greta: I had you! I was so sure\n"
	.string "I had you!\p"
	.string "You saw the odds and went for it\n"
	.string "anyway. Now that's guts!\p"
	.string "Let's see your Frontier Pass!$"

BattleFrontier_BattleArenaBattleRoom_Text_GretaDefeatedGold:
	.string "Greta: Aaaah! I lost again!\p"
	.string "I kept waiting for my luck to turn.\n"
	.string "You made your own luck!\p"
	.string "Hand me your Frontier Pass!\n"
	.string "I'm paying out in gold this time!$"

BattleFrontier_BattleArenaBattleRoom_Text_Silver:
	.string "{PLAYER} received the Guts Symbol!$"

BattleFrontier_BattleArenaBattleRoom_Text_Gold:
	.string "The Guts Symbol on the Frontier Pass\n"
	.string "took on a golden shine!$"

BattleFrontier_BattleArenaBattleRoom_Text_GretaRematch:
	.string "Greta: You cleaned me out again!\n"
	.string "How'd you read me so easily?!$"

BattleFrontier_BattleArenaBattleRoom_Text_GretaFarewell:
	.string "Greta: One more spin? Just one?\p"
	.string "…Okay, okay! I'll get in line!$"

BattleFrontier_BattleArenaBattleRoom_Text_GretaWon:
	.string "Greta: Jackpot! Did you see that?!\p"
	.string "Hey, where're you going?\n"
	.string "You can't leave me on a hot streak!$"
