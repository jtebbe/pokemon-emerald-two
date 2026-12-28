@ VAR_0x8004 here is used by ChangePokemonNickname
Common_EventScript_GetGiftMonPartySlot::
	getpartysize
	subvar VAR_RESULT, 1
	copyvar VAR_0x8004, VAR_RESULT
	return

Common_EventScript_NameReceivedBoxMon::
	fadescreen FADE_TO_BLACK
	special ChangeBoxPokemonNickname
	waitstate
	lock
	faceplayer
	return

Common_EventScript_MaybeNameReceivedPartyMon::
	call Common_EventScript_GetGiftMonPartySlot
	goto Common_EventScript_MaybeNameSelectedPartyMon

Common_EventScript_MaybeNameSelectedPartyMon::
	specialvar VAR_RESULT, Script_IsHardcoreNuzlockeEnabled
	goto_if_eq VAR_RESULT, TRUE, Common_EventScript_ForceNameSelectedPartyMon
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Common_EventScript_MaybeNamePokemonReturn

Common_EventScript_ForceNameSelectedPartyMon::
	call Common_EventScript_NameReceivedPartyMon
	specialvar VAR_RESULT, Script_IsNuzlockeSelectedPartyNicknameValid
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_SelectedPartyNicknameInvalid
	special Script_RegisterSelectedPartyNuzlockeFamily
	return

Common_EventScript_SelectedPartyNicknameInvalid::
	msgbox gText_NuzlockeNicknameRequired, MSGBOX_DEFAULT
	goto Common_EventScript_ForceNameSelectedPartyMon

Common_EventScript_MaybeNameReceivedBoxMon::
	specialvar VAR_RESULT, Script_IsHardcoreNuzlockeEnabled
	goto_if_eq VAR_RESULT, TRUE, Common_EventScript_ForceNameReceivedBoxMon
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Common_EventScript_MaybeNamePokemonReturn

Common_EventScript_ForceNameReceivedBoxMon::
	call Common_EventScript_NameReceivedBoxMon
	specialvar VAR_RESULT, Script_IsNuzlockeSelectedBoxNicknameValid
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_BoxNicknameInvalid
	special Script_RegisterSelectedBoxNuzlockeFamily
	return

Common_EventScript_BoxNicknameInvalid::
	msgbox gText_NuzlockeNicknameRequired, MSGBOX_DEFAULT
	goto Common_EventScript_ForceNameReceivedBoxMon

Common_EventScript_MaybeNamePokemonReturn::
	return

Common_EventScript_TransferredToPC::
	bufferboxname STR_VAR_1, VAR_PC_BOX_TO_SEND_MON
	bufferspeciesname STR_VAR_2, VAR_TEMP_TRANSFERRED_SPECIES
	call_if_unset FLAG_SYS_PC_LANETTE, EventScript_TransferredSomeonesPC
	call_if_set FLAG_SYS_PC_LANETTE, EventScript_TransferredLanettesPC
	return

EventScript_TransferredSomeonesPC::
	specialvar VAR_RESULT, ShouldShowBoxWasFullMessage
	goto_if_eq VAR_RESULT, TRUE, EventScript_SomeonesPCBoxFull
	msgbox gText_PkmnTransferredSomeonesPC, MSGBOX_DEFAULT
	return

EventScript_SomeonesPCBoxFull::
	specialvar VAR_RESULT, GetPCBoxToSendMon
	bufferboxname STR_VAR_3, VAR_RESULT
	msgbox gText_PkmnTransferredSomeonesPCBoxFull, MSGBOX_DEFAULT
	return

EventScript_TransferredLanettesPC::
	specialvar VAR_RESULT, ShouldShowBoxWasFullMessage
	goto_if_eq VAR_RESULT, TRUE, EventScript_LanettesPCBoxFull
	msgbox gText_PkmnTransferredLanettesPC, MSGBOX_DEFAULT
	return

EventScript_LanettesPCBoxFull::
	specialvar VAR_RESULT, GetPCBoxToSendMon
	bufferboxname STR_VAR_3, VAR_RESULT
	msgbox gText_PkmnTransferredLanettesPCBoxFull, MSGBOX_DEFAULT
	return

Common_EventScript_NoMoreRoomForPokemon::
	msgbox gText_NoMoreRoomForPokemon, MSGBOX_DEFAULT
	release
	end

gText_NuzlockeNicknameRequired::
	.string "A hardcore nuzlocke Pokémon\n"
	.string "needs a real nickname.$"
