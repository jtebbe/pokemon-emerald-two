BattleFrontier_Lounge2_MapScripts::
	.byte 0

@ Daily advice follows the next Brain milestone and the current roster or draft preferences.
BattleFrontier_Lounge2_EventScript_FrontierManiac::
	lock
	faceplayer
	goto_if_set FLAG_MET_BATTLE_FRONTIER_MANIAC, BattleFrontier_Lounge2_EventScript_AlreadyMetManiac
	setflag FLAG_MET_BATTLE_FRONTIER_MANIAC
	msgbox BattleFrontier_Lounge2_Text_FrontierManiacIntro, MSGBOX_DEFAULT
	goto BattleFrontier_Lounge2_EventScript_GiveAdvice
	end

BattleFrontier_Lounge2_EventScript_AlreadyMetManiac::
	msgbox BattleFrontier_Lounge2_Text_SwingByForTheLatestWord, MSGBOX_DEFAULT
	goto BattleFrontier_Lounge2_EventScript_GiveAdvice
	end

BattleFrontier_Lounge2_EventScript_GiveAdvice::
	special ShowFrontierManiacMessage
	waitmessage
	waitbuttonpress
	release
	end

BattleFrontier_Lounge2_EventScript_Maniac1::
	lock
	msgbox BattleFrontier_Lounge2_Text_NewsGatheringPower, MSGBOX_DEFAULT
	release
	end

BattleFrontier_Lounge2_EventScript_Maniac2::
	lock
	msgbox BattleFrontier_Lounge2_Text_AmazingPowersOfObservation, MSGBOX_DEFAULT
	release
	end

BattleFrontier_Lounge2_EventScript_Maniac3::
	lock
	msgbox BattleFrontier_Lounge2_Text_AmazingPowerOfPersuasion, MSGBOX_DEFAULT
	release
	end

BattleFrontier_Lounge2_EventScript_TriathleteF::
	msgbox BattleFrontier_Lounge2_Text_ThisPlaceIsScaringMe, MSGBOX_NPC
	end

BattleFrontier_Lounge2_Text_FrontierManiacIntro::
	.string "Howdy! When it comes to news about\n"
	.string "the Battle Frontier, I'm no. 1.\p"
	.string "You can think of me as\n"
	.string "the Frontier Maniac.\p"
	.string "Just checking, but you are a Trainer,\n"
	.string "isn't that right?\p"
	.string "I'll happily share the hottest news\n"
	.string "I gathered about the Battle Frontier.$"

BattleFrontier_Lounge2_Text_SwingByForTheLatestWord::
	.string "Howdy! Did you swing by to grill me\n"
	.string "about the latest word? Oh, all right!$"

BattleFrontier_Lounge2_Text_TowerTip::
	.string "Here's the word from the Tower!\n"
	.string "{STR_VAR_1}!\p"
	.string "Keep your streak going! Anabel\n"
	.string "steps in on clear number {STR_VAR_2}.\p"
	.string "Watch for these two on her team…\n"
	.string "{STR_VAR_3}!$"

BattleFrontier_Lounge2_Text_DomeTip::
	.string "Big news from the Battle Dome!\n"
	.string "{STR_VAR_1}!\p"
	.string "Tucker's in the final if you go\n"
	.string "for {STR_VAR_2} straight titles!\p"
	.string "I've seen his team sheet…\n"
	.string "{STR_VAR_3}!$"

BattleFrontier_Lounge2_Text_FactoryTip::
	.string "Today's tip from the Factory!\n"
	.string "{STR_VAR_1}!\p"
	.string "On clear number {STR_VAR_2} of your streak,\n"
	.string "you'll face Noland in match five!\p"
	.string "He has to rent his team, too.\n"
	.string "He favors {STR_VAR_3}!$"

BattleFrontier_Lounge2_Text_DraftTip::
	.string "Hot news from the Battle Palace!\p"
	.string "Go for {STR_VAR_2} titles in a row and\n"
	.string "Spenser joins your draft!\p"
	.string "He's keen on {STR_VAR_3}.\n"
	.string "Take a key pick before he does\l"
	.string "and see how he adapts!$"

BattleFrontier_Lounge2_Text_CasinoTip::
	.string "Here's my Battle Casino tip!\n"
	.string "{STR_VAR_1}!\p"
	.string "On clear number {STR_VAR_2} of your streak,\n"
	.string "Greta takes the final round!\p"
	.string "Two names to watch for…\n"
	.string "{STR_VAR_3}!$"

BattleFrontier_Lounge2_Text_PikeTip::
	.string "A tip for the Battle Pike!\p"
	.string "Go for {STR_VAR_2} clears in a row and\n"
	.string "every path leads to Lucy in\l"
	.string "room eleven!\p"
	.string "Save an answer for these two…\n"
	.string "{STR_VAR_3}!$"

BattleFrontier_Lounge2_Text_PyramidTip::
	.string "News from the Battle Pyramid!\p"
	.string "On climb number {STR_VAR_2} of your streak,\n"
	.string "Brandon guards the summit!\p"
	.string "I caught a glimpse of his team…\n"
	.string "{STR_VAR_3}!$"

BattleFrontier_Lounge2_Text_NewsGatheringPower::
	.string "What amazing news-gathering power!\n"
	.string "My mentor's like none other!$"

BattleFrontier_Lounge2_Text_AmazingPowersOfObservation::
	.string "What amazing powers of observation!\n"
	.string "My mentor's like none other!$"

BattleFrontier_Lounge2_Text_AmazingPowerOfPersuasion::
	.string "What amazing power of persuasion!\n"
	.string "My mentor's like none other!$"

BattleFrontier_Lounge2_Text_ThisPlaceIsScaringMe::
	.string "…What is this place?\n"
	.string "It's scaring me…$"

