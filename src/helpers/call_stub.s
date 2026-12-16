; Spec: SPRAB89A 8.2 and 8.3 Table 16 - __c6xabi_call_stub: TI's compilers, optimising for size, branch here with the
; function to call in B31 and the return address in B3, so that A0 A1 A2 A6 A7 B0 B1 B2 B4 B5 B6 B7 survive the call
; without the caller saving them. RTS6x 1.10 had none (RTS6x 1.11, 2026-12-16). They are stored below SP in the
; ABI's order, the function is called, and they are loaded back before the return to B3.
	.global	__c6xabi_call_stub
	.text
__c6xabi_call_stub:
	STW	.D2T1	A2, *B15--[2]
	STDW	.D2T1	A7:A6, *B15--
	STDW	.D2T1	A1:A0, *B15--
	STDW	.D2T2	B7:B6, *B15--
	STDW	.D2T2	B5:B4, *B15--
	STDW	.D2T2	B1:B0, *B15--
	STDW	.D2T2	B3:B2, *B15--
	MVKL	.S2	call_stub_back, B3
	MVKH	.S2	call_stub_back, B3
	B	.S2	B31
	NOP	5
call_stub_back:
	LDDW	.D2T2	*++B15, B3:B2
	LDDW	.D2T2	*++B15, B1:B0
	LDDW	.D2T2	*++B15, B5:B4
	LDDW	.D2T2	*++B15, B7:B6
	LDDW	.D2T1	*++B15, A1:A0
	LDDW	.D2T1	*++B15, A7:A6
	LDW	.D2T1	*++B15[2], A2
	NOP	4
	B	.S2	B3
	NOP	5
