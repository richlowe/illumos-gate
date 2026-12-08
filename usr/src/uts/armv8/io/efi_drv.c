/*
 * This file and its contents are supplied under the terms of the
 * Common Development and Distribution License ("CDDL"), version 1.0.
 * You may only use this file in accordance with the terms of version
 * 1.0 of the CDDL.
 *
 * A full copy of the text of the CDDL should have accompanied this
 * source.  A copy of the CDDL is also available via the Internet at
 * http://www.illumos.org/license/CDDL.
 */

/*
 * Copyright 2026 Argo Technology East
 * Copyright 2026 Michael van der Westhuizen
 */

/*
 * efi(4D) -- character pseudo-driver providing user-space access to
 * UEFI Runtime Services.
 *
 * The driver is a thin copyin/copyout shim over the kernel's
 * efi_get_variable(), efi_set_variable(), and
 * efi_get_next_variable_name() wrappers.  Those wrappers handle
 * all the heavy lifting: RT lock serialisation, TTBR0 page table
 * switching, FPU state management, dedicated firmware stack, and
 * on_trap fault protection.
 */

#include <sys/types.h>
#include <sys/errno.h>
#include <sys/conf.h>
#include <sys/modctl.h>
#include <sys/stat.h>
#include <sys/ddi.h>
#include <sys/sunddi.h>
#include <sys/open.h>
#include <sys/cred.h>
#include <sys/policy.h>
#include <sys/kmem.h>
#include <sys/efi.h>
#include <sys/efirt.h>
#include <sys/efiio.h>
#include <sys/machsystm.h>

/*
 * Sanity caps.  Names stay within a few dozen CHAR16; data is capped at
 * 1 MiB, which still admits large Secure Boot databases (db/dbx) while
 * bounding kmem usage and rejecting bogus sizes.
 */
#define	EFI_NAME_MAX	(1024 * sizeof (uint16_t))	/* 1024 CHAR16 */
#define	EFI_DATA_MAX	(1024 * 1024)			/* 1 MiB */

/*
 * Kernel-side working copy of a variable request.  The ABI struct
 * efi_var_ioc carries the name and data user addresses as uint64_t so
 * its layout is model-independent; this holds native kernel pointers to
 * the kmem_alloc()ed name and data buffers.
 */
struct efi_var_kbuf {
	uint16_t	*name;
	size_t		namesize;
	struct uuid	vendor;
	uint32_t	attrib;
	void		*data;
	size_t		datasize;
};

/* The dip of the one and only EFI device */
static dev_info_t *efi_dip;

/*
 * Translate an EFI status code to an errno value.
 */
static int
efi_status_to_errno(uint64_t status)
{
	switch (status) {
	case EFI_SUCCESS:
		return (0);
	case EFI_NOT_FOUND:
		return (ENOENT);
	case EFI_BUFFER_TOO_SMALL:
		return (EOVERFLOW);
	case EFI_OUT_OF_RESOURCES:
		return (ENOMEM);
	case EFI_UNSUPPORTED:
		return (ENOTSUP);
	case EFI_DEVICE_ERROR:
		return (EIO);
	case EFI_INVALID_PARAMETER:
		return (EINVAL);
	case EFI_SECURITY_VIOLATION:
		return (EACCES);
	case EFI_WRITE_PROTECTED:
		return (EROFS);
	default:
		return (EIO);
	}
}

static int
efi_open(dev_t *devp __unused, int flag __unused,
    int otyp, cred_t *cr __unused)
{
	if (otyp != OTYP_CHR) {
		return (EINVAL);
	}

	if (!efirt_is_active()) {
		return (ENXIO);
	}

	return (0);
}

static int
efi_close(dev_t dev __unused, int flag __unused,
    int otyp __unused, cred_t *cr __unused)
{
	return (0);
}

static int
efi_copyin_ioc(intptr_t arg, struct efi_var_ioc *ku, int mode)
{
	if (ddi_copyin((void *)arg, ku, sizeof (*ku), mode) != 0) {
		return (EFAULT);
	}

	return (0);
}

static int
efi_copyout_ioc(struct efi_var_ioc *ku, intptr_t arg, int mode)
{
	if (ddi_copyout(ku, (void *)arg, sizeof (*ku), mode) != 0) {
		return (EFAULT);
	}

	return (0);
}

/*
 * Translate a userland struct efi_var_ioc into kernel buffers.  The
 * caller is responsible for kmem_free()ing kbufp->name and (if
 * non-NULL) kbufp->data on return in the success case.  Callers should
 * use efi_free_var() to free this memory.
 *
 * On entry, ku is the userland snapshot.  On exit, kbufp->name and
 * kbufp->data point at kernel-allocated buffers; the userland pointers
 * are preserved in ku for copyout.
 */
static int
efi_copyin_var(struct efi_var_ioc *ku, struct efi_var_kbuf *kbufp, int mode)
{
	int rc;

	bzero(kbufp, sizeof (*kbufp));
	kbufp->namesize = ku->namesize;
	kbufp->vendor = ku->vendor;
	kbufp->attrib = ku->attrib;
	kbufp->datasize = ku->datasize;

	if (ku->namesize < sizeof (uint16_t) ||
	    ku->namesize % sizeof (uint16_t) != 0 ||
	    ku->namesize > EFI_NAME_MAX) {
		return (EINVAL);
	}

	kbufp->name = kmem_zalloc(ku->namesize + sizeof (uint16_t), KM_SLEEP);
	if (ddi_copyin((void *)(uintptr_t)ku->name, kbufp->name,
	    ku->namesize, mode) != 0) {
		rc = EFAULT;
		goto fail;
	}

	if (ku->datasize > EFI_DATA_MAX ||
	    (ku->datasize > 0 && ku->data == 0)) {
		rc = EINVAL;
		goto fail;
	}

	if (ku->datasize > 0) {
		kbufp->data = kmem_alloc(ku->datasize, KM_SLEEP);
		/*
		 * For VAR_GET / VAR_NEXT the data buffer is output-only
		 * and need not be copied in.  We zero it here so the
		 * later copyout can return zero-padded data when the
		 * Runtime Services produce a short write.
		 */
		bzero(kbufp->data, ku->datasize);
	}

	return (0);

fail:
	if (kbufp->name != NULL) {
		kmem_free(kbufp->name, ku->namesize + sizeof (uint16_t));
		kbufp->name = NULL;
	}

	if (kbufp->data != NULL) {
		kmem_free(kbufp->data, ku->datasize);
		kbufp->data = NULL;
	}

	return (rc);
}

static void
efi_free_var(struct efi_var_kbuf *kbufp)
{
	if (kbufp->name != NULL) {
		kmem_free(kbufp->name, kbufp->namesize + sizeof (uint16_t));
	}

	if (kbufp->data != NULL && kbufp->datasize != 0) {
		kmem_free(kbufp->data, kbufp->datasize);
	}

	bzero(kbufp, sizeof (*kbufp));
}

static int
efi_ioctl(dev_t dev __unused, int cmd, intptr_t arg, int mode,
    cred_t *cr, int *rvalp __unused)
{
	struct efi_var_ioc ku;
	struct efi_var_kbuf kv;
	int rc;

	if (efi_dip == NULL) {
		return (ENXIO);
	}

	switch (cmd) {
	case EFIIOC_VAR_GET:
	case EFIIOC_VAR_NEXT:
	case EFIIOC_VAR_SET:
		break;
	default:
		return (ENOTTY);
	}

	/*
	 * Mutating ioctls require root.  Reads of UEFI variables can
	 * also expose secrets (e.g. SecureBoot keys) so we gate them
	 * on PRIV_SYS_CONFIG too.
	 */
	if (secpolicy_sys_config(cr, B_FALSE) != 0) {
		return (EPERM);
	}

	rc = efi_copyin_ioc(arg, &ku, mode);
	if (rc != 0) {
		return (rc);
	}

	rc = efi_copyin_var(&ku, &kv, mode);
	if (rc != 0) {
		return (rc);
	}

	switch (cmd) {
	case EFIIOC_VAR_GET: {
		uint64_t data_size = kv.datasize;
		uint64_t s;

		s = efi_get_variable(kv.name, &kv.vendor, &kv.attrib,
		    &data_size, kv.data);
		if (data_size > EFI_DATA_MAX) {
			rc = EIO;
			break;
		}
		ku.datasize = data_size;
		ku.attrib = kv.attrib;

		if (s == EFI_SUCCESS && data_size > kv.datasize) {
			rc = EIO;
			break;
		}

		if (s == EFI_SUCCESS && data_size > 0 && kv.data != NULL) {
			if (ddi_copyout(kv.data, (void *)(uintptr_t)ku.data,
			    data_size, mode) != 0) {
				rc = EFAULT;
				break;
			}
		}

		if (efi_copyout_ioc(&ku, arg, mode) != 0) {
			rc = EFAULT;
			break;
		}

		rc = efi_status_to_errno(s);
		break;
	}

	case EFIIOC_VAR_NEXT: {
		uint64_t name_size = kv.namesize;
		uint64_t s;

		s = efi_get_next_variable_name(&name_size, kv.name, &kv.vendor);
		if (name_size > EFI_NAME_MAX) {
			rc = EIO;
			break;
		}
		ku.namesize = (uint32_t)name_size;
		ku.vendor = kv.vendor;

		if (s == EFI_SUCCESS && name_size > kv.namesize) {
			rc = EIO;
			break;
		}

		if (s == EFI_SUCCESS) {
			if (ddi_copyout(kv.name, (void *)(uintptr_t)ku.name,
			    name_size, mode) != 0) {
				rc = EFAULT;
				break;
			}
		}

		if (efi_copyout_ioc(&ku, arg, mode) != 0) {
			rc = EFAULT;
			break;
		}
		rc = efi_status_to_errno(s);
		break;
	}

	case EFIIOC_VAR_SET: {
		uint64_t s;

		/*
		 * For SET the userland data buffer is an input. GET/NEXT
		 * leave kv.data zero-filled, so copy it in here. A zero
		 * datasize is legal: per UEFI 8.2.2 it deletes the variable.
		 */
		if (kv.datasize > 0 && ku.data != 0) {
			if (ddi_copyin((void *)(uintptr_t)ku.data, kv.data,
			    kv.datasize, mode) != 0) {
				rc = EFAULT;
				break;
			}
		}

		s = efi_set_variable(kv.name, &kv.vendor, kv.attrib,
		    kv.datasize, kv.datasize > 0 ? kv.data : NULL);

		rc = efi_status_to_errno(s);
		break;
	}
	}

	efi_free_var(&kv);
	return (rc);
}

static int
efi_info(dev_info_t *dip, ddi_info_cmd_t cmd, void *arg __unused,
    void **resultp)
{
	switch (cmd) {
	case DDI_INFO_DEVT2DEVINFO:
		if (efi_dip != dip) {
			return (DDI_FAILURE);
		}

		*resultp = efi_dip;
		return (DDI_SUCCESS);
	case DDI_INFO_DEVT2INSTANCE:
		*resultp = (void *)0;
		return (DDI_SUCCESS);
	default:
		return (DDI_FAILURE);
	}
}

static int
efi_attach(dev_info_t *dip, ddi_attach_cmd_t cmd)
{
	if (cmd != DDI_ATTACH) {
		return (DDI_FAILURE);
	}

	/*
	 * Single-instance driver; refuse a second attach.
	 */
	if (efi_dip == NULL) {
		if (!efirt_is_active()) {
			return (DDI_FAILURE);
		}

		if (ddi_create_minor_node(dip, "efi", S_IFCHR, 0,
		    DDI_PSEUDO, 0) != DDI_SUCCESS) {
			ddi_remove_minor_node(dip, NULL);
			return (DDI_FAILURE);
		}

		efi_dip = dip;
		return (DDI_SUCCESS);
	}

	return (DDI_FAILURE);
}

static int
efi_detach(dev_info_t *dip, ddi_detach_cmd_t cmd)
{
	if (cmd != DDI_DETACH) {
		return (DDI_FAILURE);
	}

	if (efi_dip == dip) {
		ddi_remove_minor_node(dip, NULL);
		efi_dip = NULL;
		return (DDI_SUCCESS);
	}

	return (DDI_FAILURE);
}

static struct cb_ops efi_cb_ops = {
	.cb_open	= efi_open,
	.cb_close	= efi_close,
	.cb_strategy	= nodev,
	.cb_print	= nodev,
	.cb_dump	= nodev,
	.cb_read	= nodev,
	.cb_write	= nodev,
	.cb_ioctl	= efi_ioctl,
	.cb_devmap	= nodev,
	.cb_mmap	= nodev,
	.cb_segmap	= nodev,
	.cb_chpoll	= nochpoll,
	.cb_prop_op	= ddi_prop_op,
	.cb_str		= NULL,
	.cb_flag	= D_NEW | D_MP,
	.cb_rev		= CB_REV,
	.cb_aread	= nodev,
	.cb_awrite	= nodev,
};

static struct dev_ops efi_ops = {
	.devo_rev	= DEVO_REV,
	.devo_refcnt	= 0,
	.devo_getinfo	= efi_info,
	.devo_identify	= nulldev,
	.devo_probe	= nulldev,
	.devo_attach	= efi_attach,
	.devo_detach	= efi_detach,
	.devo_reset	= nodev,
	.devo_cb_ops	= &efi_cb_ops,
	.devo_bus_ops	= NULL,
	.devo_power	= nulldev,
	.devo_quiesce	= ddi_quiesce_not_needed,
};

static struct modldrv modldrv = {
	.drv_modops	= &mod_driverops,
	.drv_linkinfo	= "UEFI variable access",
	.drv_dev_ops	= &efi_ops
};

static struct modlinkage modlinkage = {
	.ml_rev		= MODREV_1,
	.ml_linkage	= { &modldrv, NULL, },
};

int
_init(void)
{
	return (mod_install(&modlinkage));
}

int
_fini(void)
{
	return (mod_remove(&modlinkage));
}

int
_info(struct modinfo *modinfop)
{
	return (mod_info(&modlinkage, modinfop));
}
