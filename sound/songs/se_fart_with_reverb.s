	.include "MPlayDef.s"

	.equ	se_fart_with_reverb_grp, voicegroup_fart_with_reverb
	.equ	se_fart_with_reverb_pri, 4
	.equ	se_fart_with_reverb_rev, reverb_set+50
	.equ	se_fart_with_reverb_mvl, 100
	.equ	se_fart_with_reverb_key, 0
	.equ	se_fart_with_reverb_tbs, 1
	.equ	se_fart_with_reverb_exg, 1
	.equ	se_fart_with_reverb_cmp, 1

	.section .rodata
	.global	se_fart_with_reverb
	.align	2

@**************** Track 1 (Midi-Chn.1) ****************@

se_fart_with_reverb_1:
	.byte	KEYSH , se_fart_with_reverb_key+0
@ 000   ----------------------------------------
	.byte	TEMPO , 120*se_fart_with_reverb_tbs/2
	.byte		VOICE , 0
	.byte		VOL   , 127*se_fart_with_reverb_mvl/mxv
	.byte		N96   , Cn3 , v127
	.byte	W96
@ 001   ----------------------------------------
	.byte	FINE

@******************************************************@
	.align	2

se_fart_with_reverb:
	.byte	1	@ NumTrks
	.byte	0	@ NumBlks
	.byte	se_fart_with_reverb_pri	@ Priority
	.byte	se_fart_with_reverb_rev	@ Reverb.

	.word	se_fart_with_reverb_grp

	.word	se_fart_with_reverb_1

	.end
