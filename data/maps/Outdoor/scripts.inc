Outdoor_MapScripts::
    .byte 0

Outdoor_EventScript_Maria::
    lock
    faceplayer
    msgbox Outdoor_Text_MariaWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_MariaInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_MariaDecline
    msgbox Outdoor_Text_MariaAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_MARIA
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_MARIA, Outdoor_Text_MariaDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_MariaDecline::
    msgbox Outdoor_Text_MariaDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_EventScript_Alexandre::
    lock
    faceplayer
    msgbox Outdoor_Text_AlexandreWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_AlexandreInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_AlexandreDecline
    msgbox Outdoor_Text_AlexandreAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_ALEXANDRE
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_ALEXANDRE, Outdoor_Text_AlexandreDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_AlexandreDecline::
    msgbox Outdoor_Text_AlexandreDecline, MSGBOX_DEFAULT
Outdoor_EventScript_Done::
    release
    end

Outdoor_Text_MariaWelcome:
    .string "Hi! You're here to try the demo\n"
    .string "right? Welcome!$"

Outdoor_Text_MariaInvite:
    .string "I have a more early-oriented\n"
    .string "team you can fight against.\p"
    .string "Would you like to give it a try?$"

Outdoor_Text_MariaAccept:
    .string "Splendid, let's give it a shot!$"

Outdoor_Text_MariaDecline:
    .string "That's okay! Come find me again\n"
    .string "if you want to battle.$"

Outdoor_Text_MariaDefeat:
    .string "Wow! You're getting the hang of\n"
    .string "things.$"

Outdoor_Text_AlexandreWelcome:
    .string "Heya! Happy you're here to try\n"
    .string "the demo.$"

Outdoor_Text_AlexandreInvite:
    .string "I have a postgame-oriented team\n"
    .string "you can battle it out with.\p"
    .string "Wanna give it a shot?$"

Outdoor_Text_AlexandreAccept:
    .string "Alright! Let's do this!$"

Outdoor_Text_AlexandreDecline:
    .string "Don't worry, I'm not going\n"
    .string "anywhere! Come find me later\l"
    .string "if you want.$"

Outdoor_Text_AlexandreDefeat:
    .string "Heh, what a show!$"

Outdoor_EventScript_Herschel::
    lock
    faceplayer
    msgbox Outdoor_Text_HerschelWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_HerschelInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_HerschelDecline
    msgbox Outdoor_Text_HerschelAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_HERSCHEL
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_HERSCHEL, Outdoor_Text_HerschelDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_HerschelDecline::
    msgbox Outdoor_Text_HerschelDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_HerschelWelcome:
    .string "Fufufu. Welcome.$"

Outdoor_Text_HerschelInvite:
    .string "Would you like to give this battle\n"
    .string "veteran a show?$"

Outdoor_Text_HerschelDecline:
    .string "I'll be here for as long as these old\n"
    .string "bones allow.$"

Outdoor_Text_HerschelAccept:
    .string "As you wish.$"

Outdoor_Text_HerschelDefeat:
    .string "Seems the younger generation will be\n"
    .string "just fine.$"


Outdoor_EventScript_Gertrude::
    lock
    faceplayer
    msgbox Outdoor_Text_GertrudeWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_GertrudeInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_GertrudeDecline
    msgbox Outdoor_Text_GertrudeAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_GERTRUDE
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_GERTRUDE, Outdoor_Text_GertrudeDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_GertrudeDecline::
    msgbox Outdoor_Text_GertrudeDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_GertrudeWelcome:
    .string "My husband prefers to fight with\n"
    .string "stronger pokemon.$"

Outdoor_Text_GertrudeInvite:
    .string "But hey, how would you like to try\n"
    .string "some younger ones?$"

Outdoor_Text_GertrudeDecline:
    .string "Come back when you have time, I'll\n"
    .string "still be here.$"

Outdoor_Text_GertrudeAccept:
    .string "As you wish.$"

Outdoor_Text_GertrudeDefeat:
    .string "Fufufu! Well done.$"


Outdoor_EventScript_Dan::
    lock
    faceplayer
    msgbox Outdoor_Text_DanWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_DanInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_DanDecline
    msgbox Outdoor_Text_DanAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_DAN
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_DAN, Outdoor_Text_DanDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_DanDecline::
    msgbox Outdoor_Text_DanDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_DanWelcome:
    .string "Oh hey! Sorry, I was looking for bugs.$"

Outdoor_Text_DanInvite:
    .string "You wanna see how strong mine are?$"

Outdoor_Text_DanDecline:
    .string "Aww...$"

Outdoor_Text_DanAccept:
    .string "Yay! Let me show you!$"

Outdoor_Text_DanDefeat:
    .string "Darn... maybe the hack maker needs to\n"
    .string "buff them more!$"


Outdoor_EventScript_Joshua::
    lock
    faceplayer
    msgbox Outdoor_Text_JoshuaWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_JoshuaInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_JoshuaDecline
    msgbox Outdoor_Text_JoshuaAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_JOSHUA
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_JOSHUA, Outdoor_Text_JoshuaDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_JoshuaDecline::
    msgbox Outdoor_Text_JoshuaDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_JoshuaWelcome:
    .string "A fellow poke-lover?! Hey!.$"

Outdoor_Text_JoshuaInvite:
    .string "Wanna show off your partners?$"

Outdoor_Text_JoshuaDecline:
    .string "Come on! Don't keep them all to\n"
    .string "yourself!$"

Outdoor_Text_JoshuaAccept:
    .string "Hooray! I'll show you mine too!$"

Outdoor_Text_JoshuaDefeat:
    .string "Wow, your partners are great!$"


Outdoor_EventScript_Edward::
    lock
    faceplayer
    msgbox Outdoor_Text_EdwardWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_EdwardInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_EdwardDecline
    msgbox Outdoor_Text_EdwardAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_EDWARD
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_EDWARD, Outdoor_Text_EdwardDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_EdwardDecline::
    msgbox Outdoor_Text_EdwardDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_EdwardWelcome:
    .string "Well good day to you!$"

Outdoor_Text_EdwardInvite:
    .string "Would you like to engage in battle\n"
    .string "with me?$"

Outdoor_Text_EdwardDecline:
    .string "Do not worry, I shall be waiting.$"

Outdoor_Text_EdwardAccept:
    .string "Wonderful! Let us begin.$"

Outdoor_Text_EdwardDefeat:
    .string "A fine match. I thank you.$"


Outdoor_EventScript_Audrey::
    lock
    faceplayer
    msgbox Outdoor_Text_AudreyWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_AudreyInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_AudreyDecline
    msgbox Outdoor_Text_AudreyAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_AUDREY
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_AUDREY, Outdoor_Text_AudreyDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_AudreyDecline::
    msgbox Outdoor_Text_AudreyDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_AudreyWelcome:
    .string "A good Ranger stays ready for\n"
    .string "anything!$"

Outdoor_Text_AudreyInvite:
    .string "Care to see how our partners work\n"
    .string "together?$"

Outdoor_Text_AudreyDecline:
    .string "Take your time! We'll be right here.$"

Outdoor_Text_AudreyAccept:
    .string "Great! Let's show our teamwork!$"

Outdoor_Text_AudreyDefeat:
    .string "Now that's teamwork! Nicely done!$"


Outdoor_EventScript_Sharon::
    lock
    faceplayer
    msgbox Outdoor_Text_SharonWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_SharonInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_SharonDecline
    msgbox Outdoor_Text_SharonAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_SHARON
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_SHARON, Outdoor_Text_SharonDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_SharonDecline::
    msgbox Outdoor_Text_SharonDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_SharonWelcome:
    .string "Oh, a visitor! How delightful.$"

Outdoor_Text_SharonInvite:
    .string "Would you care for a rather elegant\n"
    .string "battle?$"

Outdoor_Text_SharonDecline:
    .string "Of course. Do come back when you're\n"
    .string "ready.$"

Outdoor_Text_SharonAccept:
    .string "Lovely! Let's make this a match to\n"
    .string "remember.$"

Outdoor_Text_SharonDefeat:
    .string "My, my! Such grace under pressure!$"


Outdoor_EventScript_Xiao::
    lock
    faceplayer
    msgbox Outdoor_Text_XiaoWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_XiaoInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_XiaoDecline
    msgbox Outdoor_Text_XiaoAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_XIAO
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_XIAO, Outdoor_Text_XiaoDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_XiaoDecline::
    msgbox Outdoor_Text_XiaoDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_XiaoWelcome:
    .string "I had a feeling you would come this\n"
    .string "way.$"

Outdoor_Text_XiaoInvite:
    .string "Shall we see what the future holds\n"
    .string "for our partners?$"

Outdoor_Text_XiaoDecline:
    .string "Then our battle is still in the future.$"

Outdoor_Text_XiaoAccept:
    .string "I see... Then let us begin.$"

Outdoor_Text_XiaoDefeat:
    .string "So that was the future... Impressive.$"


Outdoor_EventScript_Rachel::
    lock
    faceplayer
    msgbox Outdoor_Text_RachelWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_RachelInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_RachelDecline
    msgbox Outdoor_Text_RachelAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_RACHEL
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_RACHEL, Outdoor_Text_RachelDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_RachelDecline::
    msgbox Outdoor_Text_RachelDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_RachelWelcome:
    .string "Hehehe... Did you feel that chill?$"

Outdoor_Text_RachelInvite:
    .string "Would you like to meet the spirits at\n"
    .string "my side?$"

Outdoor_Text_RachelDecline:
    .string "They can wait... Can you?$"

Outdoor_Text_RachelAccept:
    .string "Hehehe! They're eager to meet you!$"

Outdoor_Text_RachelDefeat:
    .string "The spirits are impressed... So am I.$"


Outdoor_EventScript_Yancy::
    lock
    faceplayer
    msgbox Outdoor_Text_YancyWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_YancyInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_YancyDecline
    msgbox Outdoor_Text_YancyAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_YANCY
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_YANCY, Outdoor_Text_YancyDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_YancyDecline::
    msgbox Outdoor_Text_YancyDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_YancyWelcome:
    .string "Whew! Nothing beats a good hike!$"

Outdoor_Text_YancyInvite:
    .string "Got the stamina for a battle with me?$"

Outdoor_Text_YancyDecline:
    .string "Catch your breath! I'm not moving\n"
    .string "yet.$"

Outdoor_Text_YancyAccept:
    .string "That's the spirit! Let's get climbing!$"

Outdoor_Text_YancyDefeat:
    .string "You've got the strength to reach the\n"
    .string "top!$"


Outdoor_EventScript_Zack::
    lock
    faceplayer
    msgbox Outdoor_Text_ZackWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_ZackInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_ZackDecline
    msgbox Outdoor_Text_ZackAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_ZACK
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_ZACK, Outdoor_Text_ZackDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_ZackDecline::
    msgbox Outdoor_Text_ZackDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_ZackWelcome:
    .string "Hey! Ready to turn this demo up to\n"
    .string "eleven?$"

Outdoor_Text_ZackInvite:
    .string "Wanna jam with me and my partners?$"

Outdoor_Text_ZackDecline:
    .string "No worries! I'll keep warming up.$"

Outdoor_Text_ZackAccept:
    .string "All right! Let's bring the noise!$"

Outdoor_Text_ZackDefeat:
    .string "Whoa! That battle was a smash hit!$"


Outdoor_EventScript_Eric::
    lock
    faceplayer
    msgbox Outdoor_Text_EricWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_EricInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_EricDecline
    msgbox Outdoor_Text_EricAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_ERIC
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_ERIC, Outdoor_Text_EricDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_EricDecline::
    msgbox Outdoor_Text_EricDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_EricWelcome:
    .string "Hey! I've been studying all kinds of\n"
    .string "battle strategies.$"

Outdoor_Text_EricInvite:
    .string "Wanna help me test what I've learned?$"

Outdoor_Text_EricDecline:
    .string "Okay! I'll keep practicing until\n"
    .string "you're ready.$"

Outdoor_Text_EricAccept:
    .string "Awesome! Time for a practical exam!$"

Outdoor_Text_EricDefeat:
    .string "Whoa! I learned a lot from that\n"
    .string "battle!$"

Outdoor_EventScript_Tristan::
    lock
    faceplayer
    msgbox Outdoor_Text_TristanWelcome, MSGBOX_DEFAULT
    msgbox Outdoor_Text_TristanInvite, MSGBOX_YESNO
    goto_if_eq VAR_RESULT, NO, Outdoor_EventScript_TristanDecline
    msgbox Outdoor_Text_TristanAccept, MSGBOX_DEFAULT
    givepremadeparty PREMADE_VS_TRISTAN
    goto_if_eq VAR_RESULT, FALSE, Outdoor_EventScript_Done
    trainerbattle_no_intro TRAINER_TRISTAN, Outdoor_Text_TristanDefeat, isDouble=TRUE, continueScript=TRUE, skipFlagCheck=TRUE
    goto Outdoor_EventScript_Done

Outdoor_EventScript_TristanDecline::
    msgbox Outdoor_Text_TristanDecline, MSGBOX_DEFAULT
    goto Outdoor_EventScript_Done

Outdoor_Text_TristanWelcome:
    .string "Ah, a bite! Oh, it's you.$"

Outdoor_Text_TristanInvite:
    .string "Care to cast a line and see what\n"
    .string "my partners can reel in?$"

Outdoor_Text_TristanDecline:
    .string "No rush! I'll keep an eye on\n"
    .string "my line.$"

Outdoor_Text_TristanAccept:
    .string "You're hooked! Let's reel in\n"
    .string "a good battle!$"

Outdoor_Text_TristanDefeat:
    .string "Now that's a catch! You really\n"
    .string "reeled me in!$"

