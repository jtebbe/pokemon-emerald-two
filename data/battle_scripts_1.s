#include "config/general.h"
#include "config/battle.h"
#include "constants/global.h"
#include "constants/battle.h"
#include "constants/pokemon.h"
#include "constants/battle_move_resolution.h"
#include "constants/battle_stat_change.h"
#include "constants/battle_script_commands.h"
#include "constants/battle_anim.h"
#include "constants/battle_string_ids.h"
#include "constants/abilities.h"
#include "constants/hold_effects.h"
#include "constants/moves.h"
#include "constants/songs.h"
#include "constants/trainers.h"
#include "constants/species.h"
#include "constants/config_changes.h"
	.include "asm/macros.inc"
	.include "asm/macros/battle_script.inc"
	.include "constants/constants.inc"

	.section script_data, "aw", %progbits

BattleScript_MoveResolution::
	attackcanceler
	goto BattleScript_MoveEnd

BattleScript_HauntingShrieksEnd::
	playanimation BS_ATTACKER, B_ANIM_HAUNTING_SHRIEKS_END
	waitanimation
	return

BattleScript_MeteoricWrathArrived::
	printstring STRINGID_METEORARRIVED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MeteoricWrathImpact::
	playanimation BS_ATTACKER, B_ANIM_METEORIC_WRATH_IMPACT
	waitanimation
	setbyte gEffectBattler, B_BATTLER_0
	callnative BS_SetMeteoricWrathImpact
	jumpifbyte CMP_EQUAL, gBattleCommunication, FALSE, BattleScript_MeteoricWrathImpactBattler1
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_DOUBLE
BattleScript_MeteoricWrathImpactBattler1:
	setbyte gEffectBattler, B_BATTLER_1
	callnative BS_SetMeteoricWrathImpact
	jumpifbyte CMP_EQUAL, gBattleCommunication, FALSE, BattleScript_MeteoricWrathImpactBattler2
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_DOUBLE
BattleScript_MeteoricWrathImpactBattler2:
	setbyte gEffectBattler, B_BATTLER_2
	callnative BS_SetMeteoricWrathImpact
	jumpifbyte CMP_EQUAL, gBattleCommunication, FALSE, BattleScript_MeteoricWrathImpactBattler3
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_DOUBLE
BattleScript_MeteoricWrathImpactBattler3:
	setbyte gEffectBattler, B_BATTLER_3
	callnative BS_SetMeteoricWrathImpact
	jumpifbyte CMP_EQUAL, gBattleCommunication, FALSE, BattleScript_MeteoricWrathImpactFaint
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_DOUBLE
BattleScript_MeteoricWrathImpactFaint:
	@ All HP is removed before any faint effects or replacements can activate.
	setbyte gEffectBattler, B_BATTLER_0
	tryfaintmon BS_EFFECT_BATTLER
	setbyte gEffectBattler, B_BATTLER_1
	tryfaintmon BS_EFFECT_BATTLER
	jumpifbyte CMP_EQUAL, gBattlersCount, 2, BattleScript_MeteoricWrathImpactEnd
	setbyte gEffectBattler, B_BATTLER_2
	tryfaintmon BS_EFFECT_BATTLER
	setbyte gEffectBattler, B_BATTLER_3
	tryfaintmon BS_EFFECT_BATTLER
BattleScript_MeteoricWrathImpactEnd:
	return

BattleScript_TryRevertWeatherForms::
	savebattlerorderindex
	setbyte gBattlerOrderIndex, 0
	sortbattlers
BattleScript_TryRevertWeatherFormsLoop:
	tryrevertweatherform
	addbyte gBattlerOrderIndex, 1
	jumpifbytenotequal gBattlerOrderIndex, gBattlersCount, BattleScript_TryRevertWeatherFormsLoop
	restorebattlerorderindex
	flushtextbox
	return

BattleScript_FickleBeamMessage::
	pause B_WAIT_TIME_SHORTEST
	printstring STRINGID_FICKLEBEAMDOUBLED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MagnitudeMessage::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_MAGNITUDESTRENGTH
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_Terastallization::
	@ TODO: no string prints in S/V, but right now this helps with clarity
	flushtextbox
	printstring STRINGID_PKMNSTORINGENERGY
	playanimation BS_ATTACKER, B_ANIM_TERA_CHARGE
	waitanimation
	applyterastallization
	playanimation BS_ATTACKER, B_ANIM_TERA_ACTIVATE
	waitanimation
	printstring STRINGID_PKMNTERASTALLIZEDINTO
	waitmessage B_WAIT_TIME_LONG
	end3

BattleScript_TeraFormChange::
	@ TODO: no string prints in S/V, but right now this helps with clarity
	flushtextbox
	printstring STRINGID_PKMNSTORINGENERGY
	handleformchange BS_ATTACKER, 0, FALSE @ Prevent species name from overriting type name
	handleformchange BS_ATTACKER, 1
	playanimation BS_ATTACKER, B_ANIM_TERA_CHARGE
	waitanimation
	applyterastallization
	playanimation BS_ATTACKER, B_ANIM_TERA_ACTIVATE
	waitanimation
	printstring STRINGID_PKMNTERASTALLIZEDINTO
	waitmessage B_WAIT_TIME_LONG
	switchinabilities BS_ATTACKER
	abilityonformchange BS_ATTACKER
	effectsafterformchange
	end3

BattleScript_StatChangeHalfHp::
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_IGNORE
    return

BattleScript_PlayMoveAnim::
    playmoveanimation MOVE_NONE
	waitanimation
    return

BattleScript_StatChangeFailed::
	pause B_WAIT_TIME_SHORT
    printstring STRINGID_BUTITFAILED
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_PlayMoveAnimAndChangeHP::
	call BattleScript_PlayMoveAnim
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_IGNORE
    return

BattleScript_PlayTidyUp::
	call BattleScript_PlayMoveAnim
	trytidyup TRUE, NULL
	printstring STRINGID_TIDYINGUPCOMPLETE
	waitmessage B_WAIT_TIME_LONG
    return

BattleScript_Defog::
	trydefog TRUE, NULL
    return

BattleScript_Memento::
	setatkhptozero
	attackanimation
	waitanimation
    return

BattleScript_TakeHeart::
	attackanimation
	waitanimation
	updatestatusicon BS_ATTACKER
	printfromtable gCureStatusStringIds
	waitmessage B_WAIT_TIME_LONG
    return

BattleScript_ToxicThread::
	seteffectprimary BS_ATTACKER, BS_SCRIPTING, MOVE_EFFECT_POISON
	trymovestatchanges
	goto BattleScript_MoveEnd

BattleScript_SwaggerConfusion::
	seteffectprimary BS_ATTACKER, BS_SCRIPTING, MOVE_EFFECT_CONFUSION
	trymovestatchanges
	goto BattleScript_MoveEnd

BattleScript_SwaggerOwnTempoPrevents::
	call BattleScript_OwnTempoPreventsRet
	trymovestatchanges
	goto BattleScript_MoveEnd

BattleScript_NoRetreatMessage::
	printstring STRINGID_CANTESCAPEDUETOUSEDMOVE
	waitmessage B_WAIT_TIME_LONG
	trymovestatchanges
	goto BattleScript_MoveEnd

BattleScript_AutotomizeMessage::
	printstring STRINGID_BECAMENIMBLE
	waitmessage B_WAIT_TIME_LONG
	trymovestatchanges
	goto BattleScript_MoveEnd

BattleScript_TarShotMessage::
	printstring STRINGID_PKMNBECAMEWEAKERTOFIRE
	waitmessage B_WAIT_TIME_LONG
	trymovestatchanges
	goto BattleScript_MoveEnd

BattleScript_AbilityStatChange::
	call BattleScript_AbilityPopUp
	trystatchanges BS_EFFECT_BATTLER, STAT_CHANGE_IGNORE_SELF
	return

BattleScript_HonedHunterActivates::
	saveattacker
	savetarget
	copybyte gBattlerAttacker, sBATTLER
	copybyte gBattlerTarget, sBATTLER
	call BattleScript_AbilityPopUp
	playmoveanimation MOVE_HONE_CLAWS
	waitanimation
	trybattlerstatchange BS_ATTACKER, STAT_CHANGE_NO_FLAGS
	restoretarget
	restoreattacker
	return

BattleScript_FrigidStareActivates::
	saveattacker
	savetarget
	copybyte gBattlerAttacker, sBATTLER
	call BattleScript_AbilityPopUp
	setbyte gBattlerTarget, 0
BattleScript_FrigidStareLoop:
	callnative BS_TryFrigidStare
	.4byte BattleScript_FrigidStareNext
	setnonvolatilestatus TRIGGER_ON_ABILITY
BattleScript_FrigidStareNext:
	addbyte gBattlerTarget, 1
	jumpifbytenotequal gBattlerTarget, gBattlersCount, BattleScript_FrigidStareLoop
	restoretarget
	restoreattacker
	return

BattleScript_InnerFurnaceMist::
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNSHROUDEDINMIST
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_UmbralThirstEmpowered::
	call BattleScript_AbilityPopUp
	printstring STRINGID_UMBRALTHIRSTEMPOWERED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SacrificialCarpBoost::
	trystatchanges BS_EFFECT_BATTLER, STAT_CHANGE_IGNORE_SELF
	return

BattleScript_MultivolveActivates::
	call BattleScript_AbilityPopUp
	callnative BS_Multivolve
	playanimation BS_SCRIPTING, B_ANIM_FORM_CHANGE
	waitanimation
	handleformchange BS_SCRIPTING, 1
	printstring STRINGID_MULTIVOLVETRANSFORMED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_TanglevinesStatChange::
	call BattleScript_TanglevinesActivates
	trystatchanges BS_EFFECT_BATTLER, STAT_CHANGE_IGNORE_SELF
	return

BattleScript_TanglevinesActivates::
	call BattleScript_AbilityPopUp
	callnative BS_TanglevinesApply
	.byte MOVE_EFFECT_MEAN_LOOK
	callnative BS_TanglevinesApply
	.byte MOVE_EFFECT_LEECH_SEED
	copybyte gEffectBattler, gBattlerAbility
	return

BattleScript_DefiantActivates::
	call BattleScript_AbilityPopUp
	trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_SECOND_QUEUE
	return

BattleScript_AdrenalineOrbActivates::
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_EFFECT
	trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_SECOND_QUEUE
	destroyitempopup
	removeitem BS_SCRIPTING
	return

BattleScript_MoveEffectStatChange::
	trystatchanges BS_ATTACKER, STAT_CHANGE_SILENT_FAILURE | STAT_CHANGE_IGNORE_SELF
	return

BattleScript_ItemStatChange::
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_EFFECT
	trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_ITEM
	destroyitempopup
	removeitem BS_SCRIPTING
	return

BattleScript_ConsumableBerryStatRaise::
	call BattleScript_ItemPopUpScripting
 	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_BERRY
	trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_ITEM | STAT_CHANGE_CERTAIN
	destroyitempopup
	removeitem BS_SCRIPTING
	return

BattleScript_ConsumableBerryStatRaiseRipen::
	call BattleScript_AbilityPopUpScripting
	waitabilitypopup
	call BattleScript_ItemPopUpScripting
 	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_BERRY
	trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_ITEM | STAT_CHANGE_CERTAIN
	destroyitempopup
	removeitem BS_SCRIPTING
	return

BattleScript_ConsumableItemStatRaise::
	call BattleScript_ItemPopUpScripting
 	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_EFFECT
	trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_ITEM | STAT_CHANGE_CERTAIN
	destroyitempopup
	removeitem BS_SCRIPTING
	return

BattleScript_MirrorArmorReflect::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_SECOND_QUEUE | STAT_CHANGE_IGNORE_MIRROR_ARMOR
	return

BattleScript_EndTurnStatChange::
	trystatchanges BS_ATTACKER, STAT_CHANGE_IGNORE_MIRROR_ARMOR
	return

BattleScript_IncreaseStatChangeMessage::
	printfromtable gStatUpStringIds
	waitmessage B_WAIT_TIME_LONG
	tryadrenalineorb
	return

BattleScript_DecreaseStatChangeMessage::
	printfromtable gStatDownStringIds
	waitmessage B_WAIT_TIME_LONG
	trydefiantrattled
	tryadrenalineorb
	return

BattleScript_DecreaseStatChangeMessageMinStat::
	printfromtable gStatDownStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_StatDidntChangeMessagePause::
	pause B_WAIT_TIME_SHORT
	printfromtable gStatUpStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SyrupBombActivates::
	printstring STRINGID_TARGETCOVEREDINSTICKYCANDYSYRUP
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SyrupBombEndTurn::
	flushtextbox
	playanimation BS_TARGET, B_ANIM_SYRUP_BOMB_SPEED_DROP
	trystatchanges BS_ATTACKER, STAT_CHANGE_IGNORE_MIRROR_ARMOR
	return

BattleScript_MoveSwitchPursuitEnd:
	call BattleScript_MoveSwitchPursuitRet
	end

BattleScript_MoveSwitchPursuitRet:
	jumpifcommanderactive BS_ATTACKER, BattleScript_MoveSwitchEnd
	jumpifcantswitch SWITCH_IGNORE_ESCAPE_PREVENTION | BS_ATTACKER, BattleScript_MoveSwitchEnd
	printstring STRINGID_PKMNWENTBACK
	waitmessage B_WAIT_TIME_SHORT
	jumpifnopursuitswitchdmg BattleScript_MoveSwitchOpenPartyScreenRet
	return

BattleScript_MoveSwitchRet::
	jumpifcommanderactive BS_ATTACKER, BattleScript_MoveSwitchEnd
	jumpifcantswitch SWITCH_IGNORE_ESCAPE_PREVENTION | BS_ATTACKER, BattleScript_MoveSwitchEnd
	printstring STRINGID_PKMNWENTBACK
	waitmessage B_WAIT_TIME_SHORT
BattleScript_MoveSwitchOpenPartyScreen::
	call BattleScript_MoveSwitchOpenPartyScreenRet
BattleScript_MoveSwitchEnd:
	return

BattleScript_MoveSwitch::
	call BattleScript_MoveSwitchRet
	end

BattleScript_MoveSwitchOpenPartyScreenRet:
	call BattleScript_MoveSwitchOpenPartyScreenReturnWithNoAnim
	switchinanim BS_ATTACKER, FALSE, FALSE
	waitstate
	switchineffects BS_ATTACKER
	switchinevents
	return

BattleScript_MoveSwitchOpenPartyScreenReturnWithNoAnim:
	returntoball BS_ATTACKER, FALSE
	switchoutabilities BS_ATTACKER
	openpartyscreen BS_ATTACKER, BattleScript_MoveSwitchEnd
	waitstate
	switchhandleorder BS_ATTACKER, 2
	getswitchedmondata BS_ATTACKER
	switchindataupdate BS_ATTACKER
	hpthresholds BS_ATTACKER
	trytoclearprimalweather
	printstring STRINGID_EMPTYSTRING3
	waitmessage 1
	printstring STRINGID_SWITCHINMON
	return

BattleScript_PledgeWaitingForPartner::
	pause B_WAIT_TIME_MED
	printstring STRINGID_WAITINGFORPARTNERSMOVE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_EffectHitCombinedPledge::
	pause B_WAIT_TIME_MED
	printstring STRINGID_THETWOMOVESBECOMEONE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_TheRainbowActivates::
	pause B_WAIT_TIME_SHORTEST
	printstring STRINGID_ARAINBOWAPPEAREDONSIDE
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_EFFECT_BATTLER, B_ANIM_RAINBOW
	waitanimation
	return

BattleScript_TheRainbowDisappeared::
	printstring STRINGID_THERAINBOWDISAPPEARED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SeaOfFireActivates::
	pause B_WAIT_TIME_SHORTEST
	printstring STRINGID_SEAOFFIREENVELOPEDSIDE
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_EFFECT_BATTLER, B_ANIM_SEA_OF_FIRE
	waitanimation
	return

BattleScript_HurtByTheSeaOfFire::
	printstring STRINGID_HURTBYTHESEAOFFIRE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_DoTurnDmg

BattleScript_TheSeaOfFireDisappeared::
	printstring STRINGID_THESEAOFFIREDISAPPEARED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_TheSwampActivates::
	pause B_WAIT_TIME_SHORTEST
	printstring STRINGID_SWAMPENVELOPEDSIDE
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_EFFECT_BATTLER, B_ANIM_SWAMP
	waitanimation
	return

BattleScript_TheSwampDisappeared::
	printstring STRINGID_THESWAMPDISAPPEARED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectSaltCure::
	printstring STRINGID_TARGETISBEINGSALTCURED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SaltCureExtraDamage::
	playanimation BS_ATTACKER, B_ANIM_SALT_CURE_DAMAGE, NULL
	waitanimation
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	printstring STRINGID_TARGETISHURTBYSALTCURE
	waitmessage B_WAIT_TIME_LONG
	tryfaintmon BS_ATTACKER
	tryactivateitem BS_ATTACKER, ACTIVATION_ON_HP_THRESHOLD
	return

BattleScript_MoveEffectCorrosiveGas::
	removeitem BS_EFFECT_BATTLER
	printstring STRINGID_PKMNITEMMELTED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_RevivalBlessing::
	tryrevivalblessing
	printstring STRINGID_PKMNREVIVEDREADYTOFIGHT
	waitmessage B_WAIT_TIME_LONG
	jumpifbyte CMP_EQUAL, gBattleCommunication, TRUE, BattleScript_EffectRevivalBlessingSendOut
	return

BattleScript_EffectRevivalBlessingSendOut:
	getswitchedmondata BS_SCRIPTING
	switchindataupdate BS_SCRIPTING
	hpthresholds BS_SCRIPTING
	switchinanim BS_SCRIPTING, FALSE, FALSE
	waitstate
	switchineffects BS_SCRIPTING
	switchinevents
	goto BattleScript_MoveEnd

BattleScript_MoveEffectTeatime::
	setbyte sBERRY_OVERRIDE, TRUE @ override the requirements for eating berries
	consumeberry BS_EFFECT_BATTLER, TRUE @ consume the berry, then restore the item from changedItems
	setbyte sBERRY_OVERRIDE, FALSE
	removeitem BS_EFFECT_BATTLER
	return

BattleScript_ShellTrapSetUp::
	flushtextbox
	playanimation BS_SCRIPTING, B_ANIM_SHELL_TRAP_SETUP, NULL
	printstring STRINGID_PREPARESHELLTRAP
	waitmessage B_WAIT_TIME_LONG
	end3

BattleScript_ShellTrapSetUpEncored::
	flushtextbox
	playanimation BS_SCRIPTING, B_ANIM_SHELL_TRAP_SETUP, NULL
	printstring STRINGID_PREPARESHELLTRAP
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_ShellTrapFailed::
	printstring STRINGID_SHELLTRAPDIDNTWORK
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_PsisightFocus::
	flushtextbox
	call BattleScript_AbilityStatChange
	end3

BattleScript_BeakBlastSetUp::
	flushtextbox
	playanimation BS_SCRIPTING, B_ANIM_BEAK_BLAST_SETUP, NULL
	printstring STRINGID_HEATUPBEAK
	waitmessage B_WAIT_TIME_LONG
	end3

BattleScript_BeakBlastSetUpEncored::
	flushtextbox
	playanimation BS_SCRIPTING, B_ANIM_BEAK_BLAST_SETUP, NULL
	printstring STRINGID_HEATUPBEAK
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_BeakBlastBurn::
	setbyte cMULTISTRING_CHOOSER, 0
	copybyte gEffectBattler, gBattlerAttacker
	call BattleScript_MoveEffectBurn
	return

BattleScript_FlingMessage::
	printstring STRINGID_PKMNFLUNG
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_FlingConsumeBerry::
	setbyte sBERRY_OVERRIDE, 1 @ override the requirements for eating berries
	consumeberry BS_TARGET, FALSE
	setbyte sBERRY_OVERRIDE, 0
	return

BattleScript_FlingFailConsumeItem::
	removeitem BS_ATTACKER
	goto BattleScript_ButItFailed

BattleScript_FlingBlockedByShieldDust::
	printstring STRINGID_ITEMWASUSEDUP
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_RemoveItem::
	removeitem BS_SCRIPTING
	return

BattleScript_PoltergeistMessage::
	printstring STRINGID_ABOUTTOUSEPOLTERGEIST
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_BothCanNoLongerEscape::
	printstring STRINGID_BOTHCANNOLONGERESCAPE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ButHoopaCantUseIt::
	printstring STRINGID_BUTHOOPACANTUSEIT
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_WaitMessage::
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_PrintSavedMessage::
	printsavedstring
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectSubstitute::
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
	printsavedstring
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ShedTailSwitch::
	call BattleScript_MoveSwitchOpenPartyScreenReturnWithNoAnim
	switchinanim BS_ATTACKER, FALSE, TRUE
	waitstate
	switchineffects BS_ATTACKER
	switchinevents
	return

BattleScript_RestoreHpEffectBattler::
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_DOUBLE
    saveattacker
    copybyte gBattlerAttacker, gEffectBattler
	printstring STRINGID_PKMNREGAINEDHEALTH
	restoreattacker
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_Purify::
	curestatus BS_EFFECT_BATTLER
	updatestatusicon BS_EFFECT_BATTLER
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	printstring STRINGID_PKMNREGAINEDHEALTH
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_PurifyCureStatus::
	curestatus BS_EFFECT_BATTLER
	updatestatusicon BS_EFFECT_BATTLER
	return

BattleScript_MudBath::
	printstring STRINGID_THIRDTYPEADDED
	waitmessage B_WAIT_TIME_LONG
	curestatus BS_EFFECT_BATTLER
	updatestatusicon BS_EFFECT_BATTLER
	return

BattleScript_MoveEffectTrick::
	printstring STRINGID_PKMNSWITCHEDITEMS
	waitmessage B_WAIT_TIME_LONG
	printfromtable gItemSwapStringIds
	waitmessage B_WAIT_TIME_LONG
	tryactivateabilitywithabilityshield BS_EFFECT_BATTLER, TRUE
	tryactivateitem BS_ATTACKER, ACTIVATION_ON_USABLE_AGAIN
	tryactivateitem BS_EFFECT_BATTLER, ACTIVATION_ON_USABLE_AGAIN
	return

BattleScript_MoveEffectSkillSwap::
	copybyte gBattlerAbility, gBattlerAttacker
	call BattleScript_AbilityPopUpOverwriteThenNormal
	copybyte gBattlerAbility, gEffectBattler
	copyhword sABILITY_OVERWRITE, gLastUsedAbility
	call BattleScript_AbilityPopUpOverwriteThenNormal
BattleScript_MoveEffectSkillSwapAfterAbilityPopUp::
	printstring STRINGID_PKMNSWAPPEDABILITIES
	waitmessage B_WAIT_TIME_LONG
.if B_SKILL_SWAP >= GEN_4
	switchinabilities BS_ATTACKER
	switchinabilities BS_EFFECT_BATTLER
.endif
	return

BattleScript_GroundAirborneBattler::
	printstring STRINGID_GRAVITYGROUNDING
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_StuffCheeks::
	attackanimation
	waitanimation
	tryactivateitem BS_ATTACKER, ACTIVATION_ON_STUFF_CHEEKS
	removeitem BS_ATTACKER
    restorestatchangequeue
    return

BattleScript_RemoveFireType::
	printstring STRINGID_ATTACKERLOSTFIRETYPE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_RemoveElectricType::
	printstring STRINGID_ATTACKERLOSTELECTRICTYPE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_RemoveGenericType::
	printstring STRINGID_ATTACKERLOSTITSTYPE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectIncinerate::
	printstring STRINGID_INCINERATEBURN
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectBugBite::
	printstring STRINGID_BUGBITE
	waitmessage B_WAIT_TIME_LONG
	setbyte sBERRY_OVERRIDE, 1   @ override the requirements for eating berries
	savetarget
	consumeberry BS_ATTACKER, FALSE
	setbyte sBERRY_OVERRIDE, 0
	restoretarget
	trysymbiosis BS_TARGET
	return

BattleScript_PartingShotEscape::
	call BattleScript_MoveSwitchPursuitRet
	return

BattleScript_MoveEffectFeint::
	printfromtable gBrokeProtectionStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_Bestow::
	printstring STRINGID_BESTOWITEMGIVING
	waitmessage B_WAIT_TIME_LONG
	tryactivateabilitywithabilityshield BS_EFFECT_BATTLER, FALSE
	tryactivateitem BS_EFFECT_BATTLER, ACTIVATION_ON_USABLE_AGAIN
	trysymbiosis BS_ATTACKER
	goto BattleScript_MoveEnd

BattleScript_ActivateSwitchInAbility::
	switchinabilities BS_SCRIPTING
	return

BattleScript_MoveEffectFlameBurst::
	printstring STRINGID_BURSTINGFLAMESHIT
	waitmessage B_WAIT_TIME_LONG
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_DOUBLE
	return

BattleScript_MoveEffectPsychoShift::
	printsavedstring BS_EFFECT_BATTLER
	waitmessage B_WAIT_TIME_LONG
	statusanimation BS_EFFECT_BATTLER
	updatestatusicon BS_EFFECT_BATTLER
	waitstate
	tryabilityonstatuschange
	curestatus BS_ATTACKER
	printfromtable gCureStatusStringIds
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_ATTACKER
	return

BattleScript_ItDoesntAffectScrTarget::
	printstring STRINGID_ITDOESNTAFFECTSCR
	waitmessage B_WAIT_TIME_SHORT
	flushtextbox
	return

BattleScript_ItDoesntAffectEffBattler::
	printstring STRINGID_ITDOESNTAFFECTEFF
	waitmessage B_WAIT_TIME_SHORT
	flushtextbox
	return

BattleScript_ButItFailedRet::
	pause B_WAIT_TIME_SHORT
    printstring STRINGID_BUTITFAILED
	waitmessage B_WAIT_TIME_LONG
    return

BattleScript_MoveEffectSmackDown::
	printstring STRINGID_FELLSTRAIGHTDOWN
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectDefog::
	trydefog TRUE, NULL
	return

BattleScript_Instruct::
	printstring STRINGID_USEDINSTRUCTEDMOVE
	waitmessage B_WAIT_TIME_LONG
	copybyte gBattlerAttacker, gBattlerTarget
	copybyte gBattlerTarget, gEffectBattler
	jumptocalledmove TRUE

BattleScript_FinalGambit::
	setatkhptozero
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	return

BattleScript_TryHitSwitchTarget::
	forcerandomswitch BattleScript_HitSwitchTargetForceRandomSwitchFailed
	return

BattleScript_HitSwitchTargetForceRandomSwitchFailed:
	setbyte sSWITCH_CASE, B_SWITCH_NORMAL
	return

BattleScript_EffectHealingWish::
	instanthpdrop
	setatkhptozero
	tryfaintmon BS_ATTACKER
	jumpifgenconfiglowerthan CONFIG_B_HEALING_WISH_SWITCH, GEN_5, BattleScript_EffectHealingWishGen4
	return

BattleScript_EffectHealingWishGen4:
	openpartyscreen BS_ATTACKER, BattleScript_MoveEnd
	waitstate
	switchhandleorder BS_ATTACKER, 2
	returnatktoball
	getswitchedmondata BS_ATTACKER
	switchindataupdate BS_ATTACKER
	hpthresholds BS_ATTACKER
	trytoclearprimalweather
	call BattleScript_TryRevertWeatherForms
	tryendneutralizinggas
	flushtextbox
	printstring STRINGID_SWITCHINMON
	switchinanim BS_ATTACKER, FALSE, TRUE
	waitstate
	switchineffects BS_ATTACKER
	switchinevents
	return

BattleScript_HealingWishActivates::
	setbyte cMULTISTRING_CHOOSER, 0
	goto BattleScript_EffectHealingWishRestore
BattleScript_AlgaeAddiction::
    call BattleScript_AbilityPopUp
    callnative BS_AlgaeCoat
    .4byte BattleScript_AlgaeHeal
    printstring STRINGID_THIRDTYPEADDED
    waitmessage B_WAIT_TIME_LONG
BattleScript_AlgaeHeal:
    jumpifvolatile BS_SCRIPTING, VOLATILE_HEAL_BLOCK_TIMER, BattleScript_AlgaeReturn
    tryhealquarterhealth BS_SCRIPTING, BattleScript_AlgaeReturn
    healthbarupdate BS_SCRIPTING
    datahpupdate BS_SCRIPTING, ASSURANCE_IGNORE
    printstring STRINGID_PKMNREGAINEDHEALTH
    waitmessage B_WAIT_TIME_LONG
BattleScript_AlgaeReturn:
    return

BattleScript_CleaningStation::
    call BattleScript_AbilityPopUp
    curestatus BS_EFFECT_BATTLER
    updatestatusicon BS_EFFECT_BATTLER
    callnative BS_CleaningStation
    printstring STRINGID_CLEANINGSTATION
    waitmessage B_WAIT_TIME_LONG
    healthbarupdate BS_EFFECT_BATTLER
    datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
    return

BattleScript_Ecocollapse::
    call BattleScript_AbilityPopUp
    printstring STRINGID_ECOCOLLAPSE
    waitmessage B_WAIT_TIME_LONG
BattleScript_EcocollapseDamageLoop:
    callnative BS_EcocollapseNext
    .byte FALSE
    .4byte BattleScript_EcocollapseFaintLoop
    healthbarupdate BS_EFFECT_BATTLER
    datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
    goto BattleScript_EcocollapseDamageLoop
BattleScript_EcocollapseFaintLoop:
    callnative BS_EcocollapseNext
    .byte TRUE
    .4byte BattleScript_EcocollapseReturn
    tryfaintmon BS_EFFECT_BATTLER
    goto BattleScript_EcocollapseFaintLoop
BattleScript_EcocollapseReturn:
    return

BattleScript_LunarRevival::
    call BattleScript_AbilityPopUp
    healthbarupdate BS_SCRIPTING
    datahpupdate BS_SCRIPTING, ASSURANCE_IGNORE
    return

BattleScript_LunarRevivalBreath::
    printstring STRINGID_LUNARREVIVALBREATH
    waitmessage B_WAIT_TIME_LONG
    goto BattleScript_MoveEnd

BattleScript_BarbedStrikesApplied::
    call BattleScript_AbilityPopUp
    printstring STRINGID_BARBEDSTRIKESAPPLIED
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_BarbedStrikesDamage::
    printstring STRINGID_BARBEDSTRIKESHURT
    waitmessage B_WAIT_TIME_LONG
    goto BattleScript_DoTurnDmg

BattleScript_PricklyDefense::
    call BattleScript_AbilityPopUp
BattleScript_PricklyDefenseNext::
    callnative BS_PricklyDefenseNext
    return

BattleScript_FangsFromAbove::
    saveattacker
    copybyte sSAVED_BATTLER_2, gEffectBattler
    copybyte gBattlerAttacker, sBATTLER
    call BattleScript_AbilityPopUp
    printstring STRINGID_TAILWINDBLEW
    call BattleScript_TailwindMessageWait
    copybyte sBATTLER, gBattlerAttacker
    copybyte gEffectBattler, sSAVED_BATTLER_2
    restoreattacker
    return

BattleScript_HornLaunch::
    call BattleScript_AbilityPopUp
    call BattleScript_TryHitSwitchTarget
    restoretarget
    return

BattleScript_LunarDanceActivates::
	setbyte cMULTISTRING_CHOOSER, 1
	restoremovepp BS_SCRIPTING
BattleScript_EffectHealingWishRestore:
	printfromtable gHealingWishStringIds
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_SCRIPTING, B_ANIM_WISH_HEAL
	waitanimation
	healthbarupdate BS_SCRIPTING
	datahpupdate BS_SCRIPTING, ASSURANCE_DOUBLE
	clearstatus BS_SCRIPTING,
	waitstate
	updatestatusicon BS_SCRIPTING
	waitstate
	printstring STRINGID_HEALINGWISHHEALED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectOverwriteAbility::
	call BattleScript_AbilityPopUpOverwriteThenNormal
	printsavedstring BS_EFFECT_BATTLER
	waitmessage B_WAIT_TIME_LONG
BattleScript_EffectsOnAbilityOverwrite:
	tryillusionoff BS_EFFECT_BATTLER
	tryendneutralizinggas BS_EFFECT_BATTLER
	trytoclearprimalweather
	call BattleScript_TryRevertWeatherForms
	switchinabilities BS_EFFECT_BATTLER
	return

BattleScript_MoveEffectGastroAcid::
	printstring STRINGID_PKMNSABILITYSUPPRESSED
	waitmessage B_WAIT_TIME_LONG
	call BattleScript_EffectsOnAbilityOverwrite
	return

BattleScript_TryRoomServiceLoop::
	savetarget
	setbyte gBattlerTarget, 0
BattleScript_RoomServiceLoop:
	copybyte sBATTLER, gBattlerTarget
	tryroomservice BS_TARGET, BattleScript_RoomServiceLoop_NextBattler
	removeitem BS_TARGET
BattleScript_RoomServiceLoop_NextBattler:
	addbyte gBattlerTarget, 0x1
	jumpifbytenotequal gBattlerTarget, gBattlersCount, BattleScript_RoomServiceLoop
	restoretarget
	return

BattleScript_TailwindMessageWait::
	waitmessage B_WAIT_TIME_LONG
BattleScript_TryTailwindAbilitiesLoop::
	savetarget
	setbyte gBattlerTarget, 0
BattleScript_TryTailwindAbilitiesLoop_Iter:
	trywindriderpower BS_TARGET, BattleScript_TryTailwindAbilitiesLoop_Increment
BattleScript_TryTailwindAbilitiesLoop_Increment:
	addbyte gBattlerTarget, 0x1
	jumpifbytenotequal gBattlerTarget, gBattlersCount, BattleScript_TryTailwindAbilitiesLoop_Iter
	restoretarget
	return

BattleScript_TunnelTroubleSwitch::
	call BattleScript_AbilityPopUp
	goto BattleScript_EffectHitEscape

BattleScript_EffectHitEscape::
	jumpiffainted BS_TARGET, FALSE, BattleScript_HitEscapeSwitch
	setbyte sGIVEEXP_STATE, 0
	getexp BS_TARGET
BattleScript_HitEscapeSwitch:
	call BattleScript_MoveSwitchPursuitRet
	return

BattleScript_EffectPlaceholder::
	printstring STRINGID_NOTDONEYET
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEnd::
	moveendall
	end

BattleScript_MoveAnimation::
	waitanimation
	return

BattleScript_MoveMissed::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNAVOIDEDATTACK
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_TerrainPrevents::
	pause B_WAIT_TIME_SHORT
	printfromtable gTerrainPreventsStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ElectricTerrainPrevents::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_ELECTRICTERRAINPREVENTS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MistyTerrainPrevents::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_MISTYTERRAINPREVENTS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_FlowerVeilProtects::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_FLOWERVEILPROTECTED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SweetVeilProtectsRet::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_FLOWERVEILPROTECTED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SweetVeilProtects:
	call BattleScript_SweetVeilProtectsRet
	goto BattleScript_MoveEnd

BattleScript_AromaVeilProtectsRet::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_AROMAVEILPROTECTED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_InsomniaProtects::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNSTAYEDAWAKEUSING
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_AlreadyAsleep::
	setalreadystatusedmoveattempt
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNALREADYASLEEP
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_CantMakeAsleep::
	pause B_WAIT_TIME_SHORT
	printfromtable gUproarAwakeStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_EffectAbsorbLiquidOoze::
	call BattleScript_AbilityPopUp
	jumpifability BS_EFFECT_BATTLER, ABILITY_MAGIC_GUARD, BattleScript_EffectAbsorbRet
	goto BattleScript_EffectAbsorb

BattleScript_EffectAbsorb::
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_DOUBLE
	printfromtable gAbsorbDrainStringIds
	waitmessage B_WAIT_TIME_LONG
BattleScript_EffectAbsorbRet:
	return

BattleScript_Explosion::
	tryexplosion
	setatkhptozero
	return

BattleScript_DeferredExplosion::
	call BattleScript_Explosion
	goto BattleScript_FaintAttackerForExplosion

BattleScript_FaintAttackerForExplosion::
	tryfaintmon BS_ATTACKER
	return

BattleScript_MaxHp50Recoil::
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE_MOVE_HP_COST
	tryfaintmon BS_ATTACKER
	return

BattleScript_StatUp::
	printfromtable gStatUpStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_StatDown::
	printfromtable gStatDownStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SetUpBide::
	attackanimation
	waitanimation
	goto BattleScript_MoveEnd

BattleScript_EffectRoar::
	forcerandomswitch BattleScript_ButItFailedRet
    return

BattleScript_MultiHitPrintStrings::
	copyarray gBattleTextBuff1, sMULTIHIT_STRING, 6
	multihitplurality
	printstring STRINGID_HITXTIMES
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_PrintNoEffectMessage::
	printfromtable gNoEffectStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_PrintExtremelyEffectiveMessage::
	printfromtable gExtremelyEffectiveStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_PrintSuperEffectiveMessage::
	printfromtable gSuperEffectiveStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_PrintNotVeryEffectiveMessage::
	printfromtable gNotVeryEffectiveStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_PrintMostlyIneffectiveMessage::
	printfromtable gMostlyIneffectiveStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_CriticalHitMessage::
	printstring STRINGID_CRITICALHIT
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_CriticalHitMessageMultiTarget::
	printstring STRINGID_CRITICALHITONDEF
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_BattlerAvoidedMultiHit::
	pause B_WAIT_TIME_LONG
	printstring STRINGID_PKMNAVOIDEDATTACK
	waitmessage B_WAIT_TIME_LONG
	copyarray gBattleTextBuff1, sMULTIHIT_STRING, 6
	multihitplurality
	printstring STRINGID_HITXTIMES
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_AlreadyPoisoned::
	setalreadystatusedmoveattempt
	pause B_WAIT_TIME_LONG
	printstring STRINGID_PKMNALREADYPOISONED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectRest::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNSLEPTHEALTHY
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_EFFECT_BATTLER
	waitstate
	statusanimation BS_EFFECT_BATTLER
	playanimation BS_EFFECT_BATTLER, B_ANIM_SIMPLE_HEAL
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
	printstring STRINGID_PKMNREGAINEDHEALTH
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_RestCantSleep::
	pause B_WAIT_TIME_LONG
	printfromtable gUproarAwakeStringIds
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_RestIsAlreadyAsleep::
	setalreadystatusedmoveattempt
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNALREADYASLEEP2
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_RecoilIfMiss::
	printstring STRINGID_PKMNCRASHED
	waitmessage B_WAIT_TIME_LONG
	jumpifability BS_ATTACKER, ABILITY_MAGIC_GUARD, BattleScript_RecoilEnd
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	tryfaintmon BS_ATTACKER
BattleScript_RecoilEnd:
	return

BattleScript_MoveEffectTransform::
	trytoclearprimalweather
	call BattleScript_TryRevertWeatherForms
	tryendneutralizinggas
	flushtextbox
	printfromtable gTransformUsedStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectTrueAdaptation::
	call BattleScript_MoveEffectTransform
	copybyte gBattlerAbility, gBattlerAttacker
	call BattleScript_AbilityPopUp
	callnative BS_TrueAdaptationApply
	trystatchanges BS_ATTACKER, STAT_CHANGE_IGNORE_SELF
	return

BattleScript_AlreadyParalyzed::
	setalreadystatusedmoveattempt
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNISALREADYPARALYZED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_PowerHerbActivation::
	call BattleScript_ItemPopUpAttackerNoFlush
	playanimation BS_ATTACKER, B_ANIM_HELD_ITEM_EFFECT
	printstring STRINGID_POWERHERB
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	removeitem BS_ATTACKER
	return

BattleScript_TwoTurnMoveCharging::
	waitmessage B_WAIT_TIME_LONG
	twoturnmoveschargestringandanimation
	return

BattleScript_SkyDropTargetTooHeavy::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_TARGETTOOHEAVY
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_SkyDropFlyingType::
	makevisible BS_TARGET
	printstring STRINGID_ITDOESNTAFFECT
	waitmessage B_WAIT_TIME_LONG
	makevisible BS_ATTACKER
	return

BattleScript_SkyDropNoTarget::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_BUTITFAILED
	waitmessage B_WAIT_TIME_LONG
	makevisible BS_ATTACKER
	goto BattleScript_MoveEnd

BattleScript_AlreadyHasSubstitute::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNHASSUBSTITUTE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveUsedMustRecharge::
	printstring STRINGID_PKMNMUSTRECHARGE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_MoveEffectEncore::
	printstring STRINGID_PKMNGOTENCORE
	waitmessage B_WAIT_TIME_LONG
	trydomoveeffectsbeforemoves
	return

BattleScript_MoveEffectPainSplit::
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_IGNORE
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
	printstring STRINGID_SHAREDPAIN
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectHealBell::
	healpartystatus
	waitstate
	printfromtable gPartyStatusHealStringIds
	waitmessage B_WAIT_TIME_LONG
	jumpifblockedbysoundproof BS_ATTACKER_PARTNER, BattleScript_HealBellSoundproof
	goto BattleScript_PartyHealEnd
BattleScript_HealBellSoundproof::
	jumpifbyte CMP_NO_COMMON_BITS, cMULTISTRING_CHOOSER, B_MSG_BELL_SOUNDPROOF_ATTACKER, BattleScript_CheckHealBellMon2Unaffected
	printstring STRINGID_ITDOESNTAFFECTSCR
	waitmessage B_WAIT_TIME_LONG
BattleScript_CheckHealBellMon2Unaffected::
	jumpifbyte CMP_NO_COMMON_BITS, cMULTISTRING_CHOOSER, B_MSG_BELL_SOUNDPROOF_PARTNER, BattleScript_PartyHealEnd
	printstring STRINGID_ITDOESNTAFFECTSCR
	waitmessage B_WAIT_TIME_LONG
BattleScript_PartyHealEnd::
	updatestatusicon BS_ATTACKER_WITH_PARTNER
	waitstate
	return

BattleScript_MoveEffectAromatherapy::
	healpartystatus
	waitstate
	printfromtable gPartyStatusHealStringIds
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_ATTACKER_WITH_PARTNER
	waitstate
	return

BattleScript_Curse::
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	printstring STRINGID_PKMNLAIDCURSE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_TryDestinyKnotTarget:
	jumpifnoholdeffect BS_ATTACKER, HOLD_EFFECT_DESTINY_KNOT, BattleScript_TryDestinyKnotTargetRet
	call BattleScript_ItemPopUpAttacker
	playanimation BS_ATTACKER, B_ANIM_HELD_ITEM_EFFECT
	waitanimation
	printstring STRINGID_DESTINYKNOTACTIVATES
	destroyitempopup
	tryinfatuating BattleScript_TryDestinyKnotTargetFailed
	volatileanimation BS_TARGET, VOLATILE_INFATUATION
	waitanimation
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_TryDestinyKnotTargetRet
BattleScript_TryDestinyKnotTargetFailed:
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_BUTITFAILED
	waitmessage B_WAIT_TIME_LONG
BattleScript_TryDestinyKnotTargetRet:
	return

BattleScript_TryDestinyKnotAttacker:
	jumpifnoholdeffect BS_TARGET, HOLD_EFFECT_DESTINY_KNOT, BattleScript_TryDestinyKnotTargetRet
	call BattleScript_ItemPopUpTarget
	playanimation BS_TARGET, B_ANIM_HELD_ITEM_EFFECT
	waitanimation
	swapattackerwithtarget
	printstring STRINGID_DESTINYKNOTACTIVATES
	destroyitempopup
	tryinfatuating BattleScript_SwapTargetAttackerButItFailed
	swapattackerwithtarget
	volatileanimation BS_ATTACKER, VOLATILE_INFATUATION
	waitanimation
	waitmessage B_WAIT_TIME_LONG
	return
BattleScript_SwapTargetAttackerButItFailed:
	swapattackerwithtarget
	goto BattleScript_ButItFailed

BattleScript_MoveEffectAttract::
	volatileanimation BS_EFFECT_BATTLER, VOLATILE_INFATUATION
	waitanimation
	printstring STRINGID_PKMNFELLINLOVE
	waitmessage B_WAIT_TIME_LONG
	call BattleScript_TryDestinyKnotAttacker
	return

BattleScript_BatonPass::
	returntoball BS_ATTACKER, FALSE
	switchoutabilities BS_ATTACKER
	openpartyscreen BS_ATTACKER, BattleScript_ButItFailed
	waitstate
	switchhandleorder BS_ATTACKER, 2
	getswitchedmondata BS_ATTACKER
	switchindataupdate BS_ATTACKER
	hpthresholds BS_ATTACKER
	trytoclearprimalweather
	flushtextbox
	printstring STRINGID_SWITCHINMON
	switchinanim BS_ATTACKER, FALSE, TRUE
	waitstate
	switchineffects BS_ATTACKER
	switchinevents
	return

BattleScript_MegaSolActivatesHealing::
	attackanimation
	waitanimation
	call BattleScript_AbilityPopUp
	pause B_WAIT_TIME_SHORT
	call BattleScript_RestoreHpEffectBattler
	return

BattleScript_MegaSolActivatesTwoTurnMove::
	call BattleScript_AbilityPopUpScripting
	pause B_WAIT_TIME_SHORT
	return

BattleScript_ChillyReceptionMessage::
	printstring STRINGID_PKMNTELLCHILLINGRECEPTIONJOKE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveWeatherChangeRet::
	printfromtable gMoveWeatherChangeStringIds
	waitmessage B_WAIT_TIME_LONG
	call BattleScript_ActivateWeatherAbilities
	return

BattleScript_FailOnPrimalWeather::
	jumpifhalfword CMP_COMMON_BITS, gBattleWeather, B_WEATHER_SUN_PRIMAL, BattleScript_ExtremelyHarshSunlightWasNotLessened
	jumpifhalfword CMP_COMMON_BITS, gBattleWeather, B_WEATHER_RAIN_PRIMAL, BattleScript_NoReliefFromHeavyRain
	jumpifhalfword CMP_COMMON_BITS, gBattleWeather, B_WEATHER_STRONG_WINDS, BattleScript_MysteriousAirCurrentBlowsOn
	return

BattleScript_ExtremelyHarshSunlightWasNotLessened:
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_EXTREMELYHARSHSUNLIGHTWASNOTLESSENED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_NoReliefFromHeavyRain:
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_NORELIEFROMHEAVYRAIN
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MysteriousAirCurrentBlowsOn:
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_MYSTERIOUSAIRCURRENTBLOWSON
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_BlockedByPrimalWeather::
	call BattleScript_AbilityPopUp
	jumpifhalfword CMP_COMMON_BITS, gBattleWeather, B_WEATHER_SUN_PRIMAL, BattleScript_ExtremelyHarshSunlightWasNotLessened
	jumpifhalfword CMP_COMMON_BITS, gBattleWeather, B_WEATHER_RAIN_PRIMAL, BattleScript_NoReliefFromHeavyRain
	jumpifhalfword CMP_COMMON_BITS, gBattleWeather, B_WEATHER_STRONG_WINDS, BattleScript_MysteriousAirCurrentBlowsOn
	return

BattleScript_BlockedByOverworldWeather::
	call BattleScript_AbilityPopUp
	waitmessage B_WAIT_TIME_SHORT
    printstring STRINGID_BUTITFAILED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ForseeFutureSight::
	attackanimation
	waitanimation
	printfromtable gFutureMoveUsedStringIds
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_Teleport::
	printstring STRINGID_PKMNFLEDFROMBATTLE
	waitmessage B_WAIT_TIME_LONG
	setteleportoutcome BS_ATTACKER
	goto BattleScript_MoveEnd

BattleScript_BeatUpAttackMessage::
	printstring STRINGID_PKMNATTACK
	return

BattleScript_AlreadyAtFullHp::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNHPFULL
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_EffBattlerAtFullHp::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_EFFBATTLERHPFULL
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ButItFailed::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_BUTITFAILED
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_NotAffectedAbilityPopUp::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_ITDOESNTAFFECTEFF
	waitmessage B_WAIT_TIME_LONG
    return

BattleScript_Stockpile::
	attackanimation
	waitanimation
	printstring STRINGID_PKMNSTOCKPILED
	waitmessage B_WAIT_TIME_LONG
    return

BattleScript_MoveEffectStockpileWoreOff::
	trybattlerstatchange BS_ATTACKER, STAT_CHANGE_CERTAIN
	printstring STRINGID_STOCKPILEDEFFECTWOREOFF
	waitmessage B_WAIT_TIME_SHORT
	return

BattleScript_AlreadyBurned::
	setalreadystatusedmoveattempt
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNALREADYHASBURN
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_FocusPunchLostFocus::
	printstring STRINGID_PKMNLOSTFOCUS
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

@ TO-DO: The battle messages from this should come after the move has resolved
BattleScript_BreakScreens::
	playmoveanimation MOVE_NONE @use current move
	waitanimation
BattleScript_BreakScreensRetReflect:
	jumpifbyte CMP_BITMASK, cMULTISTRING_CHOOSER, B_MSG_BREAK_REFLECT, BattleScript_BreakReflect
BattleScript_BreakScreensRetLightScreen:
	jumpifbyte CMP_BITMASK, cMULTISTRING_CHOOSER, B_MSG_BREAK_LIGHT_SCREEN, BattleScript_BreakLightScreen
BattleScript_BreakScreensRetAuroraVeil:
	jumpifbyte CMP_BITMASK, cMULTISTRING_CHOOSER, B_MSG_BREAK_AURORA_VEIL, BattleScript_BreakAuroraVeil
BattleScript_BreakScreensRetFinish:
	return

BattleScript_BreakReflect:
	printstring STRINGID_REFLECTWOREOFF
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_BreakScreensRetLightScreen
BattleScript_BreakLightScreen:
	printstring STRINGID_LIGHTSCREENWOREOFF
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_BreakScreensRetAuroraVeil
BattleScript_BreakAuroraVeil:
	printstring STRINGID_AURORAVEILWOREOFF
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_BreakScreensRetFinish

BattleScript_StealStats::
	playmoveanimation MOVE_SPECTRAL_THIEF
	waitanimation
	printstring STRINGID_SPECTRALTHIEFSTEAL
	waitmessage B_WAIT_TIME_LONG
	trybattlerstatchange BS_ATTACKER, STAT_CHANGE_NO_FLAGS
	flushtextbox
	return

BattleScript_PrintAbilityMadeIneffectiveRet::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNSXMADEITINEFFECTIVE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_PrintAbilityMadeIneffective::
	call BattleScript_PrintAbilityMadeIneffectiveRet
	goto BattleScript_MoveEnd

BattleScript_MoveEffectRefresh::
	printsavedstring BS_EFFECT_BATTLER
	updatestatusicon BS_EFFECT_BATTLER
	return

BattleScript_FaintBattler::
	dofainteffectsblock
	return

BattleScript_GiveExp::
	setbyte sGIVEEXP_STATE, 0
	getexp BS_TARGET
	end

BattleScript_HandleFaintedMon::
	setbyte sSHIFT_SWITCHED, 0
	checkteamslost BattleScript_HandleFaintedMonMultiple
	jumpifbyte CMP_NOT_EQUAL, gBattleOutcome, 0, BattleScript_FaintedMonEnd
	jumpifbattletype BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE, BattleScript_FaintedMonTryChoose
	jumpifword CMP_NO_COMMON_BITS, gHitMarker, HITMARKER_PLAYER_FAINTED, BattleScript_FaintedMonTryChoose
@ Yes/No for sending out a new Pokémon if one is defeated in a wild battle
	printstring STRINGID_USENEXTPKMN
	setbyte gBattleCommunication, 0
	yesnobox
	jumpifbyte CMP_EQUAL, gBattleCommunication + 1, 0, BattleScript_FaintedMonTryChoose
@ Player said no, try to run
	jumpifplayerran BattleScript_FaintedMonEnd
	printstring STRINGID_CANTESCAPE2
BattleScript_FaintedMonTryChoose:
	openpartyscreen BS_FAINTED, BattleScript_FaintedMonEnd
	switchhandleorder BS_FAINTED, 2
	jumpifnotbattletype BATTLE_TYPE_TRAINER, BattleScript_FaintedMonSendOutNew
	jumpifbattletype BATTLE_TYPE_LINK, BattleScript_FaintedMonSendOutNew
	jumpifbattletype BATTLE_TYPE_DOUBLE, BattleScript_FaintedMonSendOutNew
	jumpifword CMP_COMMON_BITS, gHitMarker, HITMARKER_PLAYER_FAINTED, BattleScript_FaintedMonSendOutNew
	jumpifbyte CMP_EQUAL, sBATTLE_STYLE, OPTIONS_BATTLE_STYLE_SET, BattleScript_FaintedMonSendOutNew
	jumpifcantswitch BS_PLAYER1, BattleScript_FaintedMonSendOutNew
	setbyte sILLUSION_NICK_HACK, 1
@ Yes/No for sending out a new Pokémon when the opponent is switching
	printstring STRINGID_ENEMYABOUTTOSWITCHPKMN
	setbyte gBattleCommunication, 0
	yesnobox
	jumpifbyte CMP_EQUAL, gBattleCommunication + 1, 1, BattleScript_FaintedMonSendOutNew
@ Player said yes, go to party screen (note optional flag, player may exit the menu instead)
	setatktoplayer0
	openpartyscreen BS_ATTACKER | PARTY_SCREEN_OPTIONAL, BattleScript_FaintedMonSendOutNew
	switchhandleorder BS_ATTACKER, 2
	jumpifbyte CMP_EQUAL, gBattleCommunication, PARTY_SIZE, BattleScript_FaintedMonSendOutNew
@ Switch Pokémon before opponent
	atknameinbuff1
	resetswitchinabilitybits
	hpthresholds2 BS_ATTACKER
	printstring STRINGID_RETURNMON
	switchoutabilities BS_ATTACKER
	waitstate
	returnatktoball
	waitstate
	drawpartystatussummary BS_ATTACKER
	getswitchedmondata BS_ATTACKER
	switchindataupdate BS_ATTACKER
	hpthresholds BS_ATTACKER
	trytoclearprimalweather
	flushtextbox
	printstring STRINGID_SWITCHINMON
	hidepartystatussummary BS_ATTACKER
	switchinanim BS_ATTACKER, FALSE, FALSE
	waitstate
	setbyte sSHIFT_SWITCHED, 1
BattleScript_FaintedMonSendOutNew:
	drawpartystatussummary BS_FAINTED
	getswitchedmondata BS_FAINTED
	switchindataupdate BS_FAINTED
	hpthresholds BS_FAINTED
	trytoclearprimalweather
	flushtextbox
	printstring STRINGID_SWITCHINMON
	hidepartystatussummary BS_FAINTED
	switchinanim BS_FAINTED, FALSE, FALSE
	waitstate
	resetplayerfainted
	trytrainerslidemsglaston BS_FAINTED
	jumpifbytenotequal sSHIFT_SWITCHED, sZero, BattleScript_FaintedMonShiftSwitched
BattleScript_FaintedMonSendOutNewEnd:
	switchineffects BS_FAINTED
	switchinevents
	jumpifbattletype BATTLE_TYPE_DOUBLE, BattleScript_FaintedMonEnd
	cancelallactions
BattleScript_FaintedMonEnd::
	end
BattleScript_FaintedMonShiftSwitched:
	copybyte sSAVED_BATTLER, gBattlerTarget
	switchineffects BS_ATTACKER
	switchinevents
	resetsentmonsvalue
	copybyte gBattlerTarget, sSAVED_BATTLER
	goto BattleScript_FaintedMonSendOutNewEnd

BattleScript_HandleFaintedMonMultiple::
	openpartyscreen BS_FAINTED_MULTIPLE_1, BattleScript_HandleFaintedMonMultipleStart
BattleScript_HandleFaintedMonMultipleStart::
	switchhandleorder BS_FAINTED, 0
	openpartyscreen BS_FAINTED_MULTIPLE_2, BattleScript_HandleFaintedMonMultipleEnd
	switchhandleorder BS_FAINTED, 0
BattleScript_HandleFaintedMonLoop::
	switchhandleorder BS_FAINTED, 3
	drawpartystatussummary BS_FAINTED
	getswitchedmondata BS_FAINTED
	switchindataupdate BS_FAINTED
	hpthresholds BS_FAINTED
	trytoclearprimalweather
	flushtextbox
	printstring STRINGID_SWITCHINMON
	hidepartystatussummary BS_FAINTED
	switchinanim BS_FAINTED, FALSE, FALSE
	waitstate
	trytrainerslidemsglaston BS_FAINTED
	switchineffects BS_FAINTED_MULTIPLE_1
	jumpifbytenotequal gBattlerFainted, gBattlersCount, BattleScript_HandleFaintedMonLoop
	setbyte gBattlerFainted, 0
BattleScript_HandleFaintedMonMultipleEnd::
	switchinevents
	trytrainerslidemsglaston BS_FAINTED_MULTIPLE_2
	trytrainerslidemsglaston BS_FAINTED_MULTIPLE_1
	end

BattleScript_FirstTurnSwitchInEvents::
	switchinevents
	end3

BattleScript_EndTurnEvents::
	endturnevents
	end

BattleScript_LocalTrainerBattleWon::
	jumpifbattletype BATTLE_TYPE_DRAFT_HOUSE, BattleScript_DraftHouseWinner
	jumpifbattletype BATTLE_TYPE_TWO_OPPONENTS, BattleScript_LocalTwoTrainersDefeated
	printstring STRINGID_PLAYERDEFEATEDTRAINER1
	goto BattleScript_LocalBattleWonLoseTexts
BattleScript_LocalTwoTrainersDefeated::
	printstring STRINGID_TWOENEMIESDEFEATED
BattleScript_LocalBattleWonLoseTexts::
	trainerslidein BS_OPPONENT1
	waitstate
	printstring STRINGID_TRAINER1LOSETEXT
	jumpifnotbattletype BATTLE_TYPE_TWO_OPPONENTS, BattleScript_LocalBattleWonReward
	trainerslideout BS_OPPONENT1
	waitstate
	trainerslidein BS_OPPONENT2
	waitstate
	printstring STRINGID_TRAINER2LOSETEXT
BattleScript_LocalBattleWonReward::
	getmoneyreward
	printstring STRINGID_PLAYERGOTMONEY
	waitmessage B_WAIT_TIME_LONG
BattleScript_PayDayMoneyAndPickUpItems::
	givepaydaymoney
	pickup
	end

BattleScript_RivalBattleLost::
	jumpifhasnohp BS_ATTACKER, BattleScript_RivalBattleLostSkipMonRecall
	printstring STRINGID_TRAINER1MON1COMEBACK
	waitmessage B_WAIT_TIME_LONG
	returnatktoball
	waitstate
BattleScript_RivalBattleLostSkipMonRecall::
	trainerslidein BS_ATTACKER
	waitstate
	printstring STRINGID_TRAINER1WINTEXT
	jumpifbyte CMP_EQUAL, cMULTISTRING_CHOOSER, 2, BattleScript_LocalBattleLostPrintWhiteOut
	end

BattleScript_LocalBattleLost::
	jumpifbyte CMP_NOT_EQUAL, cMULTISTRING_CHOOSER, 0, BattleScript_RivalBattleLost
	jumpifnowhiteout BattleScript_LocalBattleLostEnd_
	jumpifbattletype BATTLE_TYPE_INGAME_PARTNER, BattleScript_LocalBattleLostPrintWhiteOut
BattleScript_LocalBattleLostPrintWhiteOut::
	getmoneyreward
	printstring STRINGID_PLAYERWHITEOUT
	waitmessage B_WAIT_TIME_LONG
.if B_WHITEOUT_MONEY >= GEN_4
	jumpifbattletype BATTLE_TYPE_TRAINER, BattleScript_LocalBattleLostEnd
	printstring STRINGID_PLAYERWHITEOUT2_WILD
	waitmessage B_WAIT_TIME_LONG
	printstring STRINGID_PLAYERWHITEOUT3
	waitmessage B_WAIT_TIME_LONG
	end
BattleScript_LocalBattleLostEnd::
	printstring STRINGID_PLAYERWHITEOUT2_TRAINER
	waitmessage B_WAIT_TIME_LONG
	printstring STRINGID_PLAYERWHITEOUT3
	waitmessage B_WAIT_TIME_LONG
	end
.else
	printstring STRINGID_PLAYERWHITEOUT3
	waitmessage B_WAIT_TIME_LONG
BattleScript_LocalBattleLostEnd::
	end
.endif

BattleScript_LocalBattleLostPrintTrainersWinText::
	jumpifnotbattletype BATTLE_TYPE_TRAINER, BattleScript_LocalBattleLostPrintWhiteOut
	returnopponentmon1toball
	waitstate
	returnopponentmon2toball
	waitstate
	trainerslidein BS_OPPONENT1
	waitstate
	printstring STRINGID_TRAINER1WINTEXT
	jumpifnotbattletype BATTLE_TYPE_TWO_OPPONENTS, BattleScript_LocalBattleLostEnd_
BattleScript_LocalBattleLostDoTrainer2WinText::
	trainerslideout BS_OPPONENT1
	waitstate
	trainerslidein BS_OPPONENT2
	waitstate
	printstring STRINGID_TRAINER2WINTEXT
BattleScript_LocalBattleLostEnd_::
	end

BattleScript_DraftHouseWinner::
	printstring STRINGID_DRAFTHOUSEWINNER
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_LinkBattleWonOrLost::
	printstring STRINGID_BATTLEEND
	waitmessage B_WAIT_TIME_LONG
	endlinkbattle
BattleScript_LinkBattleWonOrLostWaitEnd::
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_SmokeBallEscape::
	playanimation BS_ATTACKER, B_ANIM_SMOKEBALL_ESCAPE
	printstring STRINGID_PKMNFLEDUSINGITS
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_RanAwayUsingMonAbility::
	call BattleScript_AbilityPopUp
	printstring STRINGID_GOTAWAYSAFELY
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_GotAwaySafely::
	printstring STRINGID_GOTAWAYSAFELY
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_WildMonFled::
	printstring STRINGID_WILDPKMNFLED
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_PrintCantRunFromTrainer::
	printstring STRINGID_NORUNNINGFROMTRAINERS
	end

BattleScript_PrintFailedToRunString::
	printfromtable gNoEscapeStringIds
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_PrintCantEscapeFromBattle::
	printselectionstringfromtable gNoEscapeStringIds
	endselectionscript

BattleScript_PrintFullBox::
	printselectionstring STRINGID_BOXISFULL
	endselectionscript

BattleScript_ActionSwitch::
	hpthresholds2 BS_ATTACKER
	printstring STRINGID_RETURNMON
	jumpifnopursuitswitchdmg BattleScript_DoSwitchOut
	end

BattleScript_DoSwitchOut::
	waitstate
	returnatktoball
	waitstate
	switchoutabilities BS_ATTACKER
	drawpartystatussummary BS_ATTACKER
	switchhandleorder BS_ATTACKER, 1
	getswitchedmondata BS_ATTACKER
	switchindataupdate BS_ATTACKER
	hpthresholds BS_ATTACKER
	trytoclearprimalweather
	flushtextbox
	printstring STRINGID_SWITCHINMON
	hidepartystatussummary BS_ATTACKER
	switchinanim BS_ATTACKER, FALSE, FALSE
	waitstate
	switchineffects BS_ATTACKER
	switchinevents
	moveendcase MOVEEND_STATUS_IMMUNITY_ABILITIES_ALLIED_SIDE
	moveendcase MOVEEND_STATUS_IMMUNITY_ABILITIES_OPPOSING_SIDE
	end

BattleScript_PauseShort::
	pause B_WAIT_TIME_SHORT
	return

BattleScript_PauseLong::
	pause B_WAIT_TIME_LONG
	return

BattleScript_LevelUp::
	fanfare MUS_LEVEL_UP
	printstring STRINGID_PKMNGREWTOLV
	setbyte sLVLBOX_STATE, 0
	drawlvlupbox
	handlelearnnewmove BattleScript_LearnedNewMove, BattleScript_LearnMoveReturn, TRUE
	goto BattleScript_AskToLearnMove
BattleScript_TryLearnMoveLoop::
	handlelearnnewmove BattleScript_LearnedNewMove, BattleScript_LearnMoveReturn, FALSE
BattleScript_AskToLearnMove::
	buffermovetolearn
	printstring STRINGID_TRYTOLEARNMOVE1
	printstring STRINGID_TRYTOLEARNMOVE2
	printstring STRINGID_TRYTOLEARNMOVE3
	waitstate
	setbyte sLEARNMOVE_STATE, 0
	yesnoboxlearnmove BattleScript_ForgotAndLearnedNewMove
.if P_ASK_MOVE_CONFIRMATION == TRUE
	printstring STRINGID_STOPLEARNINGMOVE
	waitstate
	setbyte sLEARNMOVE_STATE, 0
	yesnoboxstoplearningmove BattleScript_AskToLearnMove
.endif
	printstring STRINGID_DIDNOTLEARNMOVE
	goto BattleScript_TryLearnMoveLoop
BattleScript_ForgotAndLearnedNewMove::
	printstring STRINGID_123POOF
	printstring STRINGID_PKMNFORGOTMOVE
	printstring STRINGID_ANDELLIPSIS
BattleScript_LearnedNewMove::
	buffermovetolearn
	fanfare MUS_LEVEL_UP
	printstring STRINGID_PKMNLEARNEDMOVE
	waitmessage B_WAIT_TIME_LONG
	updatechoicemoveonlvlup
	goto BattleScript_TryLearnMoveLoop
BattleScript_LearnMoveReturn::
	return

BattleScript_WeatherAbilityActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	jumpifability BS_SCRIPTING, ABILITY_SAND_SPIT, BattleScript_SandSpitActivates
	jumpifability BS_SCRIPTING, ABILITY_DUST_TO_DUST, BattleScript_SandSpitActivates
	printfromtable gAbilityWeatherChangeStringId
BattleScript_WeatherAbilityActivatesContinue:
	waitstate
	playanimation_var BS_BATTLER_0, sB_ANIM_ARG1
	call BattleScript_ActivateWeatherAbilities
	return

BattleScript_SandSpitActivates::
	printstring STRINGID_ASANDSTORMKICKEDUP
	goto BattleScript_WeatherAbilityActivatesContinue

BattleScript_OrichalcumPulseActivates::
	pause B_WAIT_TIME_SHORT
	copybyte sSAVED_BATTLER, sBATTLER
	call BattleScript_AbilityPopUp
	printfromtable gAbilityWeatherChangeStringId
	waitstate
	playanimation_var BS_BATTLER_0, sB_ANIM_ARG1
	call BattleScript_ActivateWeatherAbilities
	copybyte sBATTLER, sSAVED_BATTLER
	printstring STRINGID_ORICHALCUMPULSEACTIVATES
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_OrichalcumPulseActivatesInSun::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_ORICHALCUMPULSEACTIVATESINSUN
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_WeatherContinues::
	printfromtable gWeatherTurnStringIds
	waitmessage B_WAIT_TIME_LONG
	playanimation_var BS_ATTACKER, sB_ANIM_ARG1
	setbyte gBattleCommunication, 0
	call BattleScript_ActivateWeatherAbilities
	return

BattleScript_WeatherFaded::
	printfromtable gWeatherEndsStringIds
	waitmessage B_WAIT_TIME_LONG
	call BattleScript_ActivateWeatherAbilities
	return

BattleScript_DamagingWeather::
	printfromtable gSandStormHailDmgStringIds
	waitmessage B_WAIT_TIME_LONG
	effectivenesssound
	hitanimation BS_ATTACKER
	goto BattleScript_DoTurnDmg

BattleScript_FogEnded::
	printstring STRINGID_FOGLIFTED
	waitmessage B_WAIT_TIME_LONG
	call BattleScript_ActivateWeatherAbilities
	return

BattleScript_IceBodyHeal::
	call BattleScript_AbilityPopUp
	playanimation BS_ATTACKER, B_ANIM_SIMPLE_HEAL
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	printstring STRINGID_ICEBODYHPGAIN
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_OverworldStatusStarts::
	printfromtable gStartingStatusStringIds
	waitmessage B_WAIT_TIME_LONG
	playanimation_var BS_ATTACKER, sB_ANIM_ARG1
	call BattleScript_OverworldStatusStarts_TryActivations
	end3

BattleScript_OverworldStatusStarts_TryActivations:
	jumpifbyte CMP_EQUAL, cMULTISTRING_CHOOSER, B_MSG_SET_TRICK_ROOM, BattleScript_TryRoomServiceLoop
	jumpifbyte CMP_EQUAL, cMULTISTRING_CHOOSER, B_MSG_SET_TAILWIND, BattleScript_TryTailwindAbilitiesLoop
	return

BattleScript_OverworldWeatherStarts::
	printfromtable gWeatherStartsStringIds
	waitmessage B_WAIT_TIME_LONG
	playanimation_var BS_BATTLER_0, sB_ANIM_ARG1
	call BattleScript_ActivateWeatherAbilities
	end3

BattleScript_OverworldSSWeatherStarts::
	printfromtable gMoveWeatherChangeStringIds
	waitmessage B_WAIT_TIME_LONG
	playanimation_var BS_BATTLER_0, sB_ANIM_ARG1
	call BattleScript_ActivateWeatherAbilities
	end3

BattleScript_OverworldTerrain::
	printfromtable gTerrainStartsStringIds
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_BATTLER_0, B_ANIM_RESTORE_BG
	call BattleScript_ActivateTerrainEffects
	end3

BattleScript_OverworldHazard::
	printfromtable gStartingStatusStringIds
	waitmessage B_WAIT_TIME_LONG
	end3

BattleScript_SideStatusWoreOff::
    saveattacker
    copybyte gBattlerAttacker, sBATTLER
	printstring STRINGID_PKMNSXWOREOFF
	restoreattacker
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_LuckyChantEnds::
	printstring STRINGID_LUCKYCHANTENDS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_TailwindEnds::
	printstring STRINGID_TAILWINDENDS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_TrickRoomEnds::
	printstring STRINGID_TRICKROOMENDS
	waitmessage B_WAIT_TIME_LONG
	savetarget
	setbyte gBattlerTarget, 0
BattleScript_TrickRoomEnds_TryEnigmaCode:
	callnative BS_TryEnigmaCodeBoost
	.4byte BattleScript_TrickRoomEnds_NextBattler
	call BattleScript_AbilityPopUp
	trybattlerstatchange BS_TARGET, STAT_CHANGE_NO_FLAGS
BattleScript_TrickRoomEnds_NextBattler:
	addbyte gBattlerTarget, 1
	jumpifbytenotequal gBattlerTarget, gBattlersCount, BattleScript_TrickRoomEnds_TryEnigmaCode
	restoretarget
	return

BattleScript_WonderRoomEnds::
	printstring STRINGID_WONDERROOMENDS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MagicRoomEnds::
	printstring STRINGID_MAGICROOMENDS
	waitmessage B_WAIT_TIME_LONG
	savebattlerorderindex
	setbyte gBattlerOrderIndex, 0
	sortbattlers
BattleScript_MagicRoomHealingItemsLoop:
	copyarraywithindex gBattlerAttacker, gBattlersBySpeed, gBattlerOrderIndex, 1
	tryactivateitem BS_ATTACKER, ACTIVATION_ON_USABLE_AGAIN
	addbyte gBattlerOrderIndex, 1
	jumpifbytenotequal gBattlerOrderIndex, gBattlersCount, BattleScript_MagicRoomHealingItemsLoop
	restorebattlerorderindex
	return

BattleScript_TerrainEnds::
	printfromtable gTerrainStringIds
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_SCRIPTING, B_ANIM_RESTORE_BG
	tryboosterenergy ON_TERRAIN
	return

BattleScript_MudSportEnds::
	printstring STRINGID_MUDSPORTENDS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_WaterSportEnds::
	printstring STRINGID_WATERSPORTENDS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_GravityEnds::
	printstring STRINGID_GRAVITYENDS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SafeguardProtectedRet::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNUSEDSAFEGUARD
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SafeguardProtected::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNUSEDSAFEGUARD
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_SafeguardEnds::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNSAFEGUARDEXPIRED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_LeechSeedTurnDrainLiquidOoze::
	call BattleScript_LeechSeedTurnDrain
	call BattleScript_AbilityPopUp
	copybyte gEffectBattler, gBattlerAttacker @gEffectBattler is overwritten so general usage not possible
	jumpifability BS_EFFECT_BATTLER, ABILITY_MAGIC_GUARD, BattleScript_LeechSeedTurnDrainHealBlockRet
	goto BattleScript_LeechSeedTurnDrainGainHp

BattleScript_LeechSeedTurnDrainHealBlock::
	call BattleScript_LeechSeedTurnDrain
BattleScript_LeechSeedTurnDrainHealBlockRet:
	return

BattleScript_LeechSeedTurnDrainRecovery::
	call BattleScript_LeechSeedTurnDrain
BattleScript_LeechSeedTurnDrainGainHp:
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	copybyte gEffectBattler, gBattlerAttacker @gEffectBattler is overwritten so general usage not possible
	printfromtable gLeechSeedStringIds
	waitmessage B_WAIT_TIME_LONG
	tryfaintmon BS_ATTACKER
	return

BattleScript_LeechSeedTurnDrain:
	playanimation BS_SCRIPTING, B_ANIM_LEECH_SEED_DRAIN, sB_ANIM_ARG1
	healthbarupdate BS_SCRIPTING
	datahpupdate BS_SCRIPTING, ASSURANCE_DOUBLE
	tryfaintmon BS_SCRIPTING
	tryactivateitem BS_SCRIPTING, ACTIVATION_ON_HP_THRESHOLD
	return

BattleScript_BideStoringEnergy::
	printstring STRINGID_PKMNSTORINGENERGY
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_BideAttack::
	printstring STRINGID_PKMNUNLEASHEDENERGY
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_BideNoEnergyToAttack::
	printstring STRINGID_PKMNUNLEASHEDENERGY
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_ButItFailed

BattleScript_RoarSuccessSwitch::
	call BattleScript_RoarSuccessRet
	getswitchedmondata BS_EFFECT_BATTLER
	switchindataupdate BS_EFFECT_BATTLER
	trytoclearprimalweather
	flushtextbox
	savetarget @ for some reason switchinanim changes target value
	switchinanim BS_EFFECT_BATTLER, FALSE, FALSE
	waitstate
	printstring STRINGID_PKMNWASDRAGGEDOUT
	switchineffects BS_EFFECT_BATTLER
	switchinevents
	restoretarget
	setbyte sSWITCH_CASE, B_SWITCH_NORMAL
	return

BattleScript_RoarSuccessEndBattle::
	call BattleScript_RoarSuccessRet
	setbyte sSWITCH_CASE, B_SWITCH_NORMAL
	setteleportoutcome BS_ATTACKER
	finishaction

BattleScript_RoarSuccessRet:
	jumpifbyte CMP_EQUAL, sSWITCH_CASE, B_SWITCH_HIT, BattleScript_RoarSuccessRet_Ret
	jumpifbyte CMP_EQUAL, sSWITCH_CASE, B_SWITCH_RED_CARD, BattleScript_RoarSuccessRet_Ret
	attackanimation
	waitanimation
BattleScript_RoarSuccessRet_Ret:
	returntoball BS_EFFECT_BATTLER, FALSE
	waitstate
	switchoutabilities BS_EFFECT_BATTLER
	return

BattleScript_MistProtected::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNPROTECTEDBYMIST
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_RageIsBuilding::
	trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_NO_FLAGS
	printstring STRINGID_PKMNRAGEBUILDING
	waitmessage B_WAIT_TIME_LONG
BattleScript_RageIsBuildingEnd:
	return

BattleScript_MoveUsedIsDisabled::
	printstring STRINGID_PKMNMOVEISDISABLED
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_SelectingDisabledMove::
	printselectionstring STRINGID_PKMNMOVEISDISABLED
	endselectionscript

BattleScript_DisabledNoMore::
	printstring STRINGID_PKMNMOVEDISABLEDNOMORE
	waitmessage B_WAIT_TIME_LONG
	return


BattleScript_EncoredMove::
	printselectionstring STRINGID_PKMNGOTENCOREDMOVE
	endselectionscript


BattleScript_EncoredNoMore::
	printstring STRINGID_PKMNENCOREENDED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_DestinyBondTakesLife::
	printstring STRINGID_PKMNTOOKFOE
	waitmessage B_WAIT_TIME_LONG
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	tryfaintmon BS_ATTACKER
	return

BattleScript_DmgHazardsOnBattler::
	healthbarupdate BS_SCRIPTING
	datahpupdate BS_SCRIPTING, ASSURANCE_DOUBLE
	call BattleScript_PrintHurtByDmgHazards
	tryfaintmon BS_SCRIPTING
	return

BattleScript_PrintHurtByDmgHazards::
	printfromtable gDmgHazardsStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ToxicSpikesAbsorbed::
	printstring STRINGID_TOXICSPIKESABSORBED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ToxicSpikesPoisoned::
	printstring STRINGID_TOXICSPIKESPOISONED
	waitmessage B_WAIT_TIME_LONG
	statusanimation BS_SCRIPTING
	updatestatusicon BS_SCRIPTING
	waitstate
	return

BattleScript_ToxicSpikesBadlyPoisoned::
	printstring STRINGID_TOXICSPIKESBADLYPOISONED
	waitmessage B_WAIT_TIME_LONG
	statusanimation BS_SCRIPTING
	updatestatusicon BS_SCRIPTING
	waitstate
	return

BattleScript_StickyWebOnSwitchIn::
	setbyte sSTICKY_WEB_STAT_DROP, 1
	printstring STRINGID_STICKYWEBSWITCHIN
	trybattlerstatchange BS_EFFECT_BATTLER, STAT_CHANGE_STICKY_WEB
	setbyte sSTICKY_WEB_STAT_DROP, 0
	return

BattleScript_PerishSongTakesLife::
	printstring STRINGID_PKMNPERISHCOUNTFELL
	waitmessage B_WAIT_TIME_LONG
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	tryfaintmon BS_ATTACKER
	return

BattleScript_PerishBodyActivates::
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNSWILLPERISHIN3TURNS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_GulpMissileGorging::
	call BattleScript_AbilityPopUp
	handleformchange BS_TARGET, 0
	playanimation BS_TARGET, B_ANIM_FORM_CHANGE_INSTANT
	waitanimation
	playanimation BS_ATTACKER, B_ANIM_GULP_MISSILE
	waitanimation
	effectivenesssound
	hitanimation BS_ATTACKER
	waitstate
	jumpifability BS_ATTACKER, ABILITY_MAGIC_GUARD, BattleScript_GulpMissileNoDmgGorging
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	jumpiffainted BS_ATTACKER, TRUE, BattleScript_GulpMissileNoSecondEffectGorging
BattleScript_GulpMissileNoDmgGorging:
	seteffectprimary BS_TARGET, BS_ATTACKER, MOVE_EFFECT_PARALYSIS
BattleScript_GulpMissileNoSecondEffectGorging:
	return

BattleScript_GulpMissileGulping::
	call BattleScript_AbilityPopUp
	handleformchange BS_TARGET, 0
	playanimation BS_TARGET, B_ANIM_FORM_CHANGE_INSTANT
	waitanimation
	playanimation BS_ATTACKER, B_ANIM_GULP_MISSILE
	waitanimation
	effectivenesssound
	hitanimation BS_ATTACKER
	waitstate
	jumpifability BS_ATTACKER, ABILITY_MAGIC_GUARD, BattleScript_GulpMissileNoDmgGulping
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	jumpiffainted BS_ATTACKER, TRUE, BattleScript_GulpMissileNoSecondEffectGulping
BattleScript_GulpMissileNoDmgGulping:
	trystatchanges BS_TARGET, STAT_CHANGE_NO_FLAGS
BattleScript_GulpMissileNoSecondEffectGulping:
	return

BattleScript_SeedSowerActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_TERRAINBECOMESGRASSY
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_SCRIPTING, B_ANIM_RESTORE_BG
	call BattleScript_ActivateTerrainEffects
	return

BattleScript_WindPowerActivates::
	call BattleScript_AbilityPopUp
	setvolatile BS_ABILITY_BATTLER, VOLATILE_CHARGE_TIMER, 1
    copybyte gEffectBattler, gBattlerAbility
	printstring STRINGID_BEINGHITCHARGEDPKMNWITHPOWER
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ScrapBrawlerSpikes::
	call BattleScript_AbilityPopUp
	printstring STRINGID_SPIKESSCATTERED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ScrapBrawlerStealthRock::
	call BattleScript_AbilityPopUp
	printstring STRINGID_POINTEDSTONESFLOAT
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_UnbrokenStoneStealthRock::
    call BattleScript_AbilityPopUp
    printstring STRINGID_POINTEDSTONESFLOAT
    waitmessage B_WAIT_TIME_LONG
    restoretarget
    return

BattleScript_UnbrokenStoneConsumesRocks::
    call BattleScript_AbilityPopUp
    printstring STRINGID_UNBROKENSTONECONSUMESROCKS
    waitmessage B_WAIT_TIME_LONG
    destroyabilitypopup
    return

BattleScript_FrozenShrapnelActivates::
	call BattleScript_AbilityPopUp
	printstring STRINGID_FRIGIDSPIKESSCATTERED
	waitmessage B_WAIT_TIME_LONG
	restoretarget
	return

BattleScript_FrigidSpikesOnBattler::
	jumpifability BS_SCRIPTING, ABILITY_MAGIC_GUARD, BattleScript_FrigidSpikesStatus
	healthbarupdate BS_SCRIPTING
	datahpupdate BS_SCRIPTING, ASSURANCE_DOUBLE
	printstring STRINGID_HURTBYFRIGIDSPIKES
	waitmessage B_WAIT_TIME_LONG
	jumpiffainted BS_SCRIPTING, TRUE, BattleScript_FrigidSpikesFaint
BattleScript_FrigidSpikesStatus:
	callnative BS_TryFrigidSpikesFrostbite
	return
BattleScript_FrigidSpikesFaint:
	tryfaintmon BS_SCRIPTING
	return

BattleScript_ToxicDebrisActivates::
	call BattleScript_AbilityPopUp
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_POISONSPIKESSCATTERED
	waitmessage B_WAIT_TIME_LONG
BattleScript_ToxicDebrisRet:
	restoretarget
	restoreattacker
	return

BattleScript_EarthEaterActivates::
	call BattleScript_AbilityPopUp
	pause B_WAIT_TIME_LONG
	tryhealquarterhealth BS_TARGET, BattleScript_EarthEaterRet
	healthbarupdate BS_TARGET
	datahpupdate BS_TARGET, ASSURANCE_DOUBLE
	printstring STRINGID_PKMNREGAINEDHEALTH
	waitmessage B_WAIT_TIME_LONG
BattleScript_EarthEaterRet:
	return

BattleScript_PerishSongCountGoesDown::
	printstring STRINGID_PKMNPERISHCOUNTFELL
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_RapidSpinAway::
	rapidspinfree
	return

BattleScript_WrapFree::
	printstring STRINGID_PKMNGOTFREE
	waitmessage B_WAIT_TIME_LONG
	copybyte gBattlerTarget, sBATTLER
	return

BattleScript_LeechSeedFree::
	printstring STRINGID_PKMNSHEDLEECHSEED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_RemoveHazards::
    saveattacker
    copybyte gBattlerAttacker, sBATTLER
	printfromtable gRemoveHazardsStringIds
	restoreattacker
BattleScript_RemoveHazardsRet:
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MonTookFutureAttack::
	printstring STRINGID_PKMNTOOKATTACK
	waitmessage B_WAIT_TIME_LONG
BattleScript_ContinueFutureAttack::
	futuresighttargetfailure
BattleScript_FutureAttackMoveEnd::
	moveendall
	checkteamslost BattleScript_FutureAttackClearResults
BattleScript_FutureAttackClearResults:
	clearspecialstatuses
	return

BattleScript_NoMovesLeft::
	printselectionstring STRINGID_PKMNHASNOMOVESLEFT
	endselectionscript

BattleScript_SelectingMoveWithNoPP::
	printselectionstring STRINGID_NOPPLEFT
	endselectionscript

BattleScript_NoPPForMove::
	printattackstring
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_BUTNOPPLEFT
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_SelectingTormentedMove::
	printselectionstring STRINGID_PKMNCANTUSEMOVETORMENT
	endselectionscript

BattleScript_MoveUsedIsTormented::
	printstring STRINGID_PKMNCANTUSEMOVETORMENT
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd


BattleScript_SelectingNotAllowedMoveTaunt::
	printselectionstring STRINGID_PKMNCANTUSEMOVETAUNT
	endselectionscript

BattleScript_MoveUsedIsTaunted::
	printstring STRINGID_PKMNCANTUSEMOVETAUNT
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd


BattleScript_SelectingNotAllowedMoveSpikyGrip::
	printselectionstring STRINGID_SPIKYGRIPPREVENTSMOVE
	endselectionscript

BattleScript_MoveUsedIsSpikyGripPrevented::
	printstring STRINGID_SPIKYGRIPPREVENTSMOVE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_SelectingNotAllowedMoveThroatChop::
	printselectionstring STRINGID_PKMNCANTUSEMOVETHROATCHOP
	endselectionscript

BattleScript_MoveUsedIsThroatChopPrevented::
	printstring STRINGID_PKMNCANTUSEMOVETHROATCHOP
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd


BattleScript_ThroatChopEndTurn::
	printstring STRINGID_THROATCHOPENDS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SlowStartEnds::
	pause 5
	copybyte gBattlerAbility, gBattlerAttacker
	call BattleScript_AbilityPopUp
	printstring STRINGID_SLOWSTARTEND
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SelectingNotAllowedMoveGravity::
	printselectionstring STRINGID_GRAVITYPREVENTSUSAGE
	endselectionscript

BattleScript_SelectingNotAllowedStuffCheeks::
	printselectionstring STRINGID_STUFFCHEEKSCANTSELECT
	endselectionscript


BattleScript_SelectingNotAllowedBelch::
	printselectionstring STRINGID_BELCHCANTSELECT
	endselectionscript


BattleScript_MoveUsedGravityPrevents::
	printstring STRINGID_GRAVITYPREVENTSUSAGE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd


BattleScript_SelectingNotAllowedMoveHealBlock::
	printselectionstring STRINGID_HEALBLOCKPREVENTSUSAGE
	endselectionscript

BattleScript_MoveUsedHealBlockPrevents::
	printstring STRINGID_HEALBLOCKPREVENTSUSAGE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_MoveUsedHealBlockPreventsRet::
	printstring STRINGID_HEALBLOCKPREVENTSUSAGE
	waitmessage B_WAIT_TIME_LONG
	return


BattleScript_SelectingNotAllowedCurrentMove::
	printselectionstring STRINGID_CURRENTMOVECANTSELECT
	endselectionscript


BattleScript_WishComesTrue::
	playanimation BS_TARGET, B_ANIM_WISH_HEAL
	printstring STRINGID_PKMNWISHCAMETRUE
	waitmessage B_WAIT_TIME_LONG
	healthbarupdate BS_TARGET
	datahpupdate BS_TARGET, ASSURANCE_DOUBLE
	printstring STRINGID_PKMNREGAINEDHEALTH
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_WishButFullHp::
	printstring STRINGID_PKMNWISHCAMETRUE
	waitmessage B_WAIT_TIME_LONG
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNHPFULL
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_WishButHealBlocked::
	printstring STRINGID_PKMNWISHCAMETRUE
	waitmessage B_WAIT_TIME_LONG
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_HEALBLOCKPREVENTSUSAGE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_IngrainTurnHeal::
	playanimation BS_ATTACKER, B_ANIM_INGRAIN_HEAL
	printstring STRINGID_PKMNABSORBEDNUTRIENTS
BattleScript_TurnHeal:
	waitmessage B_WAIT_TIME_LONG
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	return

BattleScript_AquaRingHeal::
	playanimation BS_ATTACKER, B_ANIM_AQUA_RING_HEAL
	printstring STRINGID_AQUARINGHEAL
	goto BattleScript_TurnHeal

BattleScript_PrintMonIsRooted::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNANCHOREDITSELF
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_KnockedOff::
	playanimation BS_EFFECT_BATTLER, B_ANIM_ITEM_KNOCKOFF
	printstring STRINGID_PKMNKNOCKEDOFF
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveUsedIsImprisoned::
	printstring STRINGID_PKMNCANTUSEMOVESEALED
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_SelectingImprisonedMove::
	printselectionstring STRINGID_PKMNCANTUSEMOVESEALED
	endselectionscript


BattleScript_GrudgeTakesPP::
	printstring STRINGID_PKMNLOSTPPGRUDGE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MagicBounce::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNMOVEBOUNCEDABILITY
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MagicCoat::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNMOVEBOUNCED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MagicCoatPrankster::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNMOVEBOUNCED
	waitmessage B_WAIT_TIME_LONG
	printstring STRINGID_ITDOESNTAFFECT
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_SnatchedMove::
	playanimation BS_ATTACKER, B_ANIM_SNATCH_MOVE
	printstring STRINGID_PKMNSNATCHEDMOVE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_EnduredMsg::
	printstring STRINGID_PKMNENDUREDHIT
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SturdiedMsg::
	pause B_WAIT_TIME_SHORTEST
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNENDUREDHIT
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_OneHitKOMsg::
	printstring STRINGID_ONEHITKO
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectClearSmog::
	printstring STRINGID_RESETSTARGETSSTATLEVELS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_FocusPunchSetUp::
	flushtextbox
	call BattleScript_SwapFromSubstitute
	playanimation BS_SCRIPTING, B_ANIM_FOCUS_PUNCH_SETUP
	call BattleScript_SwapToSubstitute
	printstring STRINGID_PKMNTIGHTENINGFOCUS
	waitmessage B_WAIT_TIME_LONG
	end3

BattleScript_FocusPunchSetUpEncored::
	flushtextbox
	call BattleScript_SwapFromSubstitute
	playanimation BS_SCRIPTING, B_ANIM_FOCUS_PUNCH_SETUP
	call BattleScript_SwapToSubstitute
	printstring STRINGID_PKMNTIGHTENINGFOCUS
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_MegaEvolution::
	flushtextbox
	printstring STRINGID_MEGAEVOREACTING
BattleScript_MegaEvolutionAfterString:
	waitmessage B_WAIT_TIME_LONG
	handleformchange BS_SCRIPTING, 0
	playanimation BS_SCRIPTING, B_ANIM_MEGA_EVOLUTION
	waitanimation
	handleformchange BS_SCRIPTING, 1
	printstring STRINGID_MEGAEVOEVOLVED
	waitmessage B_WAIT_TIME_LONG
	switchinabilities BS_SCRIPTING
	effectsafterformchange
	end3

BattleScript_WishMegaEvolution::
	flushtextbox
	printstring STRINGID_FERVENTWISHREACHED
	goto BattleScript_MegaEvolutionAfterString

BattleScript_PrimalReversion::
	flushtextbox
	handleformchange BS_SCRIPTING, 0
	playanimation BS_SCRIPTING, B_ANIM_PRIMAL_REVERSION
	waitanimation
	handleformchange BS_SCRIPTING, 1
	printstring STRINGID_PKMNREVERTEDTOPRIMAL
	waitmessage B_WAIT_TIME_LONG
	switchinabilities BS_SCRIPTING
	return

BattleScript_PowerConstruct::
	flushtextbox
	printstring STRINGID_POWERCONSTRUCTPRESENCEOFMANY
	waitmessage B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUpScripting
	handleformchange BS_SCRIPTING, 0
	playanimation BS_SCRIPTING, B_ANIM_POWER_CONSTRUCT
	waitanimation
	handleformchange BS_SCRIPTING, 1
	printstring STRINGID_POWERCONSTRUCTTRANSFORM
	waitmessage B_WAIT_TIME_SHORT
	return

BattleScript_BattlerFormChange::
	pause 5
	call BattleScript_AbilityPopUpScripting
	flushtextbox
BattleScript_BattlerFormChangeNoPopup::
	handleformchange BS_SCRIPTING, 0
	playanimation BS_SCRIPTING, B_ANIM_FORM_CHANGE
	waitanimation
	sethword sABILITY_OVERWRITE, 0
BattleScript_BattlerFormChangeFromAfterAnimation::
	handleformchange BS_SCRIPTING, 1
	switchinabilities BS_SCRIPTING
	jumpifability BS_SCRIPTING, ABILITY_DISGUISE, BattleScript_ApplyDisguiseFormChangeHPLoss
	return

BattleScript_ZenMode::
	flushtextbox
	call BattleScript_AbilityPopUpScripting
	handleformchange BS_SCRIPTING, 0
	playanimation BS_SCRIPTING, B_ANIM_FORM_CHANGE
	waitanimation
	handleformchange BS_SCRIPTING, 1
	printfromtable gZenModeStringIds
	waitmessage B_WAIT_TIME_SHORT
	return

BattleScript_BattlerFormChangeDisguise::
	call BattleScript_AbilityPopUp
	pause B_WAIT_TIME_LONG
	handleformchange BS_SCRIPTING, 0
	playanimation BS_SCRIPTING, B_ANIM_FORM_CHANGE_DISGUISE
	waitanimation
	printstring STRINGID_PKMNDISGUISEWASBUSTED
	waitmessage B_WAIT_TIME_SHORT
	call BattleScript_BattlerFormChangeFromAfterAnimation
	return

BattleScript_BattlerFormChangeWithString::
	pause 5
	call BattleScript_AbilityPopUpScripting
	flushtextbox
	handleformchange BS_SCRIPTING, 0
	playanimation BS_SCRIPTING, B_ANIM_FORM_CHANGE
	waitanimation
	handleformchange BS_SCRIPTING, 1
	printstring STRINGID_PKMNTRANSFORMED
	waitmessage B_WAIT_TIME_LONG
	switchinabilities BS_SCRIPTING
	return

BattleScript_AttackerFormChangeMoveEffect::
	waitmessage 1
	handleformchange BS_ATTACKER, 0
	playanimation BS_ATTACKER, B_ANIM_FORM_CHANGE
	waitanimation
	handleformchange BS_ATTACKER, 1
	copybyte sBATTLER, gBattlerAttacker
	printstring STRINGID_PKMNTRANSFORMED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_BallFetch::
	call BattleScript_AbilityPopUp
	printstring STRINGID_FETCHEDPOKEBALL
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_CudChewActivates::
	pause B_WAIT_TIME_SHORTEST
	call BattleScript_AbilityPopUp
	setbyte sBERRY_OVERRIDE, 1 @ override the requirements for eating berries
	consumeberry BS_ATTACKER, FALSE
	setbyte sBERRY_OVERRIDE, 0
	return

BattleScript_ApplyDisguiseFormChangeHPLoss::
	jumpifgenconfiglowerthan CONFIG_B_DISGUISE_HP_LOSS, GEN_8, BattleScript_ApplyDisguiseFormChangeHPLossReturn
	healthbarupdate BS_SCRIPTING
	datahpupdate BS_SCRIPTING, ASSURANCE_DOUBLE
BattleScript_ApplyDisguiseFormChangeHPLossReturn:
	return

BattleScript_TargetFormChangeNoPopup:
	flushtextbox
	handleformchange BS_SCRIPTING, 0
	playanimation BS_SCRIPTING, B_ANIM_FORM_CHANGE
	waitanimation
	call BattleScript_BattlerFormChangeFromAfterAnimation
	return

BattleScript_TargetFormChange::
	pause 5
	call BattleScript_AbilityPopUpTarget
	call BattleScript_TargetFormChangeNoPopup
	return

BattleScript_TargetFormChangeWithString::
	pause 5
	call BattleScript_AbilityPopUpTarget
BattleScript_TargetFormChangeWithStringNoPopup::
	call BattleScript_TargetFormChangeNoPopup
	printstring STRINGID_PKMNTRANSFORMED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_IllusionOffAndTerastallization::
	call BattleScript_IllusionOff
	goto BattleScript_Terastallization

BattleScript_IllusionOff::
	call BattleScript_SwapFromSubstitute
	playanimation BS_SCRIPTING, B_ANIM_ILLUSION_OFF
	waitanimation
	call BattleScript_SwapToSubstitute
	updatenick
	waitstate
	printstring STRINGID_ILLUSIONWOREOFF
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_AnticipationActivates::
	pause 5
	call BattleScript_AbilityPopUp
	printstring STRINGID_ANTICIPATIONACTIVATES
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_AftermathDmg::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUpScripting
	jumpifability BS_ATTACKER, ABILITY_MAGIC_GUARD, BattleScript_AftermathDmgRet
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
BattleScript_AftermathDmgRet:
	return

BattleScript_DampPreventsAftermath::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	pause B_WAIT_TIME_LONG
	copybyte gBattlerAbility, sBATTLER
	call BattleScript_AbilityPopUp
	printstring STRINGID_ITDOESNTAFFECTSCR
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveUsedIsAsleep::
	printstring STRINGID_PKMNFASTASLEEP
	waitmessage B_WAIT_TIME_LONG
	statusanimation BS_ATTACKER
	goto BattleScript_MoveEnd

BattleScript_BeforeSnoreMessage::
	printstring STRINGID_PKMNFASTASLEEP
	waitmessage B_WAIT_TIME_LONG
	statusanimation BS_ATTACKER
	return

BattleScript_MoveUsedWokeUp::
	printfromtable gWokeUpStringIds
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_ATTACKER
	return

BattleScript_MonWokeUpInUproar::
	printstring STRINGID_PKMNWOKEUPINUPROAR
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_EFFECT_BATTLER
	return

BattleScript_NoxiousCloudToxicDamage::
	call BattleScript_AbilityPopUp
	goto BattleScript_PoisonTurnDmg

BattleScript_PoisonTurnDmg::
	printstring STRINGID_PKMNHURTBYPOISON
	waitmessage B_WAIT_TIME_LONG
BattleScript_DoStatusTurnDmg::
	statusanimation BS_ATTACKER
BattleScript_DoTurnDmg:
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	tryfaintmon BS_ATTACKER
	checkteamslost BattleScript_DoTurnDmgEnd
	tryactivateitem BS_ATTACKER, ACTIVATION_ON_HP_THRESHOLD
BattleScript_DoTurnDmgEnd:
	return

BattleScript_PoisonHealActivates::
	copybyte gBattlerAbility, gBattlerAttacker
	call BattleScript_AbilityPopUp
	statusanimation BS_ATTACKER
	playanimation BS_ATTACKER, B_ANIM_SIMPLE_HEAL
	waitanimation
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	return

BattleScript_BurnTurnDmg::
	printstring STRINGID_PKMNHURTBYBURN
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_DoStatusTurnDmg

BattleScript_FrostbiteTurnDmg::
	printstring STRINGID_PKMNHURTBYFROSTBITE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_DoStatusTurnDmg

BattleScript_MoveUsedIsFrozen::
	printstring STRINGID_PKMNISFROZEN
	waitmessage B_WAIT_TIME_LONG
	statusanimation BS_ATTACKER
	goto BattleScript_MoveEnd

BattleScript_BattlerDefrosted::
	printfromtable gGotDefrostedStringIds
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_SCRIPTING
	return

BattleScript_BattlerFrostbiteHealed::
	printfromtable gFrostbiteHealedStringIds
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_SCRIPTING
	return

BattleScript_MoveUsedIsParalyzed::
	printstring STRINGID_PKMNISPARALYZED
	waitmessage B_WAIT_TIME_LONG
	statusanimation BS_ATTACKER
	cancelmultiturnmoves
	goto BattleScript_MoveEnd

BattleScript_PowderMoveNoEffect::
	pause B_WAIT_TIME_SHORT
	jumpiftype BS_SCRIPTING, TYPE_GRASS, BattleScript_PowderMoveNoEffectPrint
	jumpifability BS_SCRIPTING, ABILITY_OVERCOAT, BattleScript_PowderMoveNoEffectOvercoat
	setlastuseditem BS_SCRIPTING
	printstring STRINGID_SAFETYGOGGLESPROTECTED
	goto BattleScript_PowderMoveNoEffectWaitMsg
BattleScript_PowderMoveNoEffectOvercoat:
	call BattleScript_AbilityPopUp
BattleScript_PowderMoveNoEffectPrint:
	printstring STRINGID_ITDOESNTAFFECTSCR
BattleScript_PowderMoveNoEffectWaitMsg:
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveUsedFlinched::
	printstring STRINGID_PKMNFLINCHED
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_MoveUsedFlinchedAndSteadfast::
	printstring STRINGID_PKMNFLINCHED
	waitmessage B_WAIT_TIME_LONG
    call BattleScript_AbilityStatChange
	goto BattleScript_MoveEnd

BattleScript_PrintUproarOverTurns::
	printfromtable gUproarOverTurnStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ThrashConfuses::
	volatileanimation BS_ATTACKER, VOLATILE_CONFUSION
	copybyte sBATTLER, gBattlerAttacker
	printstring STRINGID_PKMNFATIGUECONFUSION
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ConfusionAfterRampage::
	volatileanimation BS_SCRIPTING, VOLATILE_CONFUSION
	printstring STRINGID_PKMNFATIGUECONFUSION
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveUsedIsConfused::
	printstring STRINGID_PKMNISCONFUSED
	waitmessage B_WAIT_TIME_LONG
	volatileanimation BS_ATTACKER, VOLATILE_CONFUSION
	jumpifbyte CMP_EQUAL, cMULTISTRING_CHOOSER, FALSE, BattleScript_MoveUsedIsConfusedRet
BattleScript_DoSelfConfusionDmg::
	cancelmultiturnmoves
	printstring STRINGID_ITHURTCONFUSION
	waitmessage B_WAIT_TIME_LONG
	effectivenesssound
	hitanimation BS_ATTACKER
	waitstate
	tryselfconfusiondmgformchange
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	goto BattleScript_MoveEnd
BattleScript_MoveUsedIsConfusedRet::
	return

BattleScript_MoveUsedPowder::
	pause B_WAIT_TIME_SHORT
	cancelmultiturnmoves
	volatileanimation BS_ATTACKER, VOLATILE_POWDER
	waitanimation
	effectivenesssound
	hitanimation BS_ATTACKER
	waitstate
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	printstring STRINGID_POWDEREXPLODES
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_MoveUsedIsConfusedNoMore::
	printstring STRINGID_PKMNHEALEDCONFUSION
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_PrintPayDayMoneyString::
	printstring STRINGID_PLAYERPICKEDUPMONEY
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_AbyssalEmbraceActivates::
    call BattleScript_AbilityPopUp
    printstring STRINGID_ABYSSALEMBRACETRAPPED
    waitmessage B_WAIT_TIME_LONG
    destroyabilitypopup
    return

BattleScript_AbyssalEmbraceTurnDmg::
    printstring STRINGID_ABYSSALEMBRACEHURT
    waitmessage B_WAIT_TIME_LONG
    goto BattleScript_DoTurnDmg

BattleScript_SpikyGripActivates::
	call BattleScript_AbilityPopUp
	printstring STRINGID_SPIKYGRIPTRAPPED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ScalyScrapperTraps::
	call BattleScript_AbilityPopUp
	printstring STRINGID_SCALYSCRAPPERTRAPPED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ScalyScrapperTurnDmg::
	printstring STRINGID_SCALYSCRAPPERHURT
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_DoTurnDmg

BattleScript_VolcanismErupts::
	call BattleScript_AbilityPopUp
	updatestatusicon BS_ATTACKER
	playmoveanimation MOVE_EXPLOSION
	waitanimation
	printstring STRINGID_VOLCANISMERUPTS
	waitmessage B_WAIT_TIME_LONG
	jumpifability BS_ATTACKER, ABILITY_MAGIC_GUARD, BattleScript_VolcanismEnd
	goto BattleScript_DoTurnDmg
BattleScript_VolcanismEnd:
	return

BattleScript_FloralHealingAlly::
	call BattleScript_AbilityPopUp
	playanimation BS_EFFECT_BATTLER, B_ANIM_SIMPLE_HEAL
	waitanimation
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
	callnative BS_RestoreFloralHealing
	return

BattleScript_SpikyGripTurnDmg::
	printstring STRINGID_SPIKYGRIPHURT
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_DoTurnDmg

BattleScript_BigMeatyClawsBleed::
    call BattleScript_AbilityPopUp
    printstring STRINGID_BLEEDSTART
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_DecapitatorActivates::
	call BattleScript_AbilityPopUp
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_DOUBLE
	return

BattleScript_ScorchingBlastBurn::
	call BattleScript_AbilityPopUp
	callnative BS_ScorchingBlastBurn
	return

BattleScript_BleedTurnDmg::
    printstring STRINGID_BLEEDHURT
    waitmessage B_WAIT_TIME_LONG
    goto BattleScript_DoTurnDmg

BattleScript_AbilityTargetStatChanges::
    call BattleScript_AbilityPopUp
    trystatchanges BS_ATTACKER, STAT_CHANGE_BYPASS_SUBSTITUTE
    return

BattleScript_IChooseYouStats::
    saveattacker
    copybyte gBattlerAttacker, gEffectBattler
    call BattleScript_AbilityPopUp
    trystatchanges BS_ATTACKER, STAT_CHANGE_IGNORE_SELF
    restoreattacker
    return

BattleScript_IChooseYouType::
    call BattleScript_AbilityPopUp
    printstring STRINGID_ICHOOSEYOUTYPE
    waitmessage B_WAIT_TIME_SHORT
    return

BattleScript_IChooseYouDive::
    call BattleScript_AbilityPopUp
    printstring STRINGID_ICHOOSEYOUDIVE
    waitmessage B_WAIT_TIME_SHORT
    return

BattleScript_IChooseYouLove::
    call BattleScript_AbilityPopUp
    volatileanimation BS_EFFECT_BATTLER, VOLATILE_INFATUATION
    printstring STRINGID_PKMNFELLINLOVE
    waitmessage B_WAIT_TIME_SHORT
    return

BattleScript_IChooseYouTimer::
    call BattleScript_AbilityPopUp
    printstring STRINGID_ICHOOSEYOUTIMER
    waitmessage B_WAIT_TIME_SHORT
    return

BattleScript_IChooseYouHeal::
    call BattleScript_AbilityPopUp
    playanimation BS_EFFECT_BATTLER, B_ANIM_HELD_ITEM_EFFECT
    printstring STRINGID_ICHOOSEYOUHEAL
    healthbarupdate BS_EFFECT_BATTLER
    datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
    waitmessage B_WAIT_TIME_SHORT
    return

BattleScript_GentleSoulHeal::
    call BattleScript_AbilityPopUp
    playanimation BS_EFFECT_BATTLER, B_ANIM_SIMPLE_HEAL
    waitanimation
    healthbarupdate BS_EFFECT_BATTLER
    datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
    return

BattleScript_WrapTurnDmg::
	jumpifability BS_ATTACKER, ABILITY_MAGIC_GUARD, BattleScript_DoTurnDmgEnd
	playanimation BS_ATTACKER, B_ANIM_TURN_TRAP, sB_ANIM_ARG1
	printstring STRINGID_PKMNHURTBY
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_DoTurnDmg

BattleScript_WrapEnds::
	printstring STRINGID_PKMNFREEDFROM
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveUsedIsInLove::
	printstring STRINGID_PKMNINLOVE
	waitmessage B_WAIT_TIME_LONG
	volatileanimation BS_ATTACKER, VOLATILE_INFATUATION
	return

BattleScript_MoveUsedIsInLoveCantAttack::
	printstring STRINGID_PKMNIMMOBILIZEDBYLOVE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_NightmareTurnDmg::
	printstring STRINGID_PKMNLOCKEDINNIGHTMARE
	waitmessage B_WAIT_TIME_LONG
	volatileanimation BS_ATTACKER, VOLATILE_NIGHTMARE
	goto BattleScript_DoTurnDmg

BattleScript_CurseTurnDmg::
	printstring STRINGID_PKMNAFFLICTEDBYCURSE
	waitmessage B_WAIT_TIME_LONG
	volatileanimation BS_ATTACKER, VOLATILE_CURSED
	goto BattleScript_DoTurnDmg

BattleScript_BattlerParalyzeHeal::
	printstring STRINGID_PKMNHEALEDPARALYSIS
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_EFFECT_BATTLER
	return

BattleScript_BattlerWokeUp::
	printstring STRINGID_BATTLERWOKEUP
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_EFFECT_BATTLER
	return

BattleScript_BattlerBurnHeal::
	printstring STRINGID_PKMNBURNHEALED
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_EFFECT_BATTLER
	return

BattleScript_BattlerPoisonHealed::
	printstring STRINGID_PKMNHEALEDPOISON
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_EFFECT_BATTLER
	return

BattleScript_MoveEffectSleep::
	statusanimation BS_EFFECT_BATTLER
	printfromtable gFellAsleepStringIds
	waitmessage B_WAIT_TIME_LONG
BattleScript_UpdateEffectStatusIconRet::
	updatestatusicon BS_EFFECT_BATTLER
	waitstate
	trytriggerstatusform
	tryabilityonstatuschange
	tryactivateitem BS_EFFECT_BATTLER, ACTIVATION_ON_STATUS_CHANGE
	flushtextbox
	return

BattleScript_YawnMakesAsleep::
	statusanimation BS_EFFECT_BATTLER
	printstring STRINGID_PKMNFELLASLEEP
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_EFFECT_BATTLER
	waitstate
	tryactivateitem BS_EFFECT_BATTLER, ACTIVATION_ON_STATUS_CHANGE
	jumpfifsemiinvulnerable BS_EFFECT_BATTLER, STATE_SKY_DROP_TARGET, BattleScript_YawnEnd
	makevisible BS_EFFECT_BATTLER
BattleScript_YawnEnd:
	return

BattleScript_EmbargoEndTurn::
	printstring STRINGID_EMBARGOENDS
	waitmessage B_WAIT_TIME_LONG
	tryactivateitem BS_ATTACKER, ACTIVATION_ON_USABLE_AGAIN
	return

BattleScript_TelekinesisEndTurn::
	printstring STRINGID_TELEKINESISENDS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_HealBlockEndTurn::
	printstring STRINGID_HEALBLOCKEDNOMORE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_BufferEndTurn::
	printstring STRINGID_BUFFERENDS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectPoison::
	statusanimation BS_EFFECT_BATTLER
	printfromtable gGotPoisonedStringIds
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_UpdateEffectStatusIconRet

BattleScript_FlameOrbActivates::
	call BattleScript_ItemPopUpScripting
BattleScript_MoveEffectBurn::
	statusanimation BS_EFFECT_BATTLER
	printfromtable gGotBurnedStringIds
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	goto BattleScript_UpdateEffectStatusIconRet

BattleScript_MoveEffectFrostbite::
	statusanimation BS_EFFECT_BATTLER
	printfromtable gGotFrostbiteStringIds
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_UpdateEffectStatusIconRet

BattleScript_MoveEffectFreeze::
	statusanimation BS_EFFECT_BATTLER
	printfromtable gGotFrozenStringIds
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_UpdateEffectStatusIconRet

BattleScript_MoveEffectParalysis::
	statusanimation BS_EFFECT_BATTLER
	printfromtable gGotParalyzedStringIds
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_UpdateEffectStatusIconRet

BattleScript_MoveEffectUproar::
	printstring STRINGID_PKMNCAUSEDUPROAR
	waitmessage B_WAIT_TIME_LONG
	jumpifgenconfiglowerthan CONFIG_B_UPROAR, GEN_5, BattleScript_MoveEffectUproarEnd
	savebattlerorderindex
	setbyte gBattlerOrderIndex, 0
	trywakebattlersuproar
	restorebattlerorderindex
BattleScript_MoveEffectUproarEnd:
	return

BattleScript_ToxicOrbActivates::
	call BattleScript_ItemPopUpScripting
BattleScript_MoveEffectToxic::
	statusanimation BS_EFFECT_BATTLER
	printstring STRINGID_PKMNBADLYPOISONED
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	goto BattleScript_UpdateEffectStatusIconRet

BattleScript_MoveEffectPayDay::
	printstring STRINGID_COINSSCATTERED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectWrap::
	printfromtable gWrappedStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveEffectConfusion::
	volatileanimation BS_EFFECT_BATTLER, VOLATILE_CONFUSION
	printstring STRINGID_PKMNWASCONFUSED
	waitmessage B_WAIT_TIME_LONG
	tryactivateitem BS_EFFECT_BATTLER, ACTIVATION_ON_STATUS_CHANGE
	return

BattleScript_MoveEffectRecoilHP25::
	saveattacker
	copybyte gBattlerAttacker, sBATTLER
	call BattleScript_MoveEffectRecoil
	restoreattacker
	return

BattleScript_MoveEffectRecoil::
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	printstring STRINGID_PKMNHITWITHRECOIL
	waitmessage B_WAIT_TIME_LONG
	tryfaintmon BS_ATTACKER
	return

BattleScript_ItemSteal::
	playanimation BS_EFFECT_BATTLER, B_ANIM_ITEM_STEAL
BattleScript_ItemStealNoAnim::
	printstring STRINGID_PKMNSTOLEITEM
	waitmessage B_WAIT_TIME_LONG
	tryactivateabilitywithabilityshield BS_ATTACKER, FALSE
	return

BattleScript_AbilityShieldProtects::
	saveattacker
	copybyte gBattlerAttacker, gBattlerAbility
	call BattleScript_ItemPopUpAttackerNoFlush
	printstring STRINGID_ABILITYSHIELDPROTECTS
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	restoreattacker
	return

BattleScript_AbilityPopUpTarget::
	copybyte gBattlerAbility, gBattlerTarget
BattleScript_AbilityPopUp::
	tryactivateabilityshield BS_ABILITY_BATTLER
	showabilitypopup
	pause B_WAIT_TIME_SHORT
	recordability BS_ABILITY_BATTLER
	sethword sABILITY_OVERWRITE, 0
	return

BattleScript_AbilityPopUpScripting:
	copybyte gBattlerAbility, sBATTLER
	goto BattleScript_AbilityPopUp

BattleScript_AbilityPopUpOverwriteThenNormal::
	setbyte sFIXED_ABILITY_POPUP, TRUE
	showabilitypopup
	pause B_WAIT_TIME_SHORT
	sethword sABILITY_OVERWRITE, 0
	updateabilitypopup
	pause B_WAIT_TIME_SHORT
	recordability BS_ABILITY_BATTLER
	destroyabilitypopup
	setbyte sFIXED_ABILITY_POPUP, FALSE
	return

BattleScript_ItemPopUpAttacker::
	flushtextbox
BattleScript_ItemPopUpAttackerNoFlush::
	showitempopup BS_ATTACKER
	pause B_WAIT_TIME_MED
	return

BattleScript_ItemPopUpScripting::
	flushtextbox
BattleScript_ItemPopUpScriptingNoFlush::
	showitempopup BS_SCRIPTING
	pause B_WAIT_TIME_MED
	return

BattleScript_ItemPopUpTarget::
	flushtextbox
BattleScript_ItemPopUpTargetNoFlush::
	showitempopup BS_TARGET
	pause B_WAIT_TIME_MED
	return

@ Can't compare directly to a value, have to compare to value at pointer
sZero:
.byte 0

BattleScript_EmergencyExit::
	pause 5
	call BattleScript_AbilityPopUpScripting
	pause B_WAIT_TIME_LONG
	playanimation BS_SCRIPTING, B_ANIM_SLIDE_OFFSCREEN
	waitanimation
	jumpifbattletype BATTLE_TYPE_TRAINER, BattleScript_SwitchOutEffects
	setteleportoutcome BS_SCRIPTING
	finishaction
	return

BattleScript_SwitchOutEffects::
	returntoball BS_SCRIPTING, FALSE
	switchoutabilities BS_SCRIPTING
	return

BattleScript_EmergencyExitSendReplacement::
	call BattleScript_EmergencyExit
	jumpifnotbattletype BATTLE_TYPE_TRAINER, BattleScript_EmergencyExitSendReplacement_End
	call BattleScript_QueuedSwitchOpenPartyScreen
BattleScript_EmergencyExitSendReplacement_End::
	return

BattleScript_QueuedSwitchOpenPartyScreen::
	openpartyscreen BS_SCRIPTING, BattleScript_QueuedSwitchRet
	waitstate
BattleScript_QueuedSwitch::
	switchhandleorder BS_SCRIPTING, 2
	getswitchedmondata BS_SCRIPTING
	switchindataupdate BS_SCRIPTING
	hpthresholds BS_SCRIPTING
	printstring STRINGID_SWITCHINMON
	switchinanim BS_SCRIPTING, FALSE, TRUE
	waitstate
	switchineffects BS_SCRIPTING
	switchinevents
BattleScript_QueuedSwitchRet:
	return

BattleScript_TraceActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUpScripting
	printstring STRINGID_PKMNTRACED
	waitmessage B_WAIT_TIME_LONG
	settracedability BS_SCRIPTING
	switchinabilities BS_SCRIPTING
	return

BattleScript_ReceiverActivates::
	call BattleScript_AbilityPopUp
	printstring STRINGID_RECEIVERABILITYTAKEOVER
	waitmessage B_WAIT_TIME_LONG
	settracedability BS_ABILITY_BATTLER
	switchinabilities BS_ABILITY_BATTLER
	return

BattleScript_ReturnFireActivates::
    call BattleScript_AbilityPopUp
    callnative BS_ReturnFireMessage
    return

BattleScript_HighlyFlammable::
    saveattacker
    savetarget
    copybyte gBattlerAttacker, sBATTLER
    copybyte gBattlerTarget, sBATTLER
    call BattleScript_AbilityPopUp
    playmoveanimation MOVE_EXPLOSION
    waitanimation
BattleScript_HighlyFlammableLoop:
    callnative BS_HighlyFlammableNext
    .4byte BattleScript_HighlyFlammableFaint
    healthbarupdate BS_EFFECT_BATTLER
    datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
    tryfaintmon BS_EFFECT_BATTLER
    goto BattleScript_HighlyFlammableLoop
BattleScript_HighlyFlammableFaint:
    healthbarupdate BS_EFFECT_BATTLER
    datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
    tryfaintmon BS_EFFECT_BATTLER
    restoretarget
    restoreattacker
    goto BattleScript_MoveEnd

BattleScript_DonTaxCopy::
    call BattleScript_AbilityPopUp
    playanimation BS_ATTACKER, B_ANIM_SNATCH_MOVE
    return

BattleScript_UmbralWitchCost::
    call BattleScript_AbilityPopUp
    healthbarupdate BS_EFFECT_BATTLER
    datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
    tryfaintmon BS_EFFECT_BATTLER
    return

BattleScript_AbilityHpHeal::
	call BattleScript_AbilityPopUp
 	playanimation BS_ATTACKER, B_ANIM_SIMPLE_HEAL
	waitanimation
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	return

BattleScript_CheekPouchActivates::
	saveattacker
	copybyte gBattlerAttacker, gBattlerAbility
	call BattleScript_AbilityHpHeal
	restoreattacker
	return

BattleScript_PickupActivates::
	pause 5
	tryrecycleitem BattleScript_PickupActivatesEnd
	call BattleScript_AbilityPopUp
	copybyte gEffectBattler, gBattlerAttacker
	printstring STRINGID_XFOUNDONEY
	waitmessage B_WAIT_TIME_LONG
	tryactivateitem BS_ATTACKER, ACTIVATION_ON_PICK_UP
BattleScript_PickupActivatesEnd:
	return

BattleScript_InfiniteStashEatsBerry::
	call BattleScript_InfiniteStashPullsBerry
	consumeberry BS_SCRIPTING, FALSE
	setbyte sBERRY_OVERRIDE, 0
	return

BattleScript_InfiniteStashResistAnimation::
	call BattleScript_InfiniteStashPullsBerry
	call BattleScript_BerryReduceAnimation
	return

BattleScript_InfiniteStashPullsBerry:
	call BattleScript_AbilityPopUpScripting
	printstring STRINGID_INFINITESTASHBERRY
	waitmessage B_WAIT_TIME_LONG
	printstring STRINGID_INFINITESTASHATE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_InfiniteStashResistMessage::
	printstring STRINGID_BERRYDMGREDUCES
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_HarvestActivates::
	pause 5
	tryrecycleitem BattleScript_HarvestActivatesEnd
	call BattleScript_AbilityPopUp
	printstring STRINGID_HARVESTBERRY
	waitmessage B_WAIT_TIME_LONG
	tryactivateitem BS_ATTACKER, ACTIVATION_ON_HARVEST
BattleScript_HarvestActivatesEnd:
	return

BattleScript_BlazingGloryActivates::
	call BattleScript_AbilityPopUp
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	jumpifhasnohp BS_ATTACKER, BattleScript_BlazingGloryFaint
	printstring STRINGID_BLAZINGGLORYBURNING
	waitmessage B_WAIT_TIME_LONG
	copybyte gEffectBattler, gBattlerAttacker
	trystatchanges BS_ATTACKER, STAT_CHANGE_IGNORE_SELF
	return
BattleScript_BlazingGloryFaint:
	printstring STRINGID_BLAZINGGLORYFAINT
	waitmessage B_WAIT_TIME_LONG
	tryfaintmon BS_ATTACKER
	return

BattleScript_SolarPowerActivates::
	call BattleScript_AbilityPopUp
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	tryfaintmon BS_ATTACKER
	return

BattleScript_HealerActivates::
	call BattleScript_AbilityPopUp
	curestatus BS_SCRIPTING
	updatestatusicon BS_SCRIPTING
	printfromtable gCureStatusStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ShedSkinActivates::
	call BattleScript_AbilityPopUp
	printfromtable gCureStatusStringIds
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_ATTACKER
	return

BattleScript_ActivateWeatherAbilities:
	saveattacker
	savetarget
	tryboosterenergy ON_WEATHER
	savebattlerorderindex
	setbyte gBattlerOrderIndex, 0
	sortbattlers
BattleScript_ActivateWeatherAbilities_Loop:
	copyarraywithindex gBattlerTarget, gBattlersBySpeed, gBattlerOrderIndex, 1
	activateweatherchangeabilities BS_TARGET
	addbyte gBattlerOrderIndex, 1
	jumpifbytenotequal gBattlerOrderIndex, gBattlersCount, BattleScript_ActivateWeatherAbilities_Loop
	restorebattlerorderindex
	restoreattacker
	restoretarget
	return

BattleScript_ShellBurstActivates::
	saveattacker
	savetarget
	copybyte gBattlerAttacker, sBATTLER
	copybyte gBattlerTarget, sBATTLER
	call BattleScript_AbilityPopUp
	playmoveanimation MOVE_SHELL_SMASH
	waitanimation
	trystatchanges BS_ATTACKER, STAT_CHANGE_IGNORE_SELF
	restoreattacker
	restoretarget
	return

BattleScript_SickeningStenchActivates::
    saveattacker
    copybyte gBattlerAttacker, gEffectBattler
    call BattleScript_AbilityPopUp
    trystatchanges BS_ATTACKER, STAT_CHANGE_NO_FLAGS
    copybyte gBattlerAbility, gBattlerAttacker
    destroyabilitypopup
    restoreattacker
    return

BattleScript_GuardiansGrowlActivates::
	saveattacker
	copybyte gBattlerAttacker, gEffectBattler
	call BattleScript_AbilityPopUp
	trystatchanges BS_ATTACKER, STAT_CHANGE_INTIMIDATE
	destroyabilitypopup
	restoreattacker
	return

BattleScript_IntimidateActivates::
	call BattleScript_AbilityPopUp
	trystatchanges BS_EFFECT_BATTLER, STAT_CHANGE_INTIMIDATE
	destroyabilitypopup
	return

BattleScript_IntimidateWontDecrease:
	printstring STRINGID_STATSWONTDECREASE
    return

BattleScript_FrostfeltHatredActivates::
    call BattleScript_AbilityPopUp
    jumpifbyte CMP_EQUAL, gBattleCommunication + MULTISTRING_CHOOSER, 0, BattleScript_FrostfeltHatredWeakened
    printstring STRINGID_PKMNREDUCEDPP
    waitmessage B_WAIT_TIME_LONG
BattleScript_FrostfeltHatredWeakened:
    printstring STRINGID_FROSTFELTHATREDWEAKENED
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_BlazingRushActivates::
    saveattacker
    copybyte gBattlerAttacker, gEffectBattler
    call BattleScript_AbilityPopUp
    trystatchanges BS_ATTACKER, STAT_CHANGE_NO_FLAGS
    callnative BS_BlazingRushBurn
    .byte FALSE
    callnative BS_BlazingRushBurn
    .byte TRUE
    copybyte gBattlerAbility, gBattlerAttacker
    destroyabilitypopup
    restoreattacker
    return

BattleScript_SucculentTrapActivates::
    saveattacker
    copybyte gBattlerAttacker, gEffectBattler
    call BattleScript_AbilityPopUp
    trystatchanges BS_ATTACKER, STAT_CHANGE_NO_FLAGS
    callnative BS_SucculentTrapPoison
    .byte FALSE
    callnative BS_SucculentTrapPoison
    .byte TRUE
    copybyte gBattlerAbility, gBattlerAttacker
    destroyabilitypopup
    restoreattacker
    return

BattleScript_HoneyGather::
	call BattleScript_AbilityPopUp
	trystatchanges BS_ABILITY_BATTLER, STAT_CHANGE_NO_FLAGS
	return

BattleScript_MagicShow::
	call BattleScript_AbilityPopUp
	playanimation BS_ABILITY_BATTLER, B_ANIM_MAGIC_ROOM
	waitanimation
	printstring STRINGID_BIZARREARENACREATED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_CuriousMedicine::
	call BattleScript_AbilityPopUp
	printfromtable gSwitchInAbilityStringIds
	waitmessage B_WAIT_TIME_LONG
	jumpifstatus BS_EFFECT_BATTLER, STATUS1_ANY, BattleScript_EntryCure
	return

BattleScript_CuriousMedicineCure::
	call BattleScript_AbilityPopUp
	goto BattleScript_EntryCure

BattleScript_SupersweetSyrupActivates::
	call BattleScript_AbilityPopUp
	printstring STRINGID_SUPERSWEETAROMAWAFTS
	trystatchanges BS_ATTACKER, STAT_CHANGE_NO_FLAGS
	destroyabilitypopup
	return

BattleScript_PrimalWeatherBlocksMove::
	pause B_WAIT_TIME_SHORT
	printfromtable gPrimalWeatherBlocksStringIds
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_ProtosynthesisActivates::
	call BattleScript_AbilityPopUpScripting
	printstring STRINGID_SUNLIGHTACTIVATEDABILITY
	waitmessage B_WAIT_TIME_MED
	printstring STRINGID_STATWASHEIGHTENED
	waitmessage B_WAIT_TIME_MED
	return

BattleScript_QuarkDriveActivates::
	call BattleScript_AbilityPopUp
	printstring STRINGID_ELECTRICTERRAINACTIVATEDABILITY
	waitmessage B_WAIT_TIME_MED
	printstring STRINGID_STATWASHEIGHTENED
	waitmessage B_WAIT_TIME_MED
	return

BattleScript_RuinAbilityActivates::
	call BattleScript_AbilityPopUp
	printstring STRINGID_ABILITYWEAKENEDSURROUNDINGMONSSTAT
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SupremeOverlordActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_ATTACKERGAINEDSTRENGTHFROMTHEFALLEN
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_CostarActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNCOPIEDSTATCHANGES
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ZeroToHeroActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUpScripting
	printstring STRINGID_ZEROTOHEROTRANSFORMATION
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_CommanderActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_COMMANDERACTIVATES
	waitmessage B_WAIT_TIME_LONG
	trybattlerstatchange BS_EFFECT_BATTLER, STAT_CHANGE_NO_FLAGS
	return

BattleScript_MentalMasterActivates::
    saveattacker
    copybyte gBattlerAttacker, gBattlerAbility
    call BattleScript_AbilityPopUp
    callnative BS_MentalMasterReveal
    .byte FALSE
    .4byte BattleScript_MentalMasterSecond
    printstring STRINGID_MENTALMASTERREVEAL
    waitmessage B_WAIT_TIME_LONG
BattleScript_MentalMasterSecond:
    callnative BS_MentalMasterReveal
    .byte TRUE
    .4byte BattleScript_MentalMasterDone
    printstring STRINGID_MENTALMASTERREVEAL
    waitmessage B_WAIT_TIME_LONG
BattleScript_MentalMasterDone:
    copybyte gBattlerAbility, gBattlerAttacker
    restoreattacker
    return

BattleScript_SpicedDreamsActivates::
    call BattleScript_AbilityPopUp
    callnative BS_SpicedDreamsApply
    return

BattleScript_NoblesseObligeEntry::
    saveattacker
    copybyte gBattlerAttacker, gBattlerAbility
    call BattleScript_AbilityPopUp
    trystatchanges BS_ATTACKER, STAT_CHANGE_CERTAIN
    copybyte gBattlerAbility, gBattlerAttacker
    restoreattacker
    return

BattleScript_VoodooStrengthActivates::
    saveattacker
    copybyte gBattlerAttacker, gBattlerAbility
    call BattleScript_AbilityPopUp
    callnative BS_VoodooStrengthApply
    .byte FALSE
    callnative BS_VoodooStrengthApply
    .byte TRUE
    copybyte gBattlerAbility, gBattlerAttacker
    restoreattacker
    return

BattleScript_VoodooStrengthStatChange::
    trystatchanges BS_EFFECT_BATTLER, STAT_CHANGE_IGNORE_SELF
    return

BattleScript_HypnoticPatternActivates::
    saveattacker
    copybyte gBattlerAttacker, gBattlerAbility
    call BattleScript_AbilityPopUp
    callnative BS_HypnoticPatternApply
    .byte FALSE
    callnative BS_HypnoticPatternApply
    .byte TRUE
    copybyte gBattlerAbility, gBattlerAttacker
    restoreattacker
    return

BattleScript_SporeCloudActivates::
    saveattacker
    copybyte gBattlerAttacker, gBattlerAbility
    call BattleScript_AbilityPopUp
    callnative BS_SporeCloudApply
    .byte FALSE
    callnative BS_SporeCloudApply
    .byte TRUE
    copybyte gBattlerAbility, gBattlerAttacker
    restoreattacker
    return

BattleScript_MonkeyBusinessActivates::
    saveattacker
    savetarget
    copybyte gBattlerAttacker, gBattlerAbility
    call BattleScript_AbilityPopUp
    callnative BS_MonkeyBusinessRemoveItem
    .byte FALSE
    .4byte BattleScript_MonkeyBusinessSecond
    waitstate
    call BattleScript_KnockedOff
BattleScript_MonkeyBusinessSecond:
    callnative BS_MonkeyBusinessRemoveItem
    .byte TRUE
    .4byte BattleScript_MonkeyBusinessEnd
    waitstate
    call BattleScript_KnockedOff
BattleScript_MonkeyBusinessEnd:
    copybyte gBattlerAbility, gBattlerAttacker
    restoretarget
    restoreattacker
    return

BattleScript_MoonAttunedActivates::
	call BattleScript_AbilityPopUp
	callnative BS_RestoreOnEntry
	.byte FALSE, FALSE
	callnative BS_RestoreOnEntry
	.byte TRUE, FALSE
	return

BattleScript_AirPurifierActivates::
	call BattleScript_AbilityPopUp
	callnative BS_RestoreOnEntry
	.byte FALSE, TRUE
	callnative BS_RestoreOnEntry
	.byte TRUE, TRUE
	trystatchanges BS_ABILITY_BATTLER, STAT_CHANGE_IGNORE_SELF
	return

BattleScript_BoulderBreakerClearsRocks::
	call BattleScript_AbilityPopUp
	printstring STRINGID_BOULDERBREAKERCLEAR
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_BoulderBreakerBoost::
	call BattleScript_AbilityPopUp
	printstring STRINGID_BOULDERBREAKERBOOST
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_RockyCarapaceClearsHazards::
	call BattleScript_AbilityPopUp
	printstring STRINGID_ROCKYCARAPACECLEAR
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_EntryCureAndHeal::
	call BattleScript_EntryCure
	goto BattleScript_RestoreHpEffectBattler

BattleScript_EntryCure::
	curestatus BS_EFFECT_BATTLER
	updatestatusicon BS_EFFECT_BATTLER
	printfromtable gCureStatusStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_HospitalityActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_HOSPITALITYRESTORATION
	waitmessage B_WAIT_TIME_LONG
 	playanimation BS_EFFECT_BATTLER, B_ANIM_SIMPLE_HEAL
	healthbarupdate BS_EFFECT_BATTLER
	datahpupdate BS_EFFECT_BATTLER, ASSURANCE_DOUBLE
	return

BattleScript_AttackWeakenedByStrongWinds::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_ATTACKWEAKENEDBSTRONGWINDS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MimicryActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_BATTLERTYPECHANGEDTO
	waitmessage B_WAIT_TIME_SHORT
	return

BattleScript_ActivateTerrainEffects:
	saveattacker
	savetarget
	tryboosterenergy ON_TERRAIN
	resetterrainabilityflags
	savebattlerorderindex
	setbyte gBattlerOrderIndex, 0
	sortbattlers
BattleScript_ActivateTerrainSeed:
	copyarraywithindex gBattlerTarget, gBattlersBySpeed, gBattlerOrderIndex, 1
	tryterrainseed BS_TARGET, BattleScript_ActivateTerrainAbility
	removeitem BS_TARGET
BattleScript_ActivateTerrainAbility:
	activateterrainchangeabilities BS_TARGET
	addbyte gBattlerOrderIndex, 1
	jumpifbytenotequal gBattlerOrderIndex, gBattlersCount, BattleScript_ActivateTerrainSeed
	restorebattlerorderindex
	restoreattacker
	restoretarget
	return

BattleScript_ElectricSurgeActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_TERRAINBECOMESELECTRIC
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_SCRIPTING, B_ANIM_RESTORE_BG
	call BattleScript_ActivateTerrainEffects
	return

BattleScript_TimeDominusCompressed::
	printstring STRINGID_TIMECOMPRESSED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ApexMeteoriteRevealed::
	call BattleScript_ItemPopUpScripting
	printstring STRINGID_APEXPOTENTIAL
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	return

BattleScript_StickySprayActivates::
	saveattacker
	savetarget
	copybyte gBattlerAttacker, sBATTLER
	copybyte gBattlerTarget, gEffectBattler
	call BattleScript_AbilityPopUp
	playmoveanimation MOVE_STICKY_WEB
	waitanimation
	printstring STRINGID_STICKYWEBUSED
	waitmessage B_WAIT_TIME_LONG
	restoreattacker
	restoretarget
	return

BattleScript_RootboundActivates::
	saveattacker
	savetarget
	copybyte gBattlerAttacker, sBATTLER
	copybyte gBattlerTarget, sBATTLER
	call BattleScript_AbilityStatChange
	playmoveanimation MOVE_INGRAIN
	waitanimation
	copybyte gEffectBattler, sBATTLER
	printstring STRINGID_PKMNPLANTEDROOTS
	waitmessage B_WAIT_TIME_LONG
	restoreattacker
	restoretarget
	return

BattleScript_IlexWhimsyActivates::
	saveattacker
	savetarget
	copybyte gBattlerAttacker, sBATTLER
	copybyte gBattlerTarget, sBATTLER
	call BattleScript_AbilityPopUp
	playmoveanimation MOVE_LUCKY_CHANT
	waitanimation
	printstring STRINGID_ILEXWHIMSYSHIELD
	waitmessage B_WAIT_TIME_LONG
	restoreattacker
	restoretarget
	return

BattleScript_MimeBoxSetsScreens::
	saveattacker
	savetarget
	copybyte gBattlerAttacker, sBATTLER
	copybyte gBattlerTarget, sBATTLER
	call BattleScript_AbilityPopUp
	jumpifsideaffecting BS_ATTACKER, SIDE_STATUS_LIGHTSCREEN, BattleScript_MimeBoxReflect
	playmoveanimation MOVE_LIGHT_SCREEN
	waitanimation
	seteffectprimary BS_ATTACKER, BS_ATTACKER, MOVE_EFFECT_LIGHT_SCREEN
BattleScript_MimeBoxReflect:
	jumpifsideaffecting BS_ATTACKER, SIDE_STATUS_REFLECT, BattleScript_MimeBoxScreensDone
	playmoveanimation MOVE_REFLECT
	waitanimation
	seteffectprimary BS_ATTACKER, BS_ATTACKER, MOVE_EFFECT_REFLECT
BattleScript_MimeBoxScreensDone:
	restoreattacker
	restoretarget
	return

BattleScript_GravitationActivates::
	saveattacker
	savetarget
	copybyte gBattlerAttacker, sBATTLER
	copybyte gBattlerTarget, sBATTLER
	call BattleScript_AbilityPopUp
	playmoveanimation MOVE_GRAVITY
	waitanimation
	printstring STRINGID_GRAVITYINTENSIFIED
	waitmessage B_WAIT_TIME_LONG
	setbyte gEffectBattler, 0
BattleScript_GravitationGroundBattlers:
	callnative BS_TryGroundAirborneBattler
	addbyte gEffectBattler, 1
	jumpifbytenotequal gEffectBattler, gBattlersCount, BattleScript_GravitationGroundBattlers
	copybyte gEffectBattler, sBATTLER
	restoreattacker
	restoretarget
	return

BattleScript_EnigmaCodeActivates::
	call BattleScript_AbilityPopUp
	playanimation BS_SCRIPTING, B_ANIM_TRICK_ROOM
	waitanimation
	printstring STRINGID_DIMENSIONSWERETWISTED
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_TryRoomServiceLoop

BattleScript_HadronEngineActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_HADRONENGINEACTIVATES
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_SCRIPTING, B_ANIM_RESTORE_BG
	call BattleScript_ActivateTerrainEffects
	return

BattleScript_HadronEngineActivatesInTerrain::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_HADRONENGINEACTIVATESINTERRAIN
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MistySurgeActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_TERRAINBECOMESMISTY
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_SCRIPTING, B_ANIM_RESTORE_BG
	call BattleScript_ActivateTerrainEffects
	return

BattleScript_GrassySurgeActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_TERRAINBECOMESGRASSY
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_SCRIPTING, B_ANIM_RESTORE_BG
	call BattleScript_ActivateTerrainEffects
	return

BattleScript_PsychicSurgeActivates::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_TERRAINBECOMESPSYCHIC
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_SCRIPTING, B_ANIM_RESTORE_BG
	call BattleScript_ActivateTerrainEffects
	return

BattleScript_BadDreamsActivates::
	setbyte gBattlerTarget, 0
BattleScript_BadDreamsLoop:
	jumpiftargetally BattleScript_BadDreamsIncrement
	jumpifability BS_TARGET, ABILITY_MAGIC_GUARD, BattleScript_BadDreamsIncrement
	jumpifability BS_TARGET, ABILITY_COMATOSE, BattleScript_BadDreams_Dmg
	jumpifstatus BS_TARGET, STATUS1_SLEEP, BattleScript_BadDreams_Dmg
	goto BattleScript_BadDreamsIncrement
BattleScript_BadDreams_Dmg:
	jumpifbytenotequal sFIXED_ABILITY_POPUP, sZero, BattleScript_BadDreams_DmgAfterPopUp
	copybyte gBattlerAbility, gBattlerAttacker
	call BattleScript_AbilityPopUp
	setbyte sFIXED_ABILITY_POPUP, TRUE
BattleScript_BadDreams_DmgAfterPopUp:
	printstring STRINGID_BADDREAMSDMG
	waitmessage B_WAIT_TIME_LONG
	dmg_1_8_targethp
	healthbarupdate BS_TARGET
	datahpupdate BS_TARGET, ASSURANCE_DOUBLE
	jumpifhasnohp BS_TARGET, BattleScript_BadDreams_HidePopUp
BattleScript_BadDreamsIncrement:
	addbyte gBattlerTarget, 1
	jumpifbytenotequal gBattlerTarget, gBattlersCount, BattleScript_BadDreamsLoop
	jumpifbyteequal sFIXED_ABILITY_POPUP, sZero, BattleScript_BadDreamsEnd
	destroyabilitypopup
	setbyte sFIXED_ABILITY_POPUP, FALSE
	pause 15
BattleScript_BadDreamsEnd:
	return

BattleScript_BadDreams_HidePopUp:
	destroyabilitypopup
	tryfaintmon BS_TARGET
	goto BattleScript_BadDreamsIncrement

BattleScript_TookAttack::
	pause B_WAIT_TIME_SHORT
	copybyte gBattlerAbility, gBattlerTarget
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNSXTOOKATTACK
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SturdyPreventsOHKO::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_ITDOESNTAFFECTSCR
	pause B_WAIT_TIME_LONG
	return

BattleScript_MoveHPDrain::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	healthbarupdate BS_SCRIPTING
	datahpupdate BS_SCRIPTING, ASSURANCE_DOUBLE
	printstring STRINGID_PKMNRESTOREDHPUSING
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MoveStatDrain::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_NO_FLAGS
	return

BattleScript_AbilityProtectedTarget::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_ITDOESNTAFFECTSCR
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_FlashFireBoost::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printfromtable gFlashFireStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_AbilityPreventsPhasingOut::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNANCHORSITSELFWITH
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_AbilityNoStatLoss::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNPREVENTSSTATLOSSWITH
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_AbilityNoSpecificStatLoss::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNSXPREVENTSYLOSS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ItemNoStatLoss::
	pause B_WAIT_TIME_SHORT
	call BattleScript_ItemPopUpScripting
	printstring STRINGID_CLEARAMULETWONTLOWERSTATS
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	return

BattleScript_OwnTempoPrevents::
	call BattleScript_OwnTempoPreventsRet
	goto BattleScript_MoveEnd

BattleScript_OwnTempoPreventsRet::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	copybyte sBATTLER, gBattlerTarget
	printstring STRINGID_PKMNPREVENTSCONFUSIONWITH
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_IceFaceNullsDamage::
	call BattleScript_BattlerFormChangeWithString
	return

BattleScript_PokemonCannotUseMove::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	printstring STRINGID_POKEMONCANNOTUSEMOVE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_MoveUsedPsychicTerrainPrevents::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PSYCHICTERRAINPREVENTS
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_GrassyTerrainHeals::
	playanimation BS_ATTACKER, B_ANIM_SIMPLE_HEAL
	printstring STRINGID_GRASSYTERRAINHEALS
	waitmessage B_WAIT_TIME_LONG
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	return

BattleScript_StickyHoldActivates::
	call BattleScript_StickyHoldActivatesRet
	goto BattleScript_MoveEnd

BattleScript_StickyHoldActivatesRet::
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUp
	copybyte sBATTLER, gBattlerAbility
	printstring STRINGID_PKMNSXMADEYINEFFECTIVE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_TechnicolorActivates::
    call BattleScript_AbilityPopUp
    printstring STRINGID_TECHNICOLORCHANGEDTYPES
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_ColorChangeActivates::
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNCHANGEDTYPEWITH
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_ProteanActivates::
	pause B_WAIT_TIME_SHORTEST
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNCHANGEDTYPE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_TeraShellDistortingTypeMatchups::
	pause B_WAIT_TIME_SHORTEST
	call BattleScript_AbilityPopUpScripting
	printstring STRINGID_PKMNMADESHELLGLEAM
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_AuroralHeraldActivates::
	saveattacker
	savetarget
	copybyte gBattlerAttacker, sBATTLER
	copybyte gBattlerTarget, sBATTLER
	call BattleScript_AbilityPopUp
	playmoveanimation MOVE_AURORA_VEIL
	waitanimation
	printstring STRINGID_PKMNAURORAVEIL
	waitmessage B_WAIT_TIME_LONG
	restoreattacker
	restoretarget
	return

BattleScript_NineTailLegendActivates::
	call BattleScript_AbilityPopUp
	printstring STRINGID_NINETAILLEGENDSEALED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_CursedBodyActivates::
	call BattleScript_AbilityPopUp
	printstring STRINGID_CURSEDBODYDISABLED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_MummyActivates::
	setbyte sFIXED_ABILITY_POPUP, TRUE
	call BattleScript_AbilityPopUpScripting
	copybyte gBattlerAbility, gBattlerAttacker
	copyhword sABILITY_OVERWRITE, gLastUsedAbility
	call BattleScript_AbilityPopUpOverwriteThenNormal
	recordability BS_SCRIPTING
	recordability BS_ATTACKER
	printstring STRINGID_ATTACKERACQUIREDABILITY
	waitmessage B_WAIT_TIME_LONG
	trytoclearprimalweather
	call BattleScript_TryRevertWeatherForms
	tryillusionoff BS_ATTACKER
	tryendneutralizinggas BS_ATTACKER
	return

BattleScript_WanderingSpiritActivates::
	saveattacker
	copybyte gBattlerAbility, sBATTLER
	sethword sABILITY_OVERWRITE, ABILITY_WANDERING_SPIRIT
	call BattleScript_AbilityPopUpOverwriteThenNormal
	copybyte gBattlerAbility, gBattlerAttacker
	copyhword sABILITY_OVERWRITE, gLastUsedAbility
	call BattleScript_AbilityPopUpOverwriteThenNormal
	recordability BS_SCRIPTING
	recordability BS_ATTACKER
	printstring STRINGID_SWAPPEDABILITIES
	waitmessage B_WAIT_TIME_LONG
	switchinabilities BS_SCRIPTING
	restoreattacker
	return

BattleScript_SwitchInAbilityMsg::
	call BattleScript_AbilityPopUp
	printfromtable gSwitchInAbilityStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_TryIllusionOff:
	savebattlerorderindex
	setbyte gBattlerOrderIndex, 0
	sortbattlers
BattleScript_TryIllusionOffLoop:
	copyarraywithindex gEffectBattler, gBattlersBySpeed, gBattlerOrderIndex, 1
	tryillusionoff BS_EFFECT_BATTLER
	addbyte gBattlerOrderIndex, 1
	jumpifbytenotequal gBattlerOrderIndex, gBattlersCount, BattleScript_TryIllusionOffLoop
	restorebattlerorderindex
	return

BattleScript_SwitchInNeutralizingGas::
	call BattleScript_AbilityPopUp
	printfromtable gSwitchInAbilityStringIds
	waitmessage B_WAIT_TIME_LONG
	call BattleScript_TryIllusionOff
	return

BattleScript_ActivateAsOne::
	call BattleScript_AbilityPopUp
	printfromtable gSwitchInAbilityStringIds
	waitmessage B_WAIT_TIME_LONG
	@ show unnerve
	sethword sABILITY_OVERWRITE, ABILITY_UNNERVE
	setbyte cMULTISTRING_CHOOSER, B_MSG_SWITCHIN_UNNERVE
	call BattleScript_AbilityPopUp
	printfromtable gSwitchInAbilityStringIds
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_FriskMsg::
	printstring STRINGID_FRISKACTIVATES
	waitmessage B_WAIT_TIME_LONG
	addbyte gBattlerOrderIndex, 1
	return

BattleScript_FriskActivates::
	call BattleScript_AbilityPopUp
	savebattlerorderindex
	setbyte gBattlerOrderIndex, 0
	tryfriskmessage
	restorebattlerorderindex
	return

BattleScript_ImposterActivates::
	call BattleScript_AbilityPopUp
	transformdataexecution
	playmoveanimation MOVE_TRANSFORM
	waitanimation
	printstring STRINGID_IMPOSTERTRANSFORM
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_HurtAttacker:
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_HurtAttackerNoMsg:
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	return

BattleScript_SerpentsRetortActivates::
	flushtextbox
	call BattleScript_AbilityPopUp
	call BattleScript_HurtAttackerNoMsg
	callnative BS_TrySerpentsRetortPoison
	waitabilitypopup
	return

BattleScript_RoughSkinActivates::
	flushtextbox
	call BattleScript_AbilityPopUp
	waitmessage B_WAIT_TIME_LONG
	call BattleScript_HurtAttackerNoMsg
	waitabilitypopup
	return

BattleScript_RockyHelmetActivates::
	call BattleScript_ItemPopUpScriptingNoFlush
	call BattleScript_HurtAttacker
	destroyitempopup
	return

BattleScript_SpikyShieldEffect::
	jumpifabsent BS_ATTACKER, BattleScript_SpikyShieldRet
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	printstring STRINGID_PKMNWASHURT
	waitmessage B_WAIT_TIME_LONG
BattleScript_SpikyShieldRet::
	return

BattleScript_KingsShieldEffect::
	trystatchanges BS_TARGET, STAT_CHANGE_NO_FLAGS
	return

BattleScript_BanefulBunkerEffect::
	setnonvolatilestatus TRIGGER_ON_PROTECT
	return

BattleScript_CuteCharmActivates::
	call BattleScript_AbilityPopUp
	volatileanimation BS_ATTACKER, VOLATILE_INFATUATION
	printstring STRINGID_PKMNSXINFATUATEDY
	waitmessage B_WAIT_TIME_LONG
	call BattleScript_TryDestinyKnotTarget
	return

BattleScript_AbilityStatusEffect::
	waitstate
	call BattleScript_AbilityPopUp
	setnonvolatilestatus TRIGGER_ON_ABILITY
	return

BattleScript_BattleBondActivatesOnMoveEndAttacker::
	pause 5
	copybyte gBattlerAbility, gBattlerAttacker
	call BattleScript_AbilityPopUp
	printstring STRINGID_ATTACKERBECAMEFULLYCHARGED
	handleformchange BS_ATTACKER, 0
	playanimation BS_ATTACKER, B_ANIM_FORM_CHANGE
	waitanimation
	handleformchange BS_ATTACKER, 1
	printstring STRINGID_ATTACKERBECAMEASHSPECIES
	return

BattleScript_AbilityCalledMove::
	call BattleScript_AbilityPopUp
	waitmessage B_WAIT_TIME_SHORT
	jumptocalledmove TRUE

BattleScript_SynchronizeActivates::
	waitstate
	call BattleScript_AbilityPopUp
	setnonvolatilestatus TRIGGER_ON_ABILITY
	return

BattleScript_AbilityCuredStatus::
	call BattleScript_AbilityPopUp
	printfromtable gCureStatusStringIds
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_SCRIPTING
	return

BattleScript_AbilityCuredInfatuationAndTaunt::
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNGOTOVERITSINFATUATION
	waitmessage B_WAIT_TIME_LONG
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNSHOOKOFFTHETAUNT
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_BattlerShookOffTaunt::
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNSHOOKOFFTHETAUNT
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_BattlerGotOverItsInfatuation::
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNGOTOVERITSINFATUATION
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_TruantLoafingAround::
	flushtextbox
	call BattleScript_AbilityPopUp
	printstring STRINGID_PKMNLOAFING
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_SubstituteTookDamage::
	printstring STRINGID_SUBSTITUTEDAMAGED
	waitmessage B_WAIT_TIME_MED
	return

BattleScript_SubstituteFade::
	playanimation BS_SCRIPTING, B_ANIM_SUBSTITUTE_FADE
	printstring STRINGID_PKMNSUBSTITUTEFADED
	return

BattleScript_BerryCureStatusRet::
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_BERRY
	printfromtable CureStatusBerryEffectStringID
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_SCRIPTING
	destroyitempopup
	removeitem BS_SCRIPTING
	waitabilitypopup
	return

BattleScript_BerryCureStatusAndConfusionRet::
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_BERRY
	printfromtable CureStatusBerryEffectStringID
	waitmessage B_WAIT_TIME_LONG
	updatestatusicon BS_SCRIPTING
	printstring STRINGID_PKMNSITEMSNAPPEDOUT
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	removeitem BS_SCRIPTING
	waitabilitypopup
	return

BattleScript_GemActivates::
	call BattleScript_ItemPopUpAttackerNoFlush
	playanimation BS_ATTACKER, B_ANIM_HELD_ITEM_EFFECT
	waitanimation
	printstring STRINGID_GEMACTIVATES
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	removeitem BS_ATTACKER
	return

BattleScript_BerryReduceAnimation::
	call BattleScript_ItemPopUpScriptingNoFlush
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_BERRY
	waitanimation
	destroyitempopup
	waitabilitypopup
	return

BattleScript_BerryReduceDmg::
	printstring STRINGID_BERRYDMGREDUCES
	waitmessage B_WAIT_TIME_LONG
	removeitem BS_SCRIPTING
	return

BattleScript_BerryCureConfusionRet::
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_BERRY
	printstring STRINGID_PKMNSITEMSNAPPEDOUT
	waitmessage B_WAIT_TIME_LONG
	removeitem BS_SCRIPTING
	waitabilitypopup
	return

BattleScript_MentalHerbCureRet::
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_EFFECT
BattleScript_MentalHerbCureRetInfatuation:
	jumpifbyte CMP_BITMASK, cMULTISTRING_CHOOSER, B_MSG_MENTALHERBCURE_INFATUATION, BattleScript_MentalHerbCuresInfatuation
BattleScript_MentalHerbCureRetTorment:
	jumpifbyte CMP_BITMASK, cMULTISTRING_CHOOSER, B_MSG_MENTALHERBCURE_TORMENT, BattleScript_MentalHerbCuresTorment
BattleScript_MentalHerbCureRetDisable:
	jumpifbyte CMP_BITMASK, cMULTISTRING_CHOOSER, B_MSG_MENTALHERBCURE_DISABLE, BattleScript_MentalHerbCuresDisable
BattleScript_MentalHerbCureRetHealBlock:
	jumpifbyte CMP_BITMASK, cMULTISTRING_CHOOSER, B_MSG_MENTALHERBCURE_HEALBLOCK, BattleScript_MentalHerbCuresHealBlock
BattleScript_MentalHerbCureRetEncore:
	jumpifbyte CMP_BITMASK, cMULTISTRING_CHOOSER, B_MSG_MENTALHERBCURE_ENCORE, BattleScript_MentalHerbCuresEncore
BattleScript_MentalHerbCureRetTaunt:
	jumpifbyte CMP_BITMASK, cMULTISTRING_CHOOSER, B_MSG_MENTALHERBCURE_TAUNT, BattleScript_MentalHerbCuresTaunt
BattleScript_MentalHerbCureRetFinish:
	updatestatusicon BS_SCRIPTING
	return

BattleScript_MentalHerbCuresInfatuation:
	printstring STRINGID_ATKGOTOVERINFATUATION
	waitmessage B_WAIT_TIME_LONG
	jumpifgenconfiglowerthan CONFIG_B_MENTAL_HERB, GEN_5, BattleScript_MentalHerbCureRetFinish
	goto BattleScript_MentalHerbCureRetTorment
BattleScript_MentalHerbCuresTorment:
	printstring STRINGID_TORMENTEDNOMORE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MentalHerbCureRetDisable
BattleScript_MentalHerbCuresDisable:
	printstring STRINGID_PKMNMOVEDISABLEDNOMORE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MentalHerbCureRetHealBlock
BattleScript_MentalHerbCuresHealBlock:
	printstring STRINGID_HEALBLOCKEDNOMORE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MentalHerbCureRetEncore
BattleScript_MentalHerbCuresEncore:
	printstring STRINGID_PKMNENCOREENDED
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MentalHerbCureRetTaunt
BattleScript_MentalHerbCuresTaunt:
	printstring STRINGID_PKMNSHOOKOFFTHETAUNT
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MentalHerbCureRetFinish

BattleScript_WhiteHerbRet::
	call BattleScript_ItemPopUpScriptingNoFlush
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_EFFECT
	printstring STRINGID_PKMNSITEMRESTOREDSTATUS
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	return

BattleScript_ItemHealHP_RemoveBerry::
	jumpifability BS_SCRIPTING, ABILITY_RIPEN, BattleScript_ItemHealHP_RemoveItemRet_AbilityPopUp
	goto BattleScript_ItemHealHP_RemoveItemRet_BerryItemAnim
BattleScript_ItemHealHP_RemoveItemRet_AbilityPopUp:
	call BattleScript_AbilityPopUpScripting
BattleScript_ItemHealHP_RemoveItemRet_BerryItemAnim:
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_BERRY
	call BattleScript_ItemHealHP_RemoveItemRet_AnimContinue
	return

BattleScript_ItemHealHP_RemoveItem::
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_EFFECT
	call BattleScript_ItemHealHP_RemoveItemRet_AnimContinue
	return

BattleScript_ItemHealHP_RemoveItemRet_AnimContinue:
	playanimation BS_SCRIPTING, B_ANIM_SIMPLE_HEAL
	healthbarupdate BS_SCRIPTING
	datahpupdate BS_SCRIPTING, ASSURANCE_DOUBLE
	destroyitempopup
	removeitem BS_SCRIPTING
	waitabilitypopup
	return

BattleScript_BerryPPHeal::
	jumpifability BS_SCRIPTING, ABILITY_RIPEN, BattleScript_BerryPPHeal_AbilityPopup
	goto BattleScript_BerryPPHeal_Anim
BattleScript_BerryPPHeal_AbilityPopup:
	call BattleScript_AbilityPopUpScripting
BattleScript_BerryPPHeal_Anim:
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_BERRY
	printstring STRINGID_PKMNSITEMRESTOREDPP
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	removeitem BS_SCRIPTING
	waitabilitypopup
	return

BattleScript_AirBalloonMsgInRet::
	call BattleScript_ItemPopUpScripting
	printstring STRINGID_AIRBALLOONFLOAT
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_AirBalloonMsgPop::
	printstring STRINGID_AIRBALLOONPOP
	waitmessage B_WAIT_TIME_LONG
	removeitem BS_SCRIPTING
	return

BattleScript_ItemHurtRet::
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	printstring STRINGID_HURTBYITEM
	waitmessage B_WAIT_TIME_LONG
	tryfaintmon BS_ATTACKER
	return

BattleScript_ItemHurtWithAnim::
	call BattleScript_ItemPopUpAttacker
	playanimation BS_ATTACKER, B_ANIM_MON_HIT
	waitanimation
	call BattleScript_ItemHurtRet
	destroyitempopup
	return

BattleScript_LifeOrbActivates::
	call BattleScript_ItemPopUpAttackerNoFlush
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	printstring STRINGID_LOSTSOMEOFITSHP
	waitmessage B_WAIT_TIME_LONG
	tryfaintmon BS_ATTACKER
	destroyitempopup
	return

BattleScript_ItemHealHP_Ret::
	call BattleScript_ItemPopUpAttacker
	playanimation BS_ATTACKER, B_ANIM_HELD_ITEM_EFFECT
	playanimation BS_ATTACKER, B_ANIM_SIMPLE_HEAL
	healthbarupdate BS_ATTACKER
	datahpupdate BS_ATTACKER, ASSURANCE_DOUBLE
	destroyitempopup
	return

BattleScript_SelectingNotAllowedMoveChoiceItem::
	printselectionstring STRINGID_ITEMALLOWSONLYYMOVE
	endselectionscript


BattleScript_SelectingNotAllowedMoveGorillaTactics::
	printselectionstring STRINGID_ABILITYALLOWSONLYMOVE
	endselectionscript


BattleScript_SelectingNotAllowedMoveAssaultVest::
	printselectionstring STRINGID_ASSAULTVESTDOESNTALLOW
	endselectionscript


BattleScript_SelectingCantUseMove::
	printselectionstring STRINGID_CANTUSEMOVE
	endselectionscript


BattleScript_SelectingNotAllowedPlaceholder::
	printselectionstring STRINGID_NOTDONEYET
	endselectionscript


BattleScript_HangedOnMsg::
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HANGED_ON
	printstring STRINGID_PKMNHUNGONWITHX
	waitmessage B_WAIT_TIME_LONG
	jumpifnoholdeffect BS_SCRIPTING, HOLD_EFFECT_FOCUS_SASH, BattleScript_HangedOnMsgRet
	destroyitempopup
	removeitem BS_SCRIPTING
BattleScript_HangedOnMsgRet:
	return

BattleScript_BerryConfuseHeal::
	jumpifability BS_SCRIPTING, ABILITY_RIPEN, BattleScript_BerryConfuseHealRet_AbilityPopup
	goto BattleScript_BerryConfuseHealRet_Anim
BattleScript_BerryConfuseHealRet_AbilityPopup:
	call BattleScript_AbilityPopUp
BattleScript_BerryConfuseHealRet_Anim:
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_BERRY
	playanimation BS_SCRIPTING, B_ANIM_SIMPLE_HEAL
	healthbarupdate BS_SCRIPTING
	datahpupdate BS_SCRIPTING, ASSURANCE_DOUBLE
	seteffectprimary BS_SCRIPTING, BS_SCRIPTING, MOVE_EFFECT_CONFUSION
	destroyitempopup
	removeitem BS_SCRIPTING
	waitabilitypopup
	return

BattleScript_BerryFocusEnergy::
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_BERRY
	printstring STRINGID_PKMNUSEDXTOGETPUMPED
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	removeitem BS_SCRIPTING
	waitabilitypopup
	return

BattleScript_ActionSelectionItemsCantBeUsed::
	printselectionstring STRINGID_ITEMSCANTBEUSEDNOW
	endselectionscript

BattleScript_FlushMessageBox::
	flushtextbox
	return

BattleScript_PrintPlayerForfeited::
	printstring STRINGID_FORFEITEDMATCH
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_PrintPlayerForfeitedLinkBattle::
	printstring STRINGID_FORFEITEDMATCH
	waitmessage B_WAIT_TIME_LONG
	endlinkbattle
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_MirrorHerbCopyStatChange::
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_EFFECT, NULL
	printstring STRINGID_MIRRORHERBCOPIED
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	removeitem BS_SCRIPTING
	trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_ITEM | STAT_CHANGE_MIRROR_HERB
	return

BattleScript_OpportunistCopyStatChange::
	call BattleScript_AbilityPopUp
	trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_OPPORTUNIST
	return

BattleScript_TotemBoost::
	playanimation BS_ATTACKER, B_ANIM_TOTEM_FLARE, NULL
	printstring STRINGID_AURAFLAREDTOLIFE
	waitmessage B_WAIT_TIME_LONG
    end3

BattleScript_AnnounceAirLockCloudNine::
	call BattleScript_AbilityPopUp
	printstring STRINGID_AIRLOCKACTIVATES
	waitmessage B_WAIT_TIME_LONG
	call BattleScript_ActivateWeatherAbilities
	return

BattleScript_ActivateTeraformZero::
	call BattleScript_AbilityPopUp
	waitmessage B_WAIT_TIME_LONG
	jumpifhalfword CMP_COMMON_BITS, gBattleWeather, B_WEATHER_ANY, BattleScript_ActivateTeraformZero_RemoveWeather
	jumpifterrain CMP_NOT_EQUAL, B_TERRAIN_NONE, BattleScript_ActivateTeraformZero_RemoveTerrain
	goto BattleScript_ActivateTeraformZero_Ret
BattleScript_RainbowSkiesClearsField::
BattleScript_ClearWeatherAndTerrain::
	call BattleScript_AbilityPopUp
	call BattleScript_RainbowSkiesRemoveField
	goto BattleScript_ActivateTeraformZeroEffects
BattleScript_RainbowSkiesCreatesRainbow::
	call BattleScript_AbilityPopUp
	call BattleScript_RainbowSkiesRemoveField
	copybyte gEffectBattler, gBattlerAbility
	call BattleScript_TheRainbowActivates
	goto BattleScript_ActivateTeraformZeroEffects
BattleScript_RainbowSkiesOnlyCreatesRainbow::
	call BattleScript_AbilityPopUp
	copybyte gEffectBattler, gBattlerAbility
	goto BattleScript_TheRainbowActivates
BattleScript_RainbowSkiesRemoveField:
	jumpifhalfword CMP_NO_COMMON_BITS, gBattleWeather, B_WEATHER_ANY, BattleScript_RainbowSkiesRemoveTerrain
	removeweather
	printfromtable gWeatherEndsStringIds
	waitmessage B_WAIT_TIME_LONG
BattleScript_RainbowSkiesRemoveTerrain:
	jumpifterrain CMP_EQUAL, B_TERRAIN_NONE, BattleScript_RainbowSkiesRemoveFieldDone
	removeterrain
	playanimation BS_ABILITY_BATTLER, B_ANIM_RESTORE_BG
	printfromtable gTerrainStringIds
	waitmessage B_WAIT_TIME_LONG
BattleScript_RainbowSkiesRemoveFieldDone:
	return
BattleScript_ActivateTeraformZeroRemovesOnlyTerrain::
	call BattleScript_AbilityPopUp
	waitmessage B_WAIT_TIME_LONG
	jumpifterrain CMP_NOT_EQUAL, B_TERRAIN_NONE, BattleScript_ActivateTeraformZero_RemoveTerrain
	goto BattleScript_ActivateTeraformZero_Ret
BattleScript_ActivateTeraformZero_RemoveWeather:
	removeweather
	printfromtable gWeatherEndsStringIds
	waitmessage B_WAIT_TIME_LONG
	call BattleScript_ActivateWeatherAbilities
	jumpifterrain CMP_NOT_EQUAL, B_TERRAIN_NONE, BattleScript_ActivateTeraformZero_RemoveTerrain
BattleScript_ActivateTeraformZero_RemoveTerrain:
	removeterrain
	playanimation BS_ATTACKER, B_ANIM_RESTORE_BG
	printfromtable gTerrainStringIds
	waitmessage B_WAIT_TIME_LONG
BattleScript_ActivateTeraformZeroEffects:
	saveattacker
	savetarget
	tryboosterenergy ON_ANY
	resetterrainabilityflags
	savebattlerorderindex
	setbyte gBattlerOrderIndex, 0
	sortbattlers
BattleScript_ActivateTeraformZeroLoop:
	copyarraywithindex gBattlerTarget, gBattlersBySpeed, gBattlerOrderIndex, 1
	activateterrainchangeabilities BS_TARGET
	activateweatherchangeabilities BS_TARGET
	addbyte gBattlerOrderIndex, 1
	jumpifbytenotequal gBattlerOrderIndex, gBattlersCount, BattleScript_ActivateTeraformZeroLoop
	restorebattlerorderindex
	restoreattacker
	restoretarget
BattleScript_ActivateTeraformZero_Ret:
	return

BattleScript_QuickClawActivation::
	flushtextbox
	call BattleScript_ItemPopUpAttacker
	playanimation BS_ATTACKER, B_ANIM_HELD_ITEM_EFFECT
	waitanimation
	printstring STRINGID_CANACTFASTERTHANKSTO
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	end

BattleScript_QuickDrawActivation::
	flushtextbox
	call BattleScript_AbilityPopUp
	printstring STRINGID_CANACTFASTERTHANKSTO
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_CustapBerryActivation::
	flushtextbox
	call BattleScript_ItemPopUpAttacker
	playanimation BS_ATTACKER, B_ANIM_HELD_ITEM_BERRY
	waitanimation
	printstring STRINGID_CANACTFASTERTHANKSTO
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	removeitem BS_ATTACKER
	waitabilitypopup
	end

BattleScript_MicleBerryActivate::
	call BattleScript_ItemPopUpScripting
	jumpifability BS_SCRIPTING, ABILITY_RIPEN, BattleScript_MicleBerryActivateRet_Ripen
	goto BattleScript_MicleBerryActivateRet_Anim
BattleScript_MicleBerryActivateRet_Ripen:
	waitabilitypopup
	call BattleScript_AbilityPopUpScripting
BattleScript_MicleBerryActivateRet_Anim:
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_BERRY
	printstring STRINGID_MICLEBERRYACTIVATES
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	removeitem BS_SCRIPTING
	waitabilitypopup
	return

BattleScript_JabocaRowapBerryActivates::
	call BattleScript_ItemPopUpScripting
	jumpifability BS_TARGET, ABILITY_RIPEN, BattleScript_JabocaRowapBerryActivate_Ripen
	goto BattleScript_JabocaRowapBerryActivate_Anim
BattleScript_JabocaRowapBerryActivate_Ripen:
	waitabilitypopup
	call BattleScript_AbilityPopUp
BattleScript_JabocaRowapBerryActivate_Anim:
	jumpifabsent BS_TARGET, BattleScript_JabocaRowapBerryActivate_Dmg   @ dont play the animation for a fainted target
	playanimation BS_TARGET, B_ANIM_HELD_ITEM_BERRY
	waitanimation
BattleScript_JabocaRowapBerryActivate_Dmg:
	call BattleScript_HurtAttacker
	destroyitempopup
	removeitem BS_TARGET
	return

BattleScript_RemoveTerrain::
	removeterrain
	playanimation BS_ATTACKER, B_ANIM_RESTORE_BG
	printfromtable gTerrainStringIds
	waitmessage B_WAIT_TIME_LONG
	return


BattleScript_StickyBarbTransfer::
	playanimation BS_TARGET, B_ANIM_ITEM_STEAL
	printstring STRINGID_STICKYBARBTRANSFER
	waitmessage B_WAIT_TIME_LONG
	removeitem BS_TARGET
	return

BattleScript_RedCardActivationNoSwitch::
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_EFFECT
	printstring STRINGID_REDCARDACTIVATE
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	removeitem BS_SCRIPTING
	return

BattleScript_RedCardActivates::
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_EFFECT
	printstring STRINGID_REDCARDACTIVATE
	waitmessage B_WAIT_TIME_LONG
	jumpifvolatile BS_EFFECT_BATTLER, VOLATILE_ROOT, BattleScript_RedCardIngrain
	jumpifability BS_EFFECT_BATTLER, ABILITY_SUCTION_CUPS, BattleScript_RedCardSuctionCups
	jumpifability BS_EFFECT_BATTLER, ABILITY_IMMOBILE_FEEDER, BattleScript_RedCardImmobileFeeder
	removeitem BS_SCRIPTING
	setbyte sSWITCH_CASE, B_SWITCH_RED_CARD
	forcerandomswitch BattleScript_RedCardEnd
	@ changes the current battle script. the rest happens in BattleScript_RoarSuccessSwitch, if switch is successful
BattleScript_RedCardIngrain:
	printstring STRINGID_PKMNANCHOREDITSELF
BattleScript_RedCardIngrainContinue:
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	removeitem BS_SCRIPTING
	goto BattleScript_RedCardEnd
BattleScript_RedCardImmobileFeeder:
	printstring STRINGID_IMMOBILEFEEDERHELDFIRM
	goto BattleScript_RedCardIngrainContinue
BattleScript_RedCardSuctionCups:
	printstring STRINGID_PKMNANCHORSITSELFWITH
	goto BattleScript_RedCardIngrainContinue
BattleScript_RedCardEnd:
	return

BattleScript_EjectItemActivates::
	makevisible BS_ATTACKER
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_EFFECT
	printstring STRINGID_EJECTBUTTONACTIVATE
	waitmessage B_WAIT_TIME_LONG
	destroyitempopup
	removeitem BS_SCRIPTING
	makeinvisible BS_SCRIPTING
	returntoball BS_SCRIPTING, FALSE
	switchoutabilities BS_SCRIPTING
	return

BattleScript_EjectPackActivates_SendReplacement::
	call BattleScript_EjectItemActivates
	goto BattleScript_QueuedSwitchOpenPartyScreen

BattleScript_DoesntAffectScripting::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_ITDOESNTAFFECTSCR
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_PastelVeilActivates::
	setbyte gBattleCommunication, 0
	setbyte gBattleCommunication + 1, 0
	savetarget
	copybyte gBattlerTarget, gEffectBattler
BattleScript_PastelVeil_TryCurePoison:
	jumpifstatus BS_TARGET, STATUS1_POISON | STATUS1_TOXIC_POISON, BattleScript_PastelVeilCurePoison
	goto BattleScript_PastelVeilLoopIncrement
BattleScript_PastelVeilCurePoison:
	jumpifbyte CMP_NOT_EQUAL, gBattleCommunication + 1, 0x0, BattleScript_PastelVeilCurePoisonNoPopUp
	call BattleScript_AbilityPopUp
	setbyte gBattleCommunication + 1, 1
BattleScript_PastelVeilCurePoisonNoPopUp: @ Only show Pastel Veil pop up once if it cures two mons
	copybyte gEffectBattler, gBattlerTarget
	printfromtable gSwitchInAbilityStringIds
	waitmessage B_WAIT_TIME_LONG
	curestatus BS_TARGET
	updatestatusicon BS_TARGET
BattleScript_PastelVeilLoopIncrement:
	jumpifbyte CMP_NOT_EQUAL, gBattleCommunication, 0x0, BattleScript_PastelVeilEnd
	addbyte gBattleCommunication, 1
	jumpifnoally BS_TARGET, BattleScript_PastelVeilEnd
	setallytonexttarget BattleScript_PastelVeil_TryCurePoison
	goto BattleScript_PastelVeilEnd
BattleScript_PastelVeilEnd:
	restoretarget
	return

BattleScript_NeutralizingGasExits::
    copybyte sSAVED_BATTLER, sBATTLER
    copybyte sSAVED_BATTLER_2, gEffectBattler
    pause B_WAIT_TIME_SHORT
    printstring STRINGID_NEUTRALIZINGGASOVER
    waitmessage B_WAIT_TIME_LONG
    savebattlerorderindex
    setbyte gBattlerOrderIndex, 0
    sortbattlers
BattleScript_NeutralizingGasExitsLoop:
    copyarraywithindex gEffectBattler, gBattlersBySpeed, gBattlerOrderIndex, 1
    jumpifabilitycantbereactivated BS_EFFECT_BATTLER, BattleScript_NeutralizingGasExitsLoopIncrement
    switchinabilities BS_EFFECT_BATTLER
BattleScript_NeutralizingGasExitsLoopIncrement:
    addbyte gBattlerOrderIndex, 1
    jumpifbytenotequal gBattlerOrderIndex, gBattlersCount, BattleScript_NeutralizingGasExitsLoop
    restorebattlerorderindex
    copybyte sBATTLER, sSAVED_BATTLER
    copybyte gEffectBattler, sSAVED_BATTLER_2
    return

BattleScript_Pickpocket::
	call BattleScript_AbilityPopUp
	call BattleScript_ItemSteal
	return

BattleScript_SymbiosisActivates::
	call BattleScript_AbilityPopUpScripting
	printstring STRINGID_SYMBIOSISITEMPASS
	waitmessage B_WAIT_TIME_LONG
	tryactivateabilitywithabilityshield BS_EFFECT_BATTLER, FALSE
	return

BattleScript_MoveEffectSetWeather::
	playanimation 0, B_ANIM_SET_WEATHER
	printfromtable gMoveWeatherChangeStringIds
	waitmessage B_WAIT_TIME_LONG
	call BattleScript_ActivateWeatherAbilities
	return

BattleScript_MoveEffectSetTerrain::
	printfromtable gTerrainStringIds
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_ATTACKER, B_ANIM_RESTORE_BG
	call BattleScript_ActivateTerrainEffects
	return

BattleScript_PrintCoinsScattered:
	printstring STRINGID_COINSSCATTERED
	return

BattleScript_TormentEnds::
	printstring STRINGID_TORMENTEDNOMORE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_EffectRaiseCritAnim::
	raisecritstatchangeanim BS_EFFECT_BATTLER
	printstring STRINGID_PKMNGETTINGPUMPED
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_PokemonCantUseTheMove::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_BUTPOKEMONCANTUSETHEMOVE
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd


BattleScript_BattlerAvoidedAttack::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_BATTLERAVOIDEDATTACK
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_EffBattlerAvoidedAttack::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_EFFBATTLERAVOIDEDATTACK
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_TargetProtected::
	pause B_WAIT_TIME_SHORT
	playanimation BS_SCRIPTING, B_ANIM_PROTECTED_ITSELF
	waitanimation
	printstring STRINGID_PKMNPROTECTEDITSELF
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_UnseenFist::
	copybyte gBattlerAbility, gBattlerAttacker
	call BattleScript_AbilityPopUp
BattleScript_CouldntFullyProtect::
	printstring STRINGID_COULDNTFULLYPROTECT
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_BerserkGene::
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_EFFECT, sB_ANIM_ARG1
	trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_ITEM
	destroyitempopup
	jumpifability BS_SCRIPTING, ABILITY_OWN_TEMPO, BattleScript_BerserkGene_OwnTempoPrevents
	jumpifsafeguard BattleScript_BerserkGene_SafeguardProtected
	seteffectprimary BS_SCRIPTING, BS_SCRIPTING, MOVE_EFFECT_CONFUSION
	jumpifvolatile BS_SCRIPTING, VOLATILE_CONFUSION, BattleScript_BerserkGene_Confuse
	goto BattleScript_BerserkGene_End
BattleScript_BerserkGene_SafeguardProtected::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_PKMNUSEDSAFEGUARD
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_BerserkGene_End
BattleScript_BerserkGene_OwnTempoPrevents:
	pause B_WAIT_TIME_SHORT
	call BattleScript_AbilityPopUpScripting
	printstring STRINGID_PKMNPREVENTSCONFUSIONWITH
	waitmessage B_WAIT_TIME_LONG
BattleScript_BerserkGene_End:
	removeitem BS_SCRIPTING
	return

BattleScript_BerserkGene_Confuse::
	volatileanimation BS_SCRIPTING, VOLATILE_CONFUSION
	printstring STRINGID_PKMNWASCONFUSED
	waitmessage B_WAIT_TIME_LONG
    goto BattleScript_BerserkGene_End

BattleScript_BoosterEnergy::
	call BattleScript_ItemPopUpScripting
	playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_EFFECT, sB_ANIM_ARG1
	destroyitempopup
	call BattleScript_AbilityPopUpScripting
	printstring STRINGID_BOOSTERENERGYACTIVATES
	waitmessage B_WAIT_TIME_MED
	printstring STRINGID_STATWASHEIGHTENED
	waitmessage B_WAIT_TIME_MED
	removeitem BS_SCRIPTING
	return

BattleScript_SleepClauseBlocked::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_BLOCKEDBYSLEEPCLAUSE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SleepClausePrevents::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_BLOCKEDBYSLEEPCLAUSE
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_QuestionForfeitBattle::
	printselectionstring STRINGID_QUESTIONFORFEITBATTLE
	forfeityesnobox
	endselectionscript

BattleScript_ForfeitBattleGaveMoney::
	jumpifbattletype BATTLE_TYPE_DRAFT_HOUSE, BattleScript_DraftHouseWinner
	getmoneyreward
.if B_WHITEOUT_MONEY >= GEN_4
	printstring STRINGID_PLAYERWHITEOUT2_TRAINER
.else
	printstring STRINGID_PLAYERWHITEOUT3
.endif
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_Attackstring::
	printattackstring
	waitmessage B_WAIT_TIME_SHORT
	return

BattleScript_SubmoveAttackstring::
	printattackstring
	pause B_WAIT_TIME_LONG
	attackanimation
	waitanimation
	setcalledmove
	return

BattleScript_SleepTalkAttackstring::
	printattackstring
	pause B_WAIT_TIME_LONG
	printstring STRINGID_PKMNFASTASLEEP
	waitmessage B_WAIT_TIME_LONG
	statusanimation BS_ATTACKER
	attackanimation
	waitanimation
	setcalledmove
	return

BattleScript_MetronomeAttackstring::
	printattackstring
	pause B_WAIT_TIME_LONG
	attackanimation
	waitanimation
	setcalledmove
	printstring STRINGID_WAGGLINGAFINGER
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_NaturePowerAttackstring::
	printattackstring
	pause B_WAIT_TIME_SHORT
	setcalledmove
	printstring STRINGID_NATUREPOWERTURNEDINTO
	waitmessage B_WAIT_TIME_LONG
	return

BattleScript_SwapFromSubstitute::
	jumpifvolatile BS_SCRIPTING, VOLATILE_SUBSTITUTE, BattleScript_SwapFromSubstituteContinue
	goto BattleScript_SwapFromSubstituteReturn
BattleScript_SwapFromSubstituteContinue:
	playanimation BS_SCRIPTING, B_ANIM_SWAP_FROM_SUBSTITUTE
	waitanimation
BattleScript_SwapFromSubstituteReturn:
	return

BattleScript_SwapToSubstitute::
	jumpifvolatile BS_SCRIPTING, VOLATILE_SUBSTITUTE, BattleScript_SwapToSubstituteContinue
	goto BattleScript_SwapToSubstituteReturn
BattleScript_SwapToSubstituteContinue:
	playanimation BS_SCRIPTING, B_ANIM_SWAP_TO_SUBSTITUTE
	waitanimation
BattleScript_SwapToSubstituteReturn:
	return

BattleScript_TooScaredToMove::
	printstring STRINGID_MONTOOSCAREDTOMOVE
	waitmessage B_WAIT_TIME_LONG
	playanimation BS_ATTACKER, B_ANIM_MON_SCARED
	goto BattleScript_MoveEnd

BattleScript_GhostGetOutGetOut::
	printstring STRINGID_GHOSTGETOUTGETOUT
	playanimation BS_ATTACKER, B_ANIM_GHOST_GET_OUT
	goto BattleScript_MoveEnd

BattleScript_SilphScopeUnveiled::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_SILPHSCOPEUNVEILED
	waitstate
	playanimation BS_OPPONENT1, B_ANIM_SILPH_SCOPED
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_GHOSTWASMAROWAK
	waitmessage B_WAIT_TIME_LONG
	end

BattleScript_WildBattleVictory::
	playfaintcry BS_TARGET
	waitcry
	jumpifnoballs BattleScript_WildBattleVictoryRet
	printstring STRINGID_VICTORYCATCH
	setbyte gBattleCommunication, 0
	catchornot
	jumpifbyte CMP_NOT_EQUAL, gBattleCommunication + 1, 0, BattleScript_WildBattleVictoryRet
	catchaftervictory
	return

BattleScript_WildBattleVictoryRet:
	handlefailedvictorycatch
	return

BattleScript_BelchFails::
	pause B_WAIT_TIME_SHORT
	printstring STRINGID_BELCHCANTSELECT
	waitmessage B_WAIT_TIME_LONG
	goto BattleScript_MoveEnd

BattleScript_SpeedySentry::
    call BattleScript_AbilityPopUp
    saveattacker
    copybyte gBattlerAttacker, gBattlerAbility
    trystatchanges BS_ATTACKER, STAT_CHANGE_BYPASS_SUBSTITUTE
    restoreattacker
    callnative BS_SpeedySentrySwitch
    goto BattleScript_MoveEnd

BattleScript_SpeedySentrySwitch::
    returntoball BS_SCRIPTING, FALSE
    switchoutabilities BS_SCRIPTING
    return

BattleScript_NaughtyOrNice::
    call BattleScript_AbilityPopUp
    printstring STRINGID_NAUGHTYORNICE
    waitmessage B_WAIT_TIME_LONG
BattleScript_NaughtyOrNiceLoop:
    callnative BS_NaughtyOrNiceNext
    .byte FALSE
    .4byte BattleScript_NaughtyOrNiceFaints
    healthbarupdate BS_EFFECT_BATTLER
    datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
    goto BattleScript_NaughtyOrNiceLoop
BattleScript_NaughtyOrNiceFaints:
    callnative BS_NaughtyOrNiceNext
    .byte TRUE
    .4byte BattleScript_NaughtyOrNiceEnd
    tryfaintmon BS_EFFECT_BATTLER
    goto BattleScript_NaughtyOrNiceFaints
BattleScript_NaughtyOrNiceEnd:
    return

BattleScript_UnstoppableRoll::
    call BattleScript_AbilityPopUp
    trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_CERTAIN
    return

BattleScript_ForestWeirding::
    call BattleScript_AbilityPopUp
    playanimation BS_SCRIPTING, B_ANIM_TRICK_ROOM
    waitanimation
    printstring STRINGID_FORESTWEIRDING
    waitmessage B_WAIT_TIME_LONG
    goto BattleScript_TryRoomServiceLoop

BattleScript_CopyrightFraud::
    call BattleScript_AbilityPopUp
    callnative BS_CopyrightFraud
    printstring STRINGID_COPYRIGHTFRAUD
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_ThunderRunnerTerrain::
    call BattleScript_AbilityPopUp
    trybattlerstatchange BS_SCRIPTING, STAT_CHANGE_CERTAIN
    return

BattleScript_PurifyingNomad::
    call BattleScript_AbilityPopUp
    callnative BS_PurifyingNomad
    waitstate
    callnative BS_PurifyingNomadIcons
    printstring STRINGID_PURIFYINGNOMAD
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_GoldenRainbow::
    call BattleScript_AbilityPopUp
    saveattacker
    copybyte gBattlerAttacker, sBATTLER
    callnative BS_GoldenRainbowPrepare
    tryrevivalblessing
    waitstate
    printstring STRINGID_PKMNREVIVEDREADYTOFIGHT
    waitmessage B_WAIT_TIME_LONG
    jumpifbyte CMP_EQUAL, gBattleCommunication, TRUE, BattleScript_GoldenRainbowSendOut
    restoreattacker
    return
BattleScript_GoldenRainbowSendOut:
    callnative BS_GoldenRainbowSendOutBegin
    getswitchedmondata BS_SCRIPTING
    switchindataupdate BS_SCRIPTING
    hpthresholds BS_SCRIPTING
    switchinanim BS_SCRIPTING, FALSE, FALSE
    waitstate
    switchineffects BS_SCRIPTING
    switchinevents
    callnative BS_GoldenRainbowSendOutEnd
    restoreattacker
    return

BattleScript_ToxicDust::
    saveattacker
    savetarget
    call BattleScript_AbilityPopUp
BattleScript_ToxicDustLoop:
    callnative BS_ToxicDustNext
    .4byte BattleScript_ToxicDustEnd
    goto BattleScript_ToxicDustLoop
BattleScript_ToxicDustEnd:
    restoretarget
    restoreattacker
    return

BattleScript_SilkSprayer::
    saveattacker
    copybyte gBattlerAttacker, gEffectBattler
    call BattleScript_AbilityPopUp
    printstring STRINGID_SILKSPRAYER
    waitmessage B_WAIT_TIME_LONG
    trystatchanges BS_ATTACKER, STAT_CHANGE_NO_FLAGS
    copybyte gBattlerAbility, gBattlerAttacker
    destroyabilitypopup
    restoreattacker
    return

BattleScript_NectarHoarder::
    call BattleScript_AbilityPopUp
    playanimation BS_SCRIPTING, B_ANIM_HELD_ITEM_BERRY
    waitanimation
    printstring STRINGID_NECTARHOARDER
    waitmessage B_WAIT_TIME_LONG
    callnative BS_NectarHoarderHeal
    trystatchanges BS_SCRIPTING, STAT_CHANGE_IGNORE_SELF
    return

BattleScript_GulpUpEntry::
    call BattleScript_AbilityPopUp
    printstring STRINGID_GULPUP
    waitmessage B_WAIT_TIME_LONG
    trystatchanges BS_SCRIPTING, STAT_CHANGE_IGNORE_SELF
    return

BattleScript_GulpUpSwitch::
    call BattleScript_AbilityPopUp
    callnative BS_GulpUpBattler
    .byte FALSE
    returntoball BS_SCRIPTING, FALSE
    switchoutabilities BS_SCRIPTING
    callnative BS_GulpUpBattler
    .byte TRUE
    returntoball BS_SCRIPTING, FALSE
    switchoutabilities BS_SCRIPTING
    callnative BS_GulpUpBattler
    .byte FALSE
    openpartyscreen BS_SCRIPTING, BattleScript_GulpUpSwitchEnd
    waitstate
    switchhandleorder BS_SCRIPTING, 2
    callnative BS_GulpUpBattler
    .byte TRUE
    openpartyscreen BS_SCRIPTING, BattleScript_GulpUpSwitchEnd
    waitstate
    switchhandleorder BS_SCRIPTING, 2
    callnative BS_GulpUpBattler
    .byte FALSE
    call BattleScript_GulpUpSendReplacement
    callnative BS_GulpUpBattler
    .byte TRUE
    call BattleScript_GulpUpSendReplacement
    switchinevents
BattleScript_GulpUpSwitchEnd:
    return

BattleScript_GulpUpSendReplacement:
    getswitchedmondata BS_SCRIPTING
    switchindataupdate BS_SCRIPTING
    hpthresholds BS_SCRIPTING
    printstring STRINGID_SWITCHINMON
    switchinanim BS_SCRIPTING, FALSE, TRUE
    waitstate
    switchineffects BS_SCRIPTING
    return

BattleScript_GulpUpForcedWithdraw::
    callnative BS_GulpUpBattler
    .byte TRUE
    returntoball BS_SCRIPTING, FALSE
    waitstate
    switchoutabilities BS_SCRIPTING
    callnative BS_GulpUpRestoreScripting
    return

BattleScript_GulpUpForcedReplacement::
    savetarget
    copybyte gBattlerTarget, sBATTLER
    getswitchedmondata BS_SCRIPTING
    switchindataupdate BS_SCRIPTING
    hpthresholds BS_SCRIPTING
    printstring STRINGID_PKMNWASDRAGGEDOUT
    switchinanim BS_SCRIPTING, FALSE, FALSE
    waitstate
    switchineffects BS_SCRIPTING
    switchinevents
    restoretarget
    return

BattleScript_SnotRocks::
    saveattacker
    savetarget
    call BattleScript_AbilityPopUp
BattleScript_SnotRocksLoop:
    callnative BS_SnotRocksNext
    .4byte BattleScript_SnotRocksEnd
    goto BattleScript_SnotRocksLoop
BattleScript_SnotRocksEnd:
    restoretarget
    restoreattacker
    return

BattleScript_TrapjawActivates::
    call BattleScript_AbilityPopUp
    printstring STRINGID_TRAPJAWTRAPPED
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_TrapjawTurnDmg::
    printstring STRINGID_TRAPJAWHURT
    waitmessage B_WAIT_TIME_LONG
    goto BattleScript_DoTurnDmg

BattleScript_SignalBoosts::
    saveattacker
    savetarget
    call BattleScript_AbilityPopUp
BattleScript_SignalBoostLoop:
    callnative BS_SignalBoostNext
    .4byte BattleScript_SignalBoostEnd
    trystatchanges BS_EFFECT_BATTLER, STAT_CHANGE_IGNORE_SELF
    goto BattleScript_SignalBoostLoop
BattleScript_SignalBoostEnd:
    restoretarget
    restoreattacker
    return

BattleScript_ThornsEmbraceEntry::
    saveattacker
    savetarget
    call BattleScript_AbilityPopUp
BattleScript_ThornsEmbraceEntryLoop:
    callnative BS_ThornsEmbraceNext
    .4byte BattleScript_EntryAbilityTargetsEnd
    call BattleScript_MoveEffectAttract
    goto BattleScript_ThornsEmbraceEntryLoop
BattleScript_EntryAbilityTargetsEnd:
    restoretarget
    restoreattacker
    return

BattleScript_EntryBinding::
    saveattacker
    savetarget
    call BattleScript_AbilityPopUp
BattleScript_EntryBindingLoop:
    callnative BS_EntryBindingNext
    .4byte BattleScript_EntryAbilityTargetsEnd
    printfromtable gWrappedStringIds
    waitmessage B_WAIT_TIME_LONG
    goto BattleScript_EntryBindingLoop

BattleScript_BlazingCaldera::
    call BattleScript_AbilityPopUp
    call BattleScript_SeaOfFireActivates
    return

BattleScript_ThornsEmbraceGrass::
    saveattacker
    savetarget
    call BattleScript_AbilityPopUp
    callnative BS_ThornsTrap
    callnative BS_ThornsPoison
    restoretarget
    restoreattacker
    return

BattleScript_PearlPower::
    call BattleScript_AbilityPopUp
    printstring STRINGID_PEARLPOWER
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_DizzyingDance::
    saveattacker
    savetarget
    call BattleScript_AbilityPopUp
BattleScript_DizzyingDanceLoop:
    callnative BS_DizzyingDanceNext
    .4byte BattleScript_DizzyingDanceEnd
    call BattleScript_MoveEffectConfusion
    goto BattleScript_DizzyingDanceLoop
BattleScript_DizzyingDanceEnd:
    restoretarget
    restoreattacker
    return

BattleScript_FanTheFlames::
    saveattacker
    savetarget
    copybyte gBattlerTarget, gEffectBattler
    copybyte gBattlerAttacker, sBATTLER
    call BattleScript_AbilityPopUp
    playanimation BS_ATTACKER, B_ANIM_FAN_THE_FLAMES
    waitanimation
    trystatchanges BS_ATTACKER, STAT_CHANGE_BYPASS_SUBSTITUTE
    restoretarget
    restoreattacker
    return

BattleScript_Permafrost::
    saveattacker
    savetarget
    copybyte gBattlerAttacker, sBATTLER
    call BattleScript_AbilityPopUp
BattleScript_PermafrostLoop:
    callnative BS_PermafrostNext
    .4byte BattleScript_PermafrostEnd
    trystatchanges BS_ATTACKER, STAT_CHANGE_BYPASS_SUBSTITUTE
    goto BattleScript_PermafrostLoop
BattleScript_PermafrostEnd:
    restoretarget
    restoreattacker
    return

BattleScript_AncientRubble::
    call BattleScript_AbilityPopUp
    jumpifbyte CMP_EQUAL, gBattleCommunication + MULTISTRING_CHOOSER, 2, BattleScript_AncientRubbleSpikes
    printstring STRINGID_POINTEDSTONESFLOAT
    waitmessage B_WAIT_TIME_LONG
    jumpifbyte CMP_EQUAL, gBattleCommunication + MULTISTRING_CHOOSER, 1, BattleScript_AncientRubbleEnd
BattleScript_AncientRubbleSpikes:
    printstring STRINGID_SPIKESSCATTERED
    waitmessage B_WAIT_TIME_LONG
BattleScript_AncientRubbleEnd:
    return

BattleScript_SkyAdjudicator::
    call BattleScript_AbilityPopUp
    printstring STRINGID_SKYADJUDICATOR
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_MatchmakerDrain::
    saveattacker
    savetarget
    copybyte gBattlerAttacker, sBATTLER
    call BattleScript_AbilityPopUp
    callnative BS_ApexDrainNext
    .byte 0
    .4byte BattleScript_ApexDrainEnd
    trystatchanges BS_ATTACKER, STAT_CHANGE_BYPASS_SUBSTITUTE
    callnative BS_ApexDrainFinish
    .byte 0
    trybattlerstatchange BS_ATTACKER, STAT_CHANGE_NO_FLAGS
    goto BattleScript_ApexDrainEnd

BattleScript_VoidHorror::
    saveattacker
    savetarget
    copybyte gBattlerAttacker, sBATTLER
    call BattleScript_AbilityPopUp
BattleScript_VoidHorrorLoop:
    callnative BS_ApexDrainNext
    .byte 1
    .4byte BattleScript_VoidHorrorHealing
    trystatchanges BS_ATTACKER, STAT_CHANGE_BYPASS_SUBSTITUTE
    callnative BS_ApexDrainFinish
    .byte 1
    goto BattleScript_VoidHorrorLoop
BattleScript_VoidHorrorHealing:
    callnative BS_VoidHorrorHeal
BattleScript_ApexDrainEnd:
    restoretarget
    restoreattacker
    return

BattleScript_AbyssalJawsDive::
    call BattleScript_AbilityPopUp
    playmoveanimation MOVE_DIVE
    waitanimation
    printstring STRINGID_PKMNHIDUNDERWATER
    waitmessage B_WAIT_TIME_LONG
    goto BattleScript_MoveEnd

BattleScript_AbyssalJawsEmerge::
    makevisible BS_ATTACKER
    waitstate
    return

BattleScript_MasterPuppetry::
    call BattleScript_AbilityPopUp
    printstring STRINGID_MASTERPUPPETRY
    waitmessage B_WAIT_TIME_LONG
    healthbarupdate BS_EFFECT_BATTLER
    datahpupdate BS_EFFECT_BATTLER, ASSURANCE_IGNORE
    tryfaintmon BS_EFFECT_BATTLER
    return

BattleScript_PuppetryAttention::
    call BattleScript_AbilityPopUp
    printstring STRINGID_PUPPETRYATTENTION
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_TallyMeBananaGrows::
    call BattleScript_AbilityPopUp
    printstring STRINGID_GREWBANANA
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_TallyMeBananaHeals::
    call BattleScript_AbilityPopUp
    jumpifbyte CMP_EQUAL, gBattleCommunication + MULTISTRING_CHOOSER, 2, BattleScript_BananaThree
    jumpifbyte CMP_EQUAL, gBattleCommunication + MULTISTRING_CHOOSER, 1, BattleScript_BananaTwo
    printstring STRINGID_BANANAHEALEDONE
    goto BattleScript_BananaMessageEnd
BattleScript_BananaTwo:
    printstring STRINGID_BANANAHEALEDTWO
    goto BattleScript_BananaMessageEnd
BattleScript_BananaThree:
    printstring STRINGID_BANANAHEALEDTHREE
BattleScript_BananaMessageEnd:
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_BellsOfDeath::
    saveattacker
    savetarget
    copybyte gBattlerAttacker, sBATTLER
    call BattleScript_AbilityPopUp
    playmoveanimation MOVE_PERISH_SONG
    waitanimation
BattleScript_BellsOfDeathLoop:
    callnative BS_BellsOfDeathNext
    .4byte BattleScript_BellsOfDeathEnd
    goto BattleScript_BellsOfDeathLoop
BattleScript_BellsOfDeathEnd:
    restoretarget
    restoreattacker
    return

BattleScript_CalamityHerald::
    call BattleScript_AbilityPopUp
    printstring STRINGID_METEORAPPROACHING
    waitmessage B_WAIT_TIME_LONG
    return

BattleScript_Pondshaker::
    saveattacker
    savetarget
    copybyte gBattlerAttacker, sBATTLER
    copybyte gBattlerTarget, sBATTLER
    call BattleScript_AbilityPopUp
    playanimation BS_ATTACKER, B_ANIM_PONDSHAKER
    waitanimation
    printstring STRINGID_FIREWEAKENED
    waitmessage B_WAIT_TIME_LONG
    printstring STRINGID_ELECTRICITYWEAKENED
    waitmessage B_WAIT_TIME_LONG
    restoretarget
    restoreattacker
    return

BattleScript_AncientEffigy::
    saveattacker
    savetarget
    call BattleScript_AbilityPopUp
BattleScript_AncientEffigyLoop:
    callnative BS_AncientEffigyNext
    .4byte BattleScript_EntryAbilityTargetsEnd
    healthbarupdate BS_TARGET
    datahpupdate BS_TARGET, FALSE
    tryfaintmon BS_TARGET
    goto BattleScript_AncientEffigyLoop

BattleScript_HighlyAdaptiveImmune::
    call BattleScript_ColorChangeActivates
    goto BattleScript_DoesntAffectScripting

BattleScript_ImmobileFeederPreventsSwitch::
    pause B_WAIT_TIME_SHORT
    call BattleScript_AbilityPopUp
    printstring STRINGID_IMMOBILEFEEDERHELDFIRM
    waitmessage B_WAIT_TIME_LONG
    return
