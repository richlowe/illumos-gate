#
# This file and its contents are supplied under the terms of the
# Common Development and Distribution License (the "License").
# You may not use this file except in compliance with the License.
#
# You can obtain a copy of the license at usr/src/OPENSOLARIS.LICENSE
# or http://www.opensolaris.org/os/licensing.  See the License for the
# specific language governing permissions and limitations under the License.
#
# When distributing Covered Code, include this CDDL HEADER in each
# file and include the License file at usr/src/OPENSOLARIS.LICENSE.
# If applicable, add the following below this CDDL HEADER, with the
# fields enclosed by brackets "[]" replaced with your own identifying
# information: Portions Copyright [yyyy] [name of copyright owner]
#
# CDDL HEADER END
#
#
# Copyright 2026 Michael van der Westhuizen
#

#
# aarch64 pmbr build rules
#
# There is no BIOS boot on aarch64: nothing executes x86 boot code.
#
# /boot/pmbr is still needed though, since mkfs_pcfs uses it as the default FAT
# volume boot record and fdisk and rmformat use it as the default master boot
# record.  All three of these users either fail or silently do nothing when
# this file is not present.
#
# Synthesise a sector that behaves like the i386 pmbr before installboot has
# patched in a stage2 location.  The sector just prints "No boot loader" and
# halts if a BIOS ever runs it.
#
# The sector itself is the standard FAT VBR layout.  A short jump over the
# BPB area, which mkfs_pcfs stamps, then the boot code at offset 0x5a, zeros to
# offset 510, and the boot signature.
#
# The code is:
#
# start:	jmp code		; eb 58 90, over the BPB
#		.org 0x5a
# code:		cld
#		cli
#		xorw %ax, %ax
#		movw %ax, %ds
#		movw %ax, %ss
#		movw $0x7c00, %sp
#		sti
#		movw $msg, %si
# 1:		lodsb
#		testb %al, %al
#		jz 2f
#		movb $0xe, %ah
#		movw $7, %bx
#		int $0x10
#		jmp 1b
# 2:		hlt
#		jmp 2b
# msg:		.asciz "No boot loader\r\n"
#
# Generating it with printf avoids needing an x86 assembler in the aarch64
# build, which can be hosted on either architecture.
#
include $(SRC)/Makefile.master
include $(SRC)/boot/Makefile.inc

PROG=		pmbr

FILEMODE=	0444

all: $(PROG)

install: $(PROG:%=$(ROOT_BOOT)/%)

$(PROG):
	printf '\353\130\220' > $@
	dd if=/dev/zero bs=1 count=87 >> $@ 2>/dev/null
	printf '\374\372\061\300\216\330\216\320\274\000\174\373' >> $@
	printf '\276\172\174\254\204\300\164\011\264\016\273\007' >> $@
	printf '\000\315\020\353\362\364\353\375' >> $@
	printf 'No boot loader\r\n\000' >> $@
	dd if=/dev/zero bs=1 count=371 >> $@ 2>/dev/null
	printf '\125\252' >> $@

clobber: clean

clean:
	$(RM) $(PROG)

$(ROOT_BOOT)/%: %
	$(INS.file)
