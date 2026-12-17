#
# CDDL HEADER START
#
# The contents of this file are subject to the terms of the
# Common Development and Distribution License (the "License").
# You may not use this file except in compliance with the License.
#
# You can obtain a copy of the license at usr/src/OPENSOLARIS.LICENSE
# or http://www.opensolaris.org/os/licensing.
# See the License for the specific language governing permissions
# and limitations under the License.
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
# Copyright (c) 2010, Oracle and/or its affiliates. All rights reserved.
# Copyright 2012 Nexenta Systems, Inc. All rights reserved.
# Copyright 2014 Gary Mills
# Copyright 2019 Joyent, Inc.
# Copyright 2020 Peter Tribble.
# Copyright 2020 OmniOS Community Edition (OmniOSce) Association.
# Copyright 2026 Michael van der Westhuizen
#

file path=kernel/drv/$(ARCH)/devfdt
file path=kernel/drv/$(ARCH)/ecam
file path=kernel/drv/devfdt.conf
file path=kernel/misc/$(ARCH)/pcierc mode=0755
dir  path=platform/armv8
dir  path=platform/armv8/kernel
dir  path=platform/armv8/kernel/$(ARCH)
file path=platform/armv8/kernel/$(ARCH)/unix mode=0755 \
    pkg.depend.bypass-generate=dtracestubs
dir  path=platform/armv8/kernel/dacf
dir  path=platform/armv8/kernel/dacf/$(ARCH)
file path=platform/armv8/kernel/dacf/$(ARCH)/consconfig_dacf mode=0755
dir  path=platform/armv8/kernel/drv
dir  path=platform/armv8/kernel/drv/$(ARCH)
file path=platform/armv8/kernel/drv/$(ARCH)/acpiged
file path=platform/armv8/kernel/drv/$(ARCH)/acpinex
file path=platform/armv8/kernel/drv/$(ARCH)/acpipwrbtn
file path=platform/armv8/kernel/drv/$(ARCH)/arm_gtmr
file path=platform/armv8/kernel/drv/$(ARCH)/cpudrv
file path=platform/armv8/kernel/drv/$(ARCH)/cpunex
file path=platform/armv8/kernel/drv/$(ARCH)/efi
file path=platform/armv8/kernel/drv/$(ARCH)/efifb
file path=platform/armv8/kernel/drv/$(ARCH)/gicthree
file path=platform/armv8/kernel/drv/$(ARCH)/gictwo
file path=platform/armv8/kernel/drv/$(ARCH)/gicv2m
file path=platform/armv8/kernel/drv/$(ARCH)/gicv3_its
file path=platform/armv8/kernel/drv/$(ARCH)/ns16550a
file path=platform/armv8/kernel/drv/$(ARCH)/rootnex
file path=platform/armv8/kernel/drv/$(ARCH)/simple-bus
file path=platform/armv8/kernel/drv/acpiged.conf
file path=platform/armv8/kernel/drv/acpipwrbtn.conf
file path=platform/armv8/kernel/drv/cpudrv.conf
file path=platform/armv8/kernel/drv/efi.conf
file path=platform/armv8/kernel/drv/ns16550a.conf
dir  path=platform/armv8/kernel/misc
dir  path=platform/armv8/kernel/misc/$(ARCH)
file path=platform/armv8/kernel/misc/$(ARCH)/acpicppc group=sys mode=0755
file path=platform/armv8/kernel/misc/$(ARCH)/acpidev group=sys mode=0755
file path=platform/armv8/kernel/misc/$(ARCH)/acpipcc group=sys mode=0755
file path=platform/armv8/kernel/misc/$(ARCH)/cpuidle group=sys mode=0755
file path=platform/armv8/kernel/misc/$(ARCH)/ffa group=sys mode=0755
file path=platform/armv8/kernel/misc/$(ARCH)/gfx_private group=sys mode=0755
file path=platform/armv8/kernel/misc/$(ARCH)/pci_prd group=sys mode=0755
file path=platform/armv8/kernel/misc/$(ARCH)/pcie mode=0755
file path=platform/armv8/kernel/misc/$(ARCH)/platmod mode=0755
dir  path=platform/armv8/kernel/tod
dir  path=platform/armv8/kernel/tod/$(ARCH)
file path=platform/armv8/kernel/tod/$(ARCH)/efitod mode=0755
file path=platform/armv8/kernel/tod/$(ARCH)/pl03one mode=0755
file path=usr/lib/devfsadm/linkmod/SUNW_misc_link_aarch64.so
file path=usr/share/man/man4d/acpipcc.4d
file path=usr/share/man/man4d/devfdt.4d
file path=usr/share/man/man4d/ecam.4d
file path=usr/share/man/man4d/efi.4d
file path=usr/share/man/man4d/simple-bus.4d
driver name=acpiged alias=ACPI0013
driver name=acpinex alias=acpivirtnex
driver name=acpipwrbtn alias=PNP0C0C
driver name=arm_gtmr alias=arm,armv8-timer
driver name=cpudrv \
    alias=ACPI0007 \
    alias=arm,armv8 \
    alias=arm,c1-nano \
    alias=arm,c1-premium \
    alias=arm,c1-pro \
    alias=arm,c1-ultra \
    alias=arm,cortex-a320 \
    alias=arm,cortex-a34 \
    alias=arm,cortex-a35 \
    alias=arm,cortex-a510 \
    alias=arm,cortex-a520 \
    alias=arm,cortex-a520ae \
    alias=arm,cortex-a53 \
    alias=arm,cortex-a55 \
    alias=arm,cortex-a57 \
    alias=arm,cortex-a65 \
    alias=arm,cortex-a710 \
    alias=arm,cortex-a715 \
    alias=arm,cortex-a72 \
    alias=arm,cortex-a720 \
    alias=arm,cortex-a720ae \
    alias=arm,cortex-a725 \
    alias=arm,cortex-a73 \
    alias=arm,cortex-a75 \
    alias=arm,cortex-a76 \
    alias=arm,cortex-a77 \
    alias=arm,cortex-a78 \
    alias=arm,cortex-a78ae \
    alias=arm,cortex-a78c \
    alias=arm,cortex-x1 \
    alias=arm,cortex-x1c \
    alias=arm,cortex-x2 \
    alias=arm,cortex-x3 \
    alias=arm,cortex-x4 \
    alias=arm,cortex-x925 \
    alias=arm,neoverse-e1 \
    alias=arm,neoverse-n1 \
    alias=arm,neoverse-n2 \
    alias=arm,neoverse-n3 \
    alias=arm,neoverse-v1 \
    alias=arm,neoverse-v2 \
    alias=arm,neoverse-v3 \
    alias=arm,neoverse-v3ae
driver name=cpunex
driver name=devfdt perms="* 0400 root sys"
driver name=ecam alias=pci-host-ecam-generic
driver name=efi perms="* 0600 root sys" devlink=type=ddi_pseudo;name=efi\t\M0
driver name=efifb
driver name=gicthree alias=arm,gic-v3
driver name=gictwo \
    alias=arm,cortex-a15-gic \
    alias=arm,gic-400
driver name=gicv2m alias=arm,gic-v2m-frame
driver name=gicv3_its alias=arm,gic-v3-its
driver name=ns16550a \
    alias=ARMH0011 \
    alias=arm,pl011 perms="* 0666 root sys" perms="*,cu 0600 uucp uucp"
driver name=rootnex
driver name=simple-bus
