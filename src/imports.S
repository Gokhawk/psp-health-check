	.set noreorder
#include "pspimport.s"
/* The scan functions are missing in the SDK. A library must not be imported here and from the SDK at once: sceNetInet comes from there. */
	IMPORT_START "sceNet",0x00090000
	IMPORT_FUNC "sceNet",0x39AF39A6,sceNetInit
	IMPORT_FUNC "sceNet",0x281928A9,sceNetTerm

	IMPORT_START "sceNetApctl",0x00090000
	IMPORT_FUNC "sceNetApctl",0xE2F91F9B,sceNetApctlInit
	IMPORT_FUNC "sceNetApctl",0xB3EDD0EC,sceNetApctlTerm
	IMPORT_FUNC "sceNetApctl",0x5DEAC81B,sceNetApctlGetState
	IMPORT_FUNC "sceNetApctl",0xE9B2E5E6,sceNetApctlScanUser
	IMPORT_FUNC "sceNetApctl",0x6BDDCB8C,sceNetApctlGetBSSDescIDListUser
	IMPORT_FUNC "sceNetApctl",0x04776994,sceNetApctlGetBSSDescEntryUser

/* the custom firmware's bridge from user mode; model.c looks whether it is linked before the call */
	IMPORT_START "KUBridge",0x40090000
	IMPORT_FUNC "KUBridge",0x24331850,kuKernelGetModel
