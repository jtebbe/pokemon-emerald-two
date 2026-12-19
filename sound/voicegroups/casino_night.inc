voice_group casino_night
	voice_keysplit_all voicegroup_casino_night_drums @ 0, custom drum kit
	.space (5 - 1) * 12
	voice_directsound 60, 0, DirectSoundWaveData_sd90_classical_detuned_ep1_low, 255, 188, 128, 188 @ 5, electric piano
	.space (33 - 6) * 12
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_fingered_bass, 255, 244, 155, 150 @ 33, fingered bass
	.space (61 - 34) * 12
	voice_keysplit voicegroup_trumpet_keysplit, keysplit_trumpet @ 61, brass section
	.space (80 - 62) * 12
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_square_wave, 255, 0, 255, 96 @ 80, square lead
	.space (90 - 81) * 12
	voice_directsound 60, 0, DirectSoundWaveData_sc88pro_organ2, 96, 215, 144, 165 @ 90, pop synth

voice_group casino_night_drums, 26
	voice_directsound_no_resample 60, 64, DirectSoundWaveData_sc88pro_rnd_kick, 255, 0, 255, 220 @ 26, kick
	.space (31 - 27) * 12
	voice_directsound 60, 64, DirectSoundWaveData_sc88pro_rnd_snare, 255, 0, 255, 210 @ 31, snare
	.space 12
	voice_directsound_no_resample 60, 55, DirectSoundWaveData_sc88pro_tr909_hand_clap, 255, 0, 255, 192 @ 33, clap accent
	.space (42 - 34) * 12
	voice_directsound_no_resample 60, 77, DirectSoundWaveData_unknown_close_hihat, 255, 127, 0, 188 @ 42, closed hi-hat
