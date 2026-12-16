; Spec: SPRAB89A 4.4.4.1, 8.2 and 8.3 Table 16 - __c6xabi_push_rts and __c6xabi_pop_rts, which TI's compilers call
; in place of a prolog and an epilog when they optimise for size (-ms2, -ms3); RTS6x 1.10 had neither (RTS6x 1.11,
; 2026-12-16). push_rts is called by CALLP into A3 and stores the 13 callee-saved registers and B3 below SP, 56 bytes,
; in the ABI's order: B14 at the old SP, then A15:A14, B13:B12, A13:A12, B11:B10, A11:A10, B3:B2 downwards.
; pop_rts loads them back, frees the 56 bytes and returns to the saved B3 - the caller of the function that pushed -
; through B31, changing no register Table 16 does not name.
	.global	__c6xabi_push_rts
	.global	__c6xabi_pop_rts
	.text
__c6xabi_push_rts:
	STW	.D2T2	B14, *B15--[2]
	STDW	.D2T1	A15:A14, *B15--
	STDW	.D2T2	B13:B12, *B15--
	STDW	.D2T1	A13:A12, *B15--
	STDW	.D2T2	B11:B10, *B15--
	STDW	.D2T1	A11:A10, *B15--
	STDW	.D2T2	B3:B2, *B15--
	B	.S2X	A3
	NOP	5
__c6xabi_pop_rts:
	LDDW	.D2T2	*++B15, B31:B30
	LDDW	.D2T1	*++B15, A11:A10
	LDDW	.D2T2	*++B15, B11:B10
	LDDW	.D2T1	*++B15, A13:A12
	LDDW	.D2T2	*++B15, B13:B12
	LDDW	.D2T1	*++B15, A15:A14
	LDW	.D2T2	*++B15[2], B14
	NOP	4
	B	.S2	B31
	NOP	5
