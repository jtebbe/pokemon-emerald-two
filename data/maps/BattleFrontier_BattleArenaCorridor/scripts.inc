BattleFrontier_BattleArenaCorridor_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, BattleFrontier_BattleArenaCorridor_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, BattleFrontier_BattleArenaCorridor_OnFrame
	.byte 0

BattleFrontier_BattleArenaCorridor_OnTransition:
	setflag FLAG_TEMP_HIDE_FOLLOWER
	specialvar VAR_TEMP_0, IsGrandCasinoActive
	end

BattleFrontier_BattleArenaCorridor_OnFrame:
	map_script_2 VAR_TEMP_0, FALSE, BattleFrontier_BattleArenaCorridor_ReturnToLobby
	map_script_2 VAR_TEMP_0, TRUE, BattleFrontier_BattleArenaCorridor_EventScript_WalkToBattleRoom
	.2byte 0

BattleFrontier_BattleArenaCorridor_EventScript_WalkToBattleRoom::
	lockall
	setvar VAR_TEMP_0, 2
	delay 16
	applymovement LOCALID_ARENA_CORRIDOR_ATTENDANT, BattleFrontier_BattleArenaCorridor_Movement_AttendantWalkToDoor
	applymovement LOCALID_PLAYER, BattleFrontier_BattleArenaCorridor_Movement_PlayerWalkToDoor
	waitmovement 0
	applymovement LOCALID_ARENA_CORRIDOR_ATTENDANT, BattleFrontier_BattleArenaCorridor_Movement_AttendantFacePlayer
	waitmovement 0
	msgbox BattleFrontier_BattleArenaCorridor_Text_PleaseStepIn, MSGBOX_SIGN
	applymovement LOCALID_ARENA_CORRIDOR_ATTENDANT, BattleFrontier_BattleArenaCorridor_Movement_AttendantMoveOutOfWay
	waitmovement 0
	applymovement LOCALID_PLAYER, BattleFrontier_BattleArenaCorridor_Movement_PlayerEnterDoor
	waitmovement 0
	warp MAP_BATTLE_FRONTIER_BATTLE_ARENA_BATTLE_ROOM, 7, 5
	waitstate
	end

BattleFrontier_BattleArenaCorridor_Movement_PlayerWalkToDoor:
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	step_end

BattleFrontier_BattleArenaCorridor_Movement_PlayerEnterDoor:
	walk_right
	set_invisible
	step_end

BattleFrontier_BattleArenaCorridor_Movement_AttendantWalkToDoor:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

BattleFrontier_BattleArenaCorridor_Movement_AttendantFacePlayer:
	walk_in_place_faster_left
	step_end

BattleFrontier_BattleArenaCorridor_Movement_AttendantMoveOutOfWay:
	walk_up
	walk_in_place_faster_down
	step_end

BattleFrontier_BattleArenaCorridor_Text_PleaseStepIn:
	.string "Everything is ready! Step inside\n"
	.string "and let the reels decide!$"

BattleFrontier_BattleArenaCorridor_ReturnToLobby:
	warp MAP_BATTLE_FRONTIER_BATTLE_ARENA_LOBBY, 7, 8
	waitstate
	end
