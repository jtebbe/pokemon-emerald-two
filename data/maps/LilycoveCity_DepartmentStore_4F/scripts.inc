LilycoveCity_DepartmentStore_4F_MapScripts::
	.byte 0

LilycoveCity_DepartmentStore_4F_EventScript_Gentleman::
	msgbox LilycoveCity_DepartmentStore_4F_Text_AttackOrDefenseTM, MSGBOX_NPC
	end

LilycoveCity_DepartmentStore_4F_EventScript_Woman::
	msgbox LilycoveCity_DepartmentStore_4F_Text_SupportTMs, MSGBOX_NPC
	end

LilycoveCity_DepartmentStore_4F_EventScript_Youngster::
	msgbox LilycoveCity_DepartmentStore_4F_Text_PokemonOnlyHaveFourMoves, MSGBOX_NPC
	end

LilycoveCity_DepartmentStore_4F_EventScript_ClerkLeft::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart LilycoveCity_DepartmentStore_4F_Pokemart_AttackTMs
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
LilycoveCity_DepartmentStore_4F_Pokemart_AttackTMs:
	.2byte ITEM_TM_FIRE_BLAST
	.2byte ITEM_TM_THUNDER
	.2byte ITEM_TM_BLIZZARD
	.2byte ITEM_TM_HYPER_BEAM
	.2byte ITEM_TM_GIGA_IMPACT
	.2byte ITEM_TM_BLAST_BURN
	.2byte ITEM_TM_HYDRO_CANNON
	.2byte ITEM_TM_FRENZY_PLANT
	.2byte ITEM_TM_OUTRAGE
	.2byte ITEM_TM_HURRICANE
	.2byte ITEM_TM_BUG_BUZZ
	.2byte ITEM_TM_STEEL_BEAM
	.2byte ITEM_TM_GYRO_BALL
	.2byte ITEM_TM_MISTY_EXPLOSION
	.2byte ITEM_TM_DOUBLE_EDGE
	.2byte ITEM_TM_HARD_PRESS
	.2byte ITEM_TM_PSYCHIC_NOISE
	.2byte ITEM_TM_FLING
	.2byte ITEM_TM_SHADOW_CLAW
	.2byte ITEM_TM_DRAGON_ASCENT
	.2byte ITEM_TM_ORIGIN_PULSE
	.2byte ITEM_TM_BOREAL_BLAST
	.2byte ITEM_TM_SERRATED_SLICE
	.2byte ITEM_TM_DAZZLING_DASH
	.2byte ITEM_TM_MIND_CRUSH
	.2byte ITEM_TM_HAUNTING_SHRIEKS
	.2byte ITEM_TM_VOLTAIC_RUSH
	.2byte ITEM_TM_SUNBLOOM
	.2byte ITEM_TM_INFERNAL_FISTS
	.2byte ITEM_TM_FRIGID_CLAWS
	.2byte ITEM_TM_CREEPING_CUTS
	.2byte ITEM_TM_FIERCE_RUSHDOWN
	.2byte ITEM_TM_GEMSHOT
	.2byte ITEM_TM_HARSH_ZEPHYR
	.2byte ITEM_TM_CLOTHESLINE
	.2byte ITEM_TM_ANGSTY_SCREAM
	pokemartlistend

LilycoveCity_DepartmentStore_4F_EventScript_ClerkRight::
	lock
	faceplayer
	message gText_HowMayIServeYou
	waitmessage
	pokemart LilycoveCity_DepartmentStore_4F_Pokemart_DefenseTMs
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
LilycoveCity_DepartmentStore_4F_Pokemart_DefenseTMs:
	.2byte ITEM_TM_CHARM
	.2byte ITEM_TM_COACHING
	.2byte ITEM_TM_REFLECT
	.2byte ITEM_TM_LIGHT_SCREEN
	.2byte ITEM_TM_ELECTRIC_TERRAIN
	.2byte ITEM_TM_PSYCHIC_TERRAIN
	.2byte ITEM_TM_GRASSY_TERRAIN
	.2byte ITEM_TM_MISTY_TERRAIN
	.2byte ITEM_TM_HAZE
	.2byte ITEM_TM_PAIN_SPLIT
	.2byte ITEM_TM_PSYCH_UP
	.2byte ITEM_TM_ENDEAVOR
	.2byte ITEM_TM_METAL_SOUND
	.2byte ITEM_TM_CURSE
	.2byte ITEM_TM_UPPER_HAND
	.2byte ITEM_TM_SNOWSCAPE
	.2byte ITEM_TM_HEAL_PULSE
	.2byte ITEM_TM_DARK_IMITATION
	.2byte ITEM_TM_SIMPLIFY
	.2byte ITEM_TM_MUD_BATH
	.2byte ITEM_TM_INVERSION
	pokemartlistend

LilycoveCity_DepartmentStore_4F_Text_AttackOrDefenseTM:
	.string "Hmm…\p"
	.string "An attacking move…\n"
	.string "Or a defensive move…\p"
	.string "It's no easy matter to decide which TM\n"
	.string "moves should be taught to Pokémon…$"

LilycoveCity_DepartmentStore_4F_Text_SupportTMs:
	.string "I came in for Snowscape, but now I\n"
	.string "want Heal Pulse, too!\p"
	.string "The clerk on the right sells both.$"

LilycoveCity_DepartmentStore_4F_Text_PokemonOnlyHaveFourMoves:
	.string "I'd like to get all the different TMs,\n"
	.string "but a Pokémon learns only four moves.$"

