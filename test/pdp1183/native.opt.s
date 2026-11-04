.globl	_main
.text
_main:
~~main:
jsr	r5,csv
mov	$L4,(sp)
jsr	pc,*$_printf
clr	r0
jmp	cret
.globl
.data
L4:.byte 150,145,154,154,157,54,40,167,157,162,154,144,12,0
