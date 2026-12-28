SootopolisCity_House3_MapScripts::
	.byte 0

SootopolisCity_House3_EventScript_Woman::
	lock
	faceplayer
	showmoneybox 0, 0
	msgbox SootopolisCity_House3_Text_ChangeBallOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SootopolisCity_House3_EventScript_DeclineBallService
	checkmoney 50000
	goto_if_eq VAR_RESULT, FALSE, SootopolisCity_House3_EventScript_NotEnoughMoneyBall
	msgbox SootopolisCity_House3_Text_ChooseMonForBall, MSGBOX_DEFAULT
	special ChoosePartyMon
	waitstate
	goto_if_eq VAR_0x8004, PARTY_NOTHING_CHOSEN, SootopolisCity_House3_EventScript_DeclineBallService
	specialvar VAR_RESULT, ScriptGetPartyMonSpecies
	goto_if_eq VAR_RESULT, SPECIES_EGG, SootopolisCity_House3_EventScript_CantUseOnEgg
	msgbox SootopolisCity_House3_Text_ChooseBall, MSGBOX_DEFAULT
	call SootopolisCity_House3_EventScript_PushBallChoices
	dynmultistack 1, 1, TRUE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	copyvar VAR_0x8005, VAR_RESULT
	callnative ScriptSetSelectedPartyMonBall
	goto_if_eq VAR_RESULT, 2, SootopolisCity_House3_EventScript_AlreadyInThatBall
	goto_if_eq VAR_RESULT, 0, SootopolisCity_House3_EventScript_BallServiceFailed
	removemoney 50000
	updatemoneybox
	msgbox SootopolisCity_House3_Text_BallChanged, MSGBOX_DEFAULT
	hidemoneybox
	release
	end

SootopolisCity_House3_EventScript_Girl::
	lock
	faceplayer
	showmoneybox 0, 0
	msgbox SootopolisCity_House3_Text_ShinyOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SootopolisCity_House3_EventScript_DeclineShinyService
	checkmoney 999999
	goto_if_eq VAR_RESULT, FALSE, SootopolisCity_House3_EventScript_NotEnoughMoneyShiny
	msgbox SootopolisCity_House3_Text_ChooseMonForShiny, MSGBOX_DEFAULT
	special ChoosePartyMon
	waitstate
	goto_if_eq VAR_0x8004, PARTY_NOTHING_CHOSEN, SootopolisCity_House3_EventScript_DeclineShinyService
	specialvar VAR_RESULT, ScriptGetPartyMonSpecies
	goto_if_eq VAR_RESULT, SPECIES_EGG, SootopolisCity_House3_EventScript_CantUseOnEgg
	callnative ScriptMakeSelectedPartyMonShiny
	goto_if_eq VAR_RESULT, 2, SootopolisCity_House3_EventScript_AlreadyShiny
	goto_if_eq VAR_RESULT, 0, SootopolisCity_House3_EventScript_ShinyServiceFailed
	removemoney 999999
	updatemoneybox
	msgbox SootopolisCity_House3_Text_MonMadeShiny, MSGBOX_DEFAULT
	hidemoneybox
	release
	end

SootopolisCity_House3_EventScript_DeclineBallService::
	msgbox SootopolisCity_House3_Text_BallComeAgain, MSGBOX_DEFAULT
	hidemoneybox
	release
	end

SootopolisCity_House3_EventScript_DeclineShinyService::
	msgbox SootopolisCity_House3_Text_ShinyComeAgain, MSGBOX_DEFAULT
	hidemoneybox
	release
	end

SootopolisCity_House3_EventScript_NotEnoughMoneyBall::
	msgbox SootopolisCity_House3_Text_NotEnoughMoneyBall, MSGBOX_DEFAULT
	hidemoneybox
	release
	end

SootopolisCity_House3_EventScript_NotEnoughMoneyShiny::
	msgbox SootopolisCity_House3_Text_NotEnoughMoneyShiny, MSGBOX_DEFAULT
	hidemoneybox
	release
	end

SootopolisCity_House3_EventScript_CantUseOnEgg::
	msgbox SootopolisCity_House3_Text_CantUseOnEgg, MSGBOX_DEFAULT
	hidemoneybox
	release
	end

SootopolisCity_House3_EventScript_AlreadyInThatBall::
	msgbox SootopolisCity_House3_Text_AlreadyInThatBall, MSGBOX_DEFAULT
	hidemoneybox
	release
	end

SootopolisCity_House3_EventScript_AlreadyShiny::
	msgbox SootopolisCity_House3_Text_AlreadyShiny, MSGBOX_DEFAULT
	hidemoneybox
	release
	end

SootopolisCity_House3_EventScript_BallServiceFailed::
	msgbox SootopolisCity_House3_Text_ServiceFailed, MSGBOX_DEFAULT
	hidemoneybox
	release
	end

SootopolisCity_House3_EventScript_ShinyServiceFailed::
	msgbox SootopolisCity_House3_Text_ServiceFailed, MSGBOX_DEFAULT
	hidemoneybox
	release
	end

SootopolisCity_House3_EventScript_PushBallChoices::
	dynmultipush SootopolisCity_House3_Text_BallStrange, 0
	dynmultipush SootopolisCity_House3_Text_BallPoke, 1
	dynmultipush SootopolisCity_House3_Text_BallGreat, 2
	dynmultipush SootopolisCity_House3_Text_BallUltra, 3
	dynmultipush SootopolisCity_House3_Text_BallMaster, 4
	dynmultipush SootopolisCity_House3_Text_BallPremier, 5
	dynmultipush SootopolisCity_House3_Text_BallHeal, 6
	dynmultipush SootopolisCity_House3_Text_BallNet, 7
	dynmultipush SootopolisCity_House3_Text_BallNest, 8
	dynmultipush SootopolisCity_House3_Text_BallDive, 9
	dynmultipush SootopolisCity_House3_Text_BallDusk, 10
	dynmultipush SootopolisCity_House3_Text_BallTimer, 11
	dynmultipush SootopolisCity_House3_Text_BallQuick, 12
	dynmultipush SootopolisCity_House3_Text_BallRepeat, 13
	dynmultipush SootopolisCity_House3_Text_BallLuxury, 14
	dynmultipush SootopolisCity_House3_Text_BallLevel, 15
	dynmultipush SootopolisCity_House3_Text_BallLure, 16
	dynmultipush SootopolisCity_House3_Text_BallMoon, 17
	dynmultipush SootopolisCity_House3_Text_BallFriend, 18
	dynmultipush SootopolisCity_House3_Text_BallLove, 19
	dynmultipush SootopolisCity_House3_Text_BallFast, 20
	dynmultipush SootopolisCity_House3_Text_BallHeavy, 21
	dynmultipush SootopolisCity_House3_Text_BallDream, 22
	dynmultipush SootopolisCity_House3_Text_BallSafari, 23
	dynmultipush SootopolisCity_House3_Text_BallSport, 24
	dynmultipush SootopolisCity_House3_Text_BallPark, 25
	dynmultipush SootopolisCity_House3_Text_BallBeast, 26
	dynmultipush SootopolisCity_House3_Text_BallCherish, 27
	return

SootopolisCity_House3_Text_ChangeBallOffer:
	.string "Hey trainer!\p"
	.string "For ¥50,000, I can place one of\n"
	.string "your Pokémon in any kind of Ball.\p"
	.string "Would you like to change a\n"
	.string "Pokémon's Ball?$"

SootopolisCity_House3_Text_ShinyOffer:
	.string "Hey trainer!\p"
	.string "For ¥999,999, I can make one of\n"
	.string "your Pokémon shimmer brilliantly.\p"
	.string "Would you like to make a\n"
	.string "Pokémon shiny?$"

SootopolisCity_House3_Text_ChooseMonForBall:
	.string "Which Pokémon should get a\n"
	.string "new Ball?$"

SootopolisCity_House3_Text_ChooseMonForShiny:
	.string "Which Pokémon should become\n"
	.string "shiny?$"

SootopolisCity_House3_Text_ChooseBall:
	.string "Which Ball should it be?$"

SootopolisCity_House3_Text_BallChanged:
	.string "Done!\n"
	.string "Your Pokémon is now in a {STR_VAR_1}.$"

SootopolisCity_House3_Text_MonMadeShiny:
	.string "Done!\n"
	.string "Your Pokémon is now shiny.$"

SootopolisCity_House3_Text_NotEnoughMoneyBall:
	.string "I'm sorry, but this service costs\n"
	.string "¥50,000.$"

SootopolisCity_House3_Text_NotEnoughMoneyShiny:
	.string "I'm sorry, but this service costs\n"
	.string "¥999,999.$"

SootopolisCity_House3_Text_CantUseOnEgg:
	.string "Oh, no.\n"
	.string "I can't do this to an Egg.$"

SootopolisCity_House3_Text_AlreadyInThatBall:
	.string "That Pokémon is already in a\n"
	.string "{STR_VAR_1}.$"

SootopolisCity_House3_Text_AlreadyShiny:
	.string "That Pokémon is already shiny.$"

SootopolisCity_House3_Text_ServiceFailed:
	.string "Sorry, I can't work with that\n"
	.string "Pokémon right now.$"

SootopolisCity_House3_Text_BallComeAgain:
	.string "Come back if you ever want a\n"
	.string "different Ball.$"

SootopolisCity_House3_Text_ShinyComeAgain:
	.string "Come back if you ever want your\n"
	.string "Pokémon to shine.$"

SootopolisCity_House3_Text_BallStrange:
	.string "Strange Ball$"

SootopolisCity_House3_Text_BallPoke:
	.string "Poké Ball$"

SootopolisCity_House3_Text_BallGreat:
	.string "Great Ball$"

SootopolisCity_House3_Text_BallUltra:
	.string "Ultra Ball$"

SootopolisCity_House3_Text_BallMaster:
	.string "Master Ball$"

SootopolisCity_House3_Text_BallPremier:
	.string "Premier Ball$"

SootopolisCity_House3_Text_BallHeal:
	.string "Heal Ball$"

SootopolisCity_House3_Text_BallNet:
	.string "Net Ball$"

SootopolisCity_House3_Text_BallNest:
	.string "Nest Ball$"

SootopolisCity_House3_Text_BallDive:
	.string "Dive Ball$"

SootopolisCity_House3_Text_BallDusk:
	.string "Dusk Ball$"

SootopolisCity_House3_Text_BallTimer:
	.string "Timer Ball$"

SootopolisCity_House3_Text_BallQuick:
	.string "Quick Ball$"

SootopolisCity_House3_Text_BallRepeat:
	.string "Repeat Ball$"

SootopolisCity_House3_Text_BallLuxury:
	.string "Luxury Ball$"

SootopolisCity_House3_Text_BallLevel:
	.string "Level Ball$"

SootopolisCity_House3_Text_BallLure:
	.string "Lure Ball$"

SootopolisCity_House3_Text_BallMoon:
	.string "Moon Ball$"

SootopolisCity_House3_Text_BallFriend:
	.string "Friend Ball$"

SootopolisCity_House3_Text_BallLove:
	.string "Love Ball$"

SootopolisCity_House3_Text_BallFast:
	.string "Fast Ball$"

SootopolisCity_House3_Text_BallHeavy:
	.string "Heavy Ball$"

SootopolisCity_House3_Text_BallDream:
	.string "Dream Ball$"

SootopolisCity_House3_Text_BallSafari:
	.string "Safari Ball$"

SootopolisCity_House3_Text_BallSport:
	.string "Sport Ball$"

SootopolisCity_House3_Text_BallPark:
	.string "Park Ball$"

SootopolisCity_House3_Text_BallBeast:
	.string "Beast Ball$"

SootopolisCity_House3_Text_BallCherish:
	.string "Cherish Ball$"
