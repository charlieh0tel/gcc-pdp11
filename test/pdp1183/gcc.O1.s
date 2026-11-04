	.text
	.data
LC_0:
	.byte 0150,0145,0154,0154,0157,054,040,0167,0157,0162,0154,0144,012,0
	.text
	.even
	.globl	_main
_main:
	setd
	seti
	jsr	pc,___main
	mov	$LC_0,-(sp)
	jsr	pc,_printf
	add	$02,sp
	clr	r0
	rts	pc
