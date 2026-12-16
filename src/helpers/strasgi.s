; Spec: SPRAB89A 8.2 and 8.3 Table 16 - __c6xabi_strasgi and __c6xabi_strasgi_64plus(int32 *dst, const int32 *src,
; uint32 cnt): cnt bytes, a multiple of 4 and at least 28, copied word by word from src (B4) to dst (A4), both
; word-aligned and apart. TI's compilers call it for every structure copy above a few words, at every level; RTS6x
; 1.10 had none (RTS6x 1.11, 2026-12-16). It may change A30, A31, B30, B31, ILC and RILC and nothing else - its
; own arguments included - so the count lives in B0, kept on the stack for the copy and given back as it was.
; Interrupts stay enabled: every step is one instruction, and the stack is written below SP only after SP moves.
	.global	__c6xabi_strasgi
	.global	__c6xabi_strasgi_64plus
	.text
__c6xabi_strasgi:
__c6xabi_strasgi_64plus:
	STW	.D2T2	B0, *B15--[2]
	MV	.L1	A4, A31
	MV	.L2	B4, B31
	SHRU	.S1	A6, 2, A30
	MV	.L2X	A30, B0
strasgi_word:
	LDW	.D2T1	*B31++, A30
	ADD	.L2	-1, B0, B0
	NOP	4
	STW	.D1T1	A30, *A31++
	[B0]	B	.S2	strasgi_word
	NOP	5
	LDW	.D2T2	*++B15[2], B0
	NOP	4
	B	.S2	B3
	NOP	5
