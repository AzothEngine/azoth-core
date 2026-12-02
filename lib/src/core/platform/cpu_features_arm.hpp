// Copyright (c) 2026 Ian Pike.
// SPDX-License-Identifier: LicenseRef-Azoth-Public-1.0 OR LicenseRef-Azoth-Commercial
//
// Licensed under the Azoth Public License, Version 1.0 (the "License"). You may
// not use this file except in compliance with the License. You may obtain a copy
// of the License in LICENSES/LicenseRef-Azoth-Public-1.0.txt or in a LICENSE
// file at the root of the repository or package that contains this file.
//
// Unless a Commercial License covers it, copying, modifying, distributing,
// deploying, installing, or running this file, or Training an AI System on it,
// with notice of the License accepts the License as its Section 8 provides. The
// License allows noncommercial use only, requires everything built from this
// file, including trained models and their weights, to be shared under the
// License with its source, and forbids Military Use and License Washing. Text
// and data mining of this file is reserved under Section 11.5 of the License.
//
// This file is provided "AS IS", WITHOUT WARRANTY OF ANY KIND. See the License
// for the terms governing it.
//
// Commercial licensing: ianpike98cs@gmail.com.

#pragma once

#include "azoth/base/config/platform.hpp"
#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/platform/cpu_features.hpp"
#include "azoth/core/stl/array.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

#if AZOTH_OS_APPLE
	#include <sys/sysctl.h>

	#if __has_include(<arm/cpu_capabilities_public.h>)
		#include <arm/cpu_capabilities_public.h>
	#endif
#endif

#if AZOTH_OS_MAC && AZOTH_CPU_ARM
	#include "azoth/core/platform/darwin/amx.hpp"

	#include <mach/exception_types.h>
	#include <mach/kern_return.h>
	#include <mach/mach_init.h>
	#include <mach/task.h>
	#include <mach/thread_status.h>
	#include <sys/mman.h>
	#include <sys/wait.h>
	#include <unistd.h>

	#include <algorithm>
	#include <atomic>
	#include <cerrno>
	#include <chrono>
	#include <ctime>
	// NOLINTNEXTLINE(modernize-deprecated-headers): sigaction and pthread_sigmask are POSIX and csignal does not promise them.
	#include <signal.h>
#endif

namespace azo::detail_platform
{
	// https://github.com/torvalds/linux/blob/master/arch/arm64/include/uapi/asm/hwcap.h
	[[nodiscard]] constexpr cpu_feature decode_arm64_hwcap(std::uint64_t const hwcap, std::uint64_t const hwcap2) AZO_NOEXCEPT
	{
		cpu_feature out = cpu_feature::eNone;
		auto const add	= [&out](std::uint64_t const bits, unsigned const bit, cpu_feature const feature) AZO_NOEXCEPT
		{
			if (((bits >> bit) & 1U) != 0)
			{
				out |= feature;
			}
		};

		add(hwcap, 3, cpu_feature::eNeonAES);
		add(hwcap, 4, cpu_feature::eNeonPMULL);
		add(hwcap, 6, cpu_feature::eNeonSHA256);
		add(hwcap, 7, cpu_feature::eCRC32);
		add(hwcap, 8, cpu_feature::eLSE);
		add(hwcap, 9, cpu_feature::eNeonFP16Scalar);
		add(hwcap, 10, cpu_feature::eNeonFP16Vector);
		add(hwcap, 17, cpu_feature::eNeonSHA3);
		add(hwcap, 20, cpu_feature::eNeonDotProd);
		add(hwcap, 21, cpu_feature::eNeonSHA512);
		add(hwcap, 22, cpu_feature::eSVE);
		add(hwcap, 23, cpu_feature::eNeonFHM);
		add(hwcap2, 13, cpu_feature::eNeonI8MM);
		add(hwcap2, 14, cpu_feature::eNeonBF16);
		add(hwcap2, 23, cpu_feature::eSME);

		if ((out & cpu_feature::eSVE) != cpu_feature::eNone)
		{
			add(hwcap2, 1, cpu_feature::eSVE2);
		}

		if ((out & cpu_feature::eSME) != cpu_feature::eNone)
		{
			add(hwcap2, 24, cpu_feature::eSMEI16I64);
			add(hwcap2, 25, cpu_feature::eSMEF64F64);
			add(hwcap2, 37, cpu_feature::eSME2);
		}

		return out;
	}

	struct apple_cap
	{
		cpu_feature feature;
		unsigned cap_bit;
		char const * name;
		char const * legacy_name;
	};

	// https://github.com/apple-oss-distributions/xnu/blob/main/osfmk/arm/cpu_capabilities_public.h
	inline constexpr azo::array AppleCaps
	{
		apple_cap{
			.feature	 = cpu_feature::eNeonFP16Scalar | cpu_feature::eNeonFP16Vector,
			.cap_bit	 = 34,
			.name		 = "hw.optional.arm.FEAT_FP16",
			.legacy_name = "hw.optional.neon_fp16",
		},
		apple_cap{
			.feature	 = cpu_feature::eNeonFHM,
			.cap_bit	 = 2,
			.name		 = "hw.optional.arm.FEAT_FHM",
			.legacy_name = "hw.optional.armv8_2_fhm",
		},
		apple_cap{
			.feature	 = cpu_feature::eNeonDotProd,
			.cap_bit	 = 3,
			.name		 = "hw.optional.arm.FEAT_DotProd",
			.legacy_name = nullptr,
		},
		apple_cap{
			.feature	 = cpu_feature::eNeonBF16,
			.cap_bit	 = 24,
			.name		 = "hw.optional.arm.FEAT_BF16",
			.legacy_name = nullptr,
		},
		apple_cap{
			.feature	 = cpu_feature::eNeonI8MM,
			.cap_bit	 = 25,
			.name		 = "hw.optional.arm.FEAT_I8MM",
			.legacy_name = nullptr,
		},
		apple_cap{
			.feature	 = cpu_feature::eNeonAES,
			.cap_bit	 = 10,
			.name		 = "hw.optional.arm.FEAT_AES",
			.legacy_name = nullptr,
		},
		apple_cap{
			.feature	 = cpu_feature::eNeonPMULL,
			.cap_bit	 = 11,
			.name		 = "hw.optional.arm.FEAT_PMULL",
			.legacy_name = nullptr,
		},
		apple_cap{
			.feature	 = cpu_feature::eNeonSHA256,
			.cap_bit	 = 7,
			.name		 = "hw.optional.arm.FEAT_SHA256",
			.legacy_name = nullptr,
		},
		apple_cap{
			.feature	 = cpu_feature::eNeonSHA3,
			.cap_bit	 = 4,
			.name		 = "hw.optional.arm.FEAT_SHA3",
			.legacy_name = "hw.optional.armv8_2_sha3",
		},
		apple_cap{
			.feature	 = cpu_feature::eNeonSHA512,
			.cap_bit	 = 8,
			.name		 = "hw.optional.arm.FEAT_SHA512",
			.legacy_name = "hw.optional.armv8_2_sha512",
		},
		apple_cap{
			.feature	 = cpu_feature::eCRC32,
			.cap_bit	 = 51,
			.name		 = "hw.optional.arm.FEAT_CRC32",
			.legacy_name = "hw.optional.armv8_crc32",
		},
		apple_cap{
			.feature	 = cpu_feature::eLSE,
			.cap_bit	 = 6,
			.name		 = "hw.optional.arm.FEAT_LSE",
			.legacy_name = "hw.optional.armv8_1_atomics",
		},
		apple_cap{
			.feature	 = cpu_feature::eSME,
			.cap_bit	 = 40,
			.name		 = "hw.optional.arm.FEAT_SME",
			.legacy_name = nullptr,
		},
		apple_cap{
			.feature	 = cpu_feature::eSME2,
			.cap_bit	 = 41,
			.name		 = "hw.optional.arm.FEAT_SME2",
			.legacy_name = nullptr,
		},
		apple_cap{
			.feature	 = cpu_feature::eSMEF64F64,
			.cap_bit	 = 42,
			.name		 = "hw.optional.arm.FEAT_SME_F64F64",
			.legacy_name = nullptr,
		},
		apple_cap{
			.feature	 = cpu_feature::eSMEI16I64,
			.cap_bit	 = 43,
			.name		 = "hw.optional.arm.FEAT_SME_I16I64",
			.legacy_name = nullptr,
		},
	};

	[[nodiscard]] constexpr unsigned apple_cap_bit(cpu_feature const feature) AZO_NOEXCEPT
	{
		for (apple_cap const & cap : AppleCaps)
		{
			if (cap.feature == feature)
			{
				return cap.cap_bit;
			}
		}

		return ~0U;
	}

#ifdef CAP_BIT_FEAT_FP16
	static_assert(apple_cap_bit(cpu_feature::eNeonFP16Scalar | cpu_feature::eNeonFP16Vector) == CAP_BIT_FEAT_FP16);
#endif
#ifdef CAP_BIT_FEAT_FHM
	static_assert(apple_cap_bit(cpu_feature::eNeonFHM) == CAP_BIT_FEAT_FHM);
#endif
#ifdef CAP_BIT_FEAT_DotProd
	static_assert(apple_cap_bit(cpu_feature::eNeonDotProd) == CAP_BIT_FEAT_DotProd);
#endif
#ifdef CAP_BIT_FEAT_BF16
	static_assert(apple_cap_bit(cpu_feature::eNeonBF16) == CAP_BIT_FEAT_BF16);
#endif
#ifdef CAP_BIT_FEAT_I8MM
	static_assert(apple_cap_bit(cpu_feature::eNeonI8MM) == CAP_BIT_FEAT_I8MM);
#endif
#ifdef CAP_BIT_FEAT_AES
	static_assert(apple_cap_bit(cpu_feature::eNeonAES) == CAP_BIT_FEAT_AES);
#endif
#ifdef CAP_BIT_FEAT_PMULL
	static_assert(apple_cap_bit(cpu_feature::eNeonPMULL) == CAP_BIT_FEAT_PMULL);
#endif
#ifdef CAP_BIT_FEAT_SHA256
	static_assert(apple_cap_bit(cpu_feature::eNeonSHA256) == CAP_BIT_FEAT_SHA256);
#endif
#ifdef CAP_BIT_FEAT_SHA3
	static_assert(apple_cap_bit(cpu_feature::eNeonSHA3) == CAP_BIT_FEAT_SHA3);
#endif
#ifdef CAP_BIT_FEAT_SHA512
	static_assert(apple_cap_bit(cpu_feature::eNeonSHA512) == CAP_BIT_FEAT_SHA512);
#endif
#ifdef CAP_BIT_FEAT_CRC32
	static_assert(apple_cap_bit(cpu_feature::eCRC32) == CAP_BIT_FEAT_CRC32);
#endif
#ifdef CAP_BIT_FEAT_LSE
	static_assert(apple_cap_bit(cpu_feature::eLSE) == CAP_BIT_FEAT_LSE);
#endif
#ifdef CAP_BIT_FEAT_SME
	static_assert(apple_cap_bit(cpu_feature::eSME) == CAP_BIT_FEAT_SME);
#endif
#ifdef CAP_BIT_FEAT_SME2
	static_assert(apple_cap_bit(cpu_feature::eSME2) == CAP_BIT_FEAT_SME2);
#endif
#ifdef CAP_BIT_FEAT_SME_F64F64
	static_assert(apple_cap_bit(cpu_feature::eSMEF64F64) == CAP_BIT_FEAT_SME_F64F64);
#endif
#ifdef CAP_BIT_FEAT_SME_I16I64
	static_assert(apple_cap_bit(cpu_feature::eSMEI16I64) == CAP_BIT_FEAT_SME_I16I64);
#endif

	// Bits past the end of caps fall back to the per-name answer.
	template <typename Fallback>
	[[nodiscard]] constexpr cpu_feature decode_apple_caps(std::span<std::uint8_t const> const caps, Fallback const & fallback) AZO_NOEXCEPT
	{
		cpu_feature out = cpu_feature::eNone;
		for (apple_cap const & cap : AppleCaps)
		{
			std::size_t const byte = cap.cap_bit / 8U;
			bool const present	   = byte < caps.size() ? ((caps.subspan(byte).front() >> (cap.cap_bit % 8U)) & 1U) != 0 : fallback(cap);
			if (present)
			{
				out |= cap.feature;
			}
		}

		return out;
	}

	struct windows_arm_feature
	{
		std::uint32_t id;
		cpu_feature feature;
		cpu_feature needs;
	};

	// https://learn.microsoft.com/windows/win32/api/processthreadsapi/nf-processthreadsapi-isprocessorfeaturepresent
	inline constexpr azo::array WindowsArmFeatures
	{
		windows_arm_feature{
			.id		 = 30,
			.feature = cpu_feature::eNeonAES | cpu_feature::eNeonSHA256,
			.needs	 = cpu_feature::eNone,
		},
		windows_arm_feature{
			.id		 = 31,
			.feature = cpu_feature::eCRC32,
			.needs	 = cpu_feature::eNone,
		},
		windows_arm_feature{
			.id		 = 34,
			.feature = cpu_feature::eLSE,
			.needs	 = cpu_feature::eNone,
		},
		windows_arm_feature{
			.id		 = 43,
			.feature = cpu_feature::eNeonDotProd,
			.needs	 = cpu_feature::eNone,
		},
		windows_arm_feature{
			.id		 = 67,
			.feature = cpu_feature::eNeonFP16Scalar | cpu_feature::eNeonFP16Vector,
			.needs	 = cpu_feature::eNone,
		},
		windows_arm_feature{
			.id		 = 68,
			.feature = cpu_feature::eNeonBF16,
			.needs	 = cpu_feature::eNone,
		},
		windows_arm_feature{
			.id		 = 66,
			.feature = cpu_feature::eNeonI8MM,
			.needs	 = cpu_feature::eNone,
		},
		windows_arm_feature{
			.id		 = 64,
			.feature = cpu_feature::eNeonSHA3,
			.needs	 = cpu_feature::eNone,
		},
		windows_arm_feature{
			.id		 = 65,
			.feature = cpu_feature::eNeonSHA512,
			.needs	 = cpu_feature::eNone,
		},
		windows_arm_feature{
			.id		 = 46,
			.feature = cpu_feature::eSVE,
			.needs	 = cpu_feature::eNone,
		},
		windows_arm_feature{
			.id		 = 47,
			.feature = cpu_feature::eSVE2,
			.needs	 = cpu_feature::eSVE,
		},
		windows_arm_feature{
			.id		 = 70,
			.feature = cpu_feature::eSME,
			.needs	 = cpu_feature::eNone,
		},
		windows_arm_feature{
			.id		 = 71,
			.feature = cpu_feature::eSME2,
			.needs	 = cpu_feature::eSME,
		},
		windows_arm_feature{
			.id		 = 85,
			.feature = cpu_feature::eSMEF64F64,
			.needs	 = cpu_feature::eSME,
		},
		windows_arm_feature{
			.id		 = 86,
			.feature = cpu_feature::eSMEI16I64,
			.needs	 = cpu_feature::eSME,
		},
	};

	// Plain numbers because older Windows SDKs lack some ids. A row is read only after the row it needs.
	template <typename Present>
	[[nodiscard]] constexpr cpu_feature decode_windows_arm64(Present const & present) AZO_NOEXCEPT
	{
		cpu_feature out = cpu_feature::eNone;
		for (windows_arm_feature const & row : WindowsArmFeatures)
		{
			if ((out & row.needs) == row.needs && present(row.id))
			{
				out |= row.feature;
			}
		}

		return out;
	}

#if AZOTH_OS_APPLE
	[[nodiscard]] inline bool apple_sysctl_int(char const * const name, int & value) AZO_NOEXCEPT
	{
		std::size_t size = sizeof(value);

		return sysctlbyname(name, &value, &size, nullptr, 0) == 0 && size == sizeof(value);
	}

	// Reads the legacy name only if the FEAT name does not exist.
	[[nodiscard]] inline bool apple_cap_sysctl(apple_cap const & cap) AZO_NOEXCEPT
	{
		int value = 0;
		if (apple_sysctl_int(cap.name, value))
		{
			return value == 1;
		}

		return cap.legacy_name != nullptr && apple_sysctl_int(cap.legacy_name, value) && value == 1;
	}
#endif

#if AZOTH_OS_MAC && AZOTH_CPU_ARM
	using child_probe = void (*)() AZO_NOEXCEPT;

	[[noreturn]] inline void exit_on_fault(int /*signal*/) AZO_NOEXCEPT
	{
		_exit(1);
	}

	inline constexpr azo::array ProbeFaultSignals{ SIGILL, SIGBUS, SIGSEGV, SIGFPE, SIGTRAP };
	inline constexpr std::chrono::milliseconds ProbeDeadline{ 2000 };

	// True only if body returns in a forked child before the deadline. The child resets its exception ports then stays async-signal-safe.
	[[nodiscard]] inline bool probe_in_child(child_probe const body, std::chrono::milliseconds const deadline = ProbeDeadline) AZO_NOEXCEPT
	{
		struct sigaction action{};
		action.sa_handler = exit_on_fault;
		sigset_t unblock{};

		bool signalsReady = sigemptyset(&action.sa_mask) == 0 && sigemptyset(&unblock) == 0;
		for (int const signal : ProbeFaultSignals)
		{
			signalsReady = signalsReady && sigaddset(&unblock, signal) == 0;
		}

		if (!signalsReady)
		{
			return false;
		}

		int const savedErrno = errno;

		// Another thread or an ignored SIGCHLD may reap the child. Shared memory carries the answer.
		void * const shared = mmap(nullptr, sizeof(std::uint8_t), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
		if (shared == MAP_FAILED)
		{
			errno = savedErrno;
			return false;
		}

		std::atomic_ref const returned(*static_cast<std::uint8_t *>(shared));

		pid_t const child = fork();
		if (child == 0)
		{
			// Inherited exception ports would send a fault to the parent's crash reporter.
			constexpr exception_mask_t everyException = EXC_MASK_ALL | EXC_MASK_CRASH | EXC_MASK_CORPSE_NOTIFY;
			bool ready = task_set_exception_ports(mach_task_self(), everyException, MACH_PORT_NULL, EXCEPTION_DEFAULT, THREAD_STATE_NONE) == KERN_SUCCESS;
			for (int const signal : ProbeFaultSignals)
			{
				ready = ready && sigaction(signal, &action, nullptr) == 0;
			}

			if (!ready || pthread_sigmask(SIG_UNBLOCK, &unblock, nullptr) != 0)
			{
				_exit(2);
			}

			body();
			returned.store(1, std::memory_order_release);
			_exit(0);
		}

		bool timedOut = false;
		if (child > 0)
		{
			auto const giveUp = std::chrono::steady_clock::now() + deadline;
			std::timespec pause
			{
				.tv_sec	 = 0,
				.tv_nsec = 50'000,
			};

			for (;;)
			{
				int status		   = 0;
				pid_t const reaped = waitpid(child, &status, WNOHANG);
				if (reaped == child || (reaped == -1 && errno != EINTR))
				{
					break;
				}

				if (reaped == 0 && std::chrono::steady_clock::now() >= giveUp)
				{
					kill(child, SIGKILL);
					while (waitpid(child, &status, 0) == -1 && errno == EINTR)
					{
					}

					timedOut = true;
					break;
				}

				nanosleep(&pause, nullptr);
				pause.tv_nsec = std::min<long>(pause.tv_nsec * 2, 5'000'000L);
			}
		}

		bool const answer = child > 0 && !timedOut && returned.load(std::memory_order_acquire) == 1;
		munmap(shared, sizeof(std::uint8_t));
		errno = savedErrno;

		return answer;
	}

	inline void amx_set_and_clear() AZO_NOEXCEPT
	{
		amx::set();
		amx::clr();
	}

	[[nodiscard]] inline bool probe_apple_amx() AZO_NOEXCEPT
	{
		return probe_in_child(amx_set_and_clear);
	}
#endif
} // namespace azo::detail_platform
