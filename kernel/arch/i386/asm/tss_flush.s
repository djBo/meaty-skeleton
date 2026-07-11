[GLOBAL tss_flush]
tss_flush:
	mov ax, 0x28 ; mov ax, [esp+4]
	ltr ax
	ret
