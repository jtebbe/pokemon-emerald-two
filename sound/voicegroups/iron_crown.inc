@ The low-string part reaches MIDI 33, below the stock table's first key (36).
@ Extend only this song's mapping, reusing the stock string samples/envelopes.
keysplit iron_crown_strings
	split 0, 69
	split 1, 81
	split 2, 128

voice_group iron_crown
	voice_keysplit_all voicegroup_rs_drumset @ program 0
	voice_keysplit voicegroup_iron_crown_piano, keysplit_piano @ program 1
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 2
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 3
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 4
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 5
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 6
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 7
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 8
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 9
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 10
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 11
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 12
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 13
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_tubular_bell, 255, 216, 90, 180 @ program 14
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 15
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 16
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 17
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 18
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 19
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 20
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 21
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 22
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 23
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 24
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 25
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 26
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 27
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 28
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 29
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 30
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 31
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 32
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_fingered_bass, 255, 253, 0, 149 @ program 33
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 34
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 35
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 36
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 37
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 38
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 39
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 40
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 41
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 42
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 43
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 44
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_pizzicato_strings, 255, 216, 0, 165 @ program 45
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 46
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_timpani, 255, 246, 0, 180 @ program 47
	voice_keysplit voicegroup_iron_crown_strings, keysplit_iron_crown_strings @ program 48
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 49
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 50
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 51
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 52
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 53
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 54
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 55
	voice_keysplit voicegroup_trumpet_keysplit, keysplit_trumpet @ program 56
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 57
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 58
	voice_square_1 60, 0, 0, 2, 0, 0, 15, 0 @ program 59
	voice_keysplit voicegroup_french_horn_keysplit, keysplit_french_horn @ program 60

@ Shorter piano releases reserve voices for the melody, strings and battle SFX.
voice_group iron_crown_piano
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_piano1_48, 255, 252, 0, 168
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_piano1_60, 255, 250, 0, 168
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_piano1_72, 255, 250, 0, 168
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_piano1_84, 255, 247, 0, 168

@ Keep the fast string part articulated without accumulating long release tails.
voice_group iron_crown_strings
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_string_ensemble_60, 255, 0, 255, 144
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_string_ensemble_72, 255, 0, 255, 144
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_string_ensemble_84, 255, 0, 255, 144
