voice_group windmill_isle
	voice_keysplit_all voicegroup_windmill_isle_drums @ 0
	.space (5 - 1) * 12
	voice_directsound 60, 0, DirectSoundWaveData_sd90_classical_detuned_ep1_high, 255, 245, 96, 40 @ 5, electric piano
	.space (25 - 6) * 12
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_nylon_str_guitar, 255, 248, 75, 40 @ 25, acoustic guitar
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_nylon_str_guitar, 224, 252, 128, 16 @ 26, jazz guitar
	.space (32 - 27) * 12
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_fretless_bass, 255, 252, 125, 16 @ 32, bass
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_fingered_bass, 255, 243, 82, 16 @ 33, bass guitar
	.space (40 - 34) * 12
	voice_keysplit voicegroup_windmill_isle_strings, keysplit_strings @ 40
	.space (57 - 41) * 12
	voice_keysplit voicegroup_windmill_isle_brass, keysplit_french_horn @ 57
	.space (80 - 58) * 12
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_square_wave, 208, 235, 120, 16 @ 80, chip lead

@ Short releases keep the full arrangement within 14 Direct Sound voices.
voice_group windmill_isle_strings
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_string_ensemble_60, 255, 0, 255, 64
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_string_ensemble_72, 255, 0, 255, 64
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_string_ensemble_84, 255, 0, 255, 64

voice_group windmill_isle_brass
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_french_horn_60, 255, 248, 193, 40
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_french_horn_72, 255, 248, 193, 40

voice_group windmill_isle_drums, 28
	voice_directsound_no_resample 60, 55, DirectSoundWaveData_sc88pro_tr909_hand_clap, 255, 0, 255, 16 @ 28
	.space 12
	voice_directsound_no_resample 60, 54, DirectSoundWaveData_unknown_snare, 255, 0, 255, 16 @ 30
	voice_directsound_no_resample 60, 64, DirectSoundWaveData_sc88pro_rnd_snare, 255, 0, 255, 16 @ 31
	voice_directsound_no_resample 60, 70, DirectSoundWaveData_sc88pro_mute_high_conga, 255, 0, 255, 16 @ 32
	voice_directsound_no_resample 60, 58, DirectSoundWaveData_sc88pro_tr909_hand_clap, 255, 0, 255, 16 @ 33
	voice_directsound_no_resample 60, 70, DirectSoundWaveData_unknown_snare, 255, 0, 255, 16 @ 34
	voice_directsound_no_resample 60, 64, DirectSoundWaveData_sc88pro_rnd_kick, 255, 0, 255, 16 @ 35
	voice_directsound_no_resample 60, 64, DirectSoundWaveData_drum_and_percussion_kick, 255, 0, 255, 16 @ 36
	.space (40 - 37) * 12
	voice_directsound_no_resample 60, 64, DirectSoundWaveData_unknown_synth_snare, 255, 0, 255, 16 @ 40
	.space 12
	voice_directsound_no_resample 60, 77, DirectSoundWaveData_unknown_close_hihat, 255, 0, 255, 16 @ 42
	voice_directsound 52, 48, DirectSoundWaveData_sd90_ambient_tom, 255, 225, 55, 16 @ 43
	.space 12
	voice_directsound 56, 56, DirectSoundWaveData_sd90_ambient_tom, 255, 235, 64, 16 @ 45
	voice_directsound_no_resample 60, 78, DirectSoundWaveData_unknown_open_hihat, 255, 233, 64, 16 @ 46
	voice_directsound 60, 68, DirectSoundWaveData_sd90_ambient_tom, 255, 235, 64, 16 @ 47
	.space 12
	voice_directsound_no_resample 60, 54, DirectSoundWaveData_sc88pro_orchestra_cymbal_crash, 255, 240, 64, 16 @ 49
	.space 12
	voice_directsound_no_resample 60, 53, DirectSoundWaveData_dance_drums_ride_bell, 255, 218, 48, 16 @ 51
	.space (55 - 52) * 12
	voice_directsound_no_resample 60, 68, DirectSoundWaveData_sc88pro_tambourine, 255, 0, 255, 16 @ 55
	.space 12
	voice_directsound_no_resample 60, 72, DirectSoundWaveData_sc88pro_orchestra_cymbal_crash, 255, 240, 64, 16 @ 57
	.space 12
	voice_directsound 63, 74, DirectSoundWaveData_dance_drums_ride_bell, 255, 218, 48, 16 @ 59
	voice_directsound 66, 72, DirectSoundWaveData_sc88pro_mute_high_conga, 255, 0, 255, 16 @ 60
	voice_directsound 60, 60, DirectSoundWaveData_sc88pro_mute_high_conga, 255, 0, 255, 16 @ 61
	voice_directsound 64, 56, DirectSoundWaveData_sc88pro_open_low_conga, 255, 0, 255, 16 @ 62
	voice_directsound 60, 60, DirectSoundWaveData_sc88pro_open_low_conga, 255, 0, 255, 16 @ 63
	voice_directsound 56, 68, DirectSoundWaveData_sc88pro_open_low_conga, 255, 0, 255, 16 @ 64
	voice_directsound 66, 53, DirectSoundWaveData_sd90_ambient_tom, 255, 0, 255, 16 @ 65
	voice_directsound 58, 74, DirectSoundWaveData_sd90_ambient_tom, 255, 0, 255, 16 @ 66
	.space (72 - 67) * 12
	voice_directsound_no_resample 60, 56, DirectSoundWaveData_sc88pro_tambourine, 255, 0, 255, 16 @ 72
	.space (76 - 73) * 12
	voice_directsound_no_resample 60, 68, DirectSoundWaveData_ethnic_flavours_hyoushigi, 255, 0, 255, 16 @ 76
