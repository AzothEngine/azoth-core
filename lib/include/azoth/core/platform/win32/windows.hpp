#pragma once

#include "azoth/base/config/platform.hpp"

#if AZOTH_OS_WINDOWS

	#if defined(_WINDOWS_) || defined(_INC_WINDOWS) || defined(_WINDOWS_H)
		#error "Do not include Windows.h directly. Include azoth/core/platform/win32/windows.hpp first."
	#endif

	#ifndef AZOTH_WINDOWS_WRAPPER_INCLUDED
		#define AZOTH_WINDOWS_WRAPPER_INCLUDED 1
	#endif

	// Undefine the TEXT macro for winnt.h to redefine it, unless it's already been included
	#ifndef _WINNT_
		#undef TEXT
	#endif

	// STRICT limits Win32 type conversions (https://learn.microsoft.com/en-us/windows/win32/winprog/enabling-strict).
	#ifndef STRICT
		#define STRICT
	#endif

	// WIN32_LEAN_AND_MEAN excludes rarely-used services from windows headers.
	#ifndef WIN32_LEAN_AND_MEAN
		#define WIN32_LEAN_AND_MEAN
	#endif

	#ifndef UNICODE
		#define UNICODE // Use wide Win32 APIs
	#endif
	#ifndef _UNICODE
		#define _UNICODE // Use wide CRT APIs
	#endif

	#ifndef NOGDICAPMASKS
		#define NOGDICAPMASKS // CC_*, LC_*, PC_*, CP_*, TC_*, RC_
	#endif
	// #ifndef NOVIRTUALKEYCODES
	// 	#define NOVIRTUALKEYCODES // VK_*
	// #endif
	// #ifndef NOWINMESSAGES
	// 	#define NOWINMESSAGES // WM_*, EM_*, LB_*, CB_*
	// #endif
	#ifndef NOWINSTYLES
		#define NOWINSTYLES // WS_*, CS_*, ES_*, LBS_*, SBS_*, CBS_*
	#endif
	#ifndef NOSYSMETRICS
		#define NOSYSMETRICS // SM_*
	#endif
	#ifndef NOMENUS
		#define NOMENUS // MF_*
	#endif
	#ifndef NOICONS
		#define NOICONS // IDI_*
	#endif
	#ifndef NOKEYSTATES
		#define NOKEYSTATES // MK_*
	#endif
	#ifndef NOSYSCOMMANDS
		#define NOSYSCOMMANDS // SC_*
	#endif
	#ifndef NORASTEROPS
		#define NORASTEROPS // Binary and Tertiary raster ops
	#endif
	#ifndef NOSHOWWINDOW
		#define NOSHOWWINDOW // SW_*
	#endif
	#ifndef OEMRESOURCE
		#define OEMRESOURCE // OEM Resource values
	#endif
	#ifndef NOATOM
		#define NOATOM // Atom Manager routines
	#endif
	#ifndef NOCLIPBOARD
		#define NOCLIPBOARD // Clipboard routines
	#endif
	#ifndef NOCOLOR
		#define NOCOLOR // Screen colors
	#endif
	#ifndef NOCTLMGR
		#define NOCTLMGR // Control and Dialog routines
	#endif
	#ifndef NODRAWTEXT
		#define NODRAWTEXT // DrawText() and DT_*
	#endif
	#ifndef NOGDI
		#define NOGDI // All GDI #defines and routines
	#endif
	// #ifndef NOKERNEL
	// 	#define NOKERNEL // All KERNEL #defines and routines
	// #endif
	// #ifndef NOUSER
	// 	#define NOUSER // All USER #defines and routines
	// #endif
	#ifndef NOMB
		#define NOMB // MB_* and MessageBox()
	#endif
	#ifndef NOMEMMGR
		#define NOMEMMGR // GMEM_*, LMEM_*, GHND, LHND, associated routines
	#endif
	#ifndef NOMETAFILE
		#define NOMETAFILE // typedef METAFILEPICT
	#endif
	#ifndef NOMINMAX
		#define NOMINMAX // Macros min(a,b) and max(a,b)
	#endif
	#ifndef NOMSG
		#define NOMSG // typedef MSG and associated routines
	#endif
	#ifndef NOOPENFILE
		#define NOOPENFILE // OpenFile(), OemToAnsi, AnsiToOem, and OF_*
	#endif
	#ifndef NOSCROLL
		#define NOSCROLL // SB_* and scrolling routines
	#endif
	#ifndef NOSERVICE
		#define NOSERVICE // All Service Controller routines, SERVICE_ equates, etc.
	#endif
	#ifndef NOSOUND
		#define NOSOUND // Sound driver routines
	#endif
	#ifndef NOTEXTMETRIC
		#define NOTEXTMETRIC // typedef TEXTMETRIC and associated routines
	#endif
	#ifndef NOWH
		#define NOWH // SetWindowsHook and WH_*
	#endif
	#ifndef NOWINOFFSETS
		#define NOWINOFFSETS // GWL_*, GCL_*, associated routines
	#endif
	#ifndef NOCOMM
		#define NOCOMM // COMM driver routines
	#endif
	#ifndef NOKANJI
		#define NOKANJI // Kanji support stuff.
	#endif
	#ifndef NOHELP
		#define NOHELP // Help engine interface.
	#endif
	#ifndef NOPROFILER
		#define NOPROFILER // Profiler interface.
	#endif
	#ifndef NODEFERWINDOWPOS
		#define NODEFERWINDOWPOS // DeferWindowPos routines
	#endif
	#ifndef NOMCX
		#define NOMCX // Modem Configuration Extensions
	#endif
	#ifndef NOCRYPT
		#define NOCRYPT
	#endif
	#ifndef NOTAPE
		#define NOTAPE
	#endif
	#ifndef NOIMAGE
		#define NOIMAGE
	#endif
	#ifndef NOPROXYSTUB
		#define NOPROXYSTUB
	#endif
	#ifndef NORPC
		#define NORPC
	#endif

// https://learn.microsoft.com/en-us/windows/win32/api/unknwn/nn-unknwn-iunknown
struct IUnknown;

	#include <Windows.h>

	#undef CDECL
	#undef PF_MAX
	#undef CaptureStackBackTrace
	#undef CopyFile
	#undef CreateDesktop
	#undef CreateDirectory
	#undef CreateFont
	#undef DeleteFile
	#undef DrawText
	#undef FindResource
	#undef FindWindow
	#undef GetClassInfo
	#undef GetClassName
	#undef GetCommandLine
	#undef GetCurrentTime
	#undef GetEnvironmentVariable
	#undef GetFileAttributes
	#undef GetFreeSpace
	#undef GetMessage
	#undef GetNextSibling
	#undef GetObject
	#undef GetProp
	#undef GetTempFileName
	#undef IMediaEventSink
	#undef IsMaximized
	#undef IsMinimized
	#undef LoadString
	#undef MemoryBarrier
	#undef MoveFile
	#undef PlaySound
	#undef PostMessage
	#undef ReportEvent
	#undef SendMessage
	#undef SetPort
	#undef SetProp
	#undef UpdateResource
	#undef Yield

	#undef InterlockedIncrement
	#undef InterlockedDecrement
	#undef InterlockedAdd
	#undef InterlockedExchange
	#undef InterlockedExchangeAdd
	#undef InterlockedCompareExchange
	#undef InterlockedCompareExchangePointer
	#undef InterlockedExchange64
	#undef InterlockedExchangeAdd64
	#undef InterlockedCompareExchange64
	#undef InterlockedIncrement64
	#undef InterlockedDecrement64
	#undef InterlockedAnd
	#undef InterlockedOr
	#undef InterlockedXor

#endif
