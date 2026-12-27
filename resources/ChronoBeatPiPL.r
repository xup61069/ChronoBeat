/* ChronoBeat PiPL resource
 * Copyright (C) 2026 xup61069
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "AEConfig.h"
#include "AE_EffectVers.h"

#ifndef AE_OS_WIN
	#include "AE_General.r"
#endif

resource 'PiPL' (16000) {
	{	/* array properties */
		/* [1] */
		Kind {
			AEEffect
		},
		/* [2] */
		Name {
			"ChronoBeat"
		},
		/* [3] */
		Category {
			"Generate"
		},
#ifdef AE_OS_WIN
    #if defined(AE_PROC_INTELx64)
		CodeWin64X86 {"EffectMain"},
    #elif defined(AE_PROC_ARM64)
		CodeWinARM64 {"EffectMain"},
    #endif
#elif defined(AE_OS_MAC)
		CodeMacIntel64 {"EffectMain"},
		CodeMacARM64 {"EffectMain"},
#endif
		/* [6] */
		AE_PiPL_Version {
			2,
			0
		},
		/* [7] */
		AE_Effect_Spec_Version {
			PF_PLUG_IN_VERSION,
			PF_PLUG_IN_SUBVERS
		},
		/* [8] */
		AE_Effect_Version {
			1082881
		},
		/* [9] */
		AE_Effect_Info_Flags {
			0
		},
		/* [10] */
		AE_Effect_Global_OutFlags {
			0x02000006
		},
		AE_Effect_Global_OutFlags_2 {
			0x0A021400
		},
		/* [11] */
		AE_Effect_Match_Name {
			"ChronoBeat BPM Clock"
		},
		/* [12] */
		AE_Reserved_Info {
			0
		},
		/* [13] */
		AE_Effect_Support_URL {
			"https://github.com/xup61069/ChronoBeat"
		}
	}
};
