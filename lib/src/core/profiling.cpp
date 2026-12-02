#include "azoth/core/profiling.hpp"

#include "azoth/base/pp/discard.hpp"
#include "azoth/base/pp/noexcept.hpp"

#ifdef AZOTH_CONFIG_ENABLE_TRACY

	#include "azoth/core/platform/env.hpp"

	#include <atomic>
	#include <charconv>
	#include <chrono>
	#include <cstddef>
	#include <cstdlib>
	#include <cstring>
	#include <new>
	#include <thread>

namespace azo::profiling
{
	namespace
	{
		thread_local const char * g_FiberName	= nullptr;
		thread_local std::int32_t g_FiberGroup	= 0;
		thread_local std::uint64_t g_Connection = 0;
		thread_local bool g_Entered				= false;

		bool connected()
		{
	#ifdef TRACY_ON_DEMAND
			return tracy::GetProfiler().IsConnected();
	#else
			return true;
	#endif
		}

		std::uint64_t connection_id()
		{
	#ifdef TRACY_ON_DEMAND
			return tracy::GetProfiler().ConnectionId();
	#else
			return 0;
	#endif
		}

		struct pool_name_node
		{
			pool_name_node * next = nullptr;
			const char * text	  = nullptr;
		};

		struct pool_name_cache_entry
		{
			const char * input	   = nullptr;
			const char * canonical = nullptr;
		};

		// Nodes are only prepended and never freed so readers need no lock.
		std::atomic<pool_name_node *> g_PoolNames{ nullptr };

		thread_local std::array<pool_name_cache_entry, 4> g_PoolNameCache{};
		thread_local std::size_t g_PoolNameCacheNext = 0;

		const char * find_pool_name(const pool_name_node * first, const pool_name_node * stop, const char * name) AZO_NOEXCEPT
		{
			for (const pool_name_node * node = first; node != stop; node = node->next)
			{
				if (std::strcmp(node->text, name) == 0)
				{
					return node->text;
				}
			}

			return nullptr;
		}

		const char * publish_pool_name(pool_name_node * head, const char * name) AZO_NOEXCEPT
		{
			const std::size_t size = std::strlen(name) + 1;

			// Allocate pool names outside the engine's instrumented operator new.
			void * const block	   = std::malloc(sizeof(pool_name_node) + size);
			if (block == nullptr)
			{
				return name;
			}

			auto * node = new (block) pool_name_node{};
			auto * text = static_cast<char *>(block) + sizeof(pool_name_node);
			std::memcpy(text, name, size);
			node->text = text;
			node->next = head;

			while (!g_PoolNames.compare_exchange_weak(node->next, node, std::memory_order_acq_rel, std::memory_order_acquire))
			{
				// Only nodes added since the last search can contain the same name.
				if (const char * raced = find_pool_name(node->next, head, name); raced != nullptr)
				{
					std::free(block);

					return raced;
				}

				head = node->next;
			}

			return text;
		}

	#ifdef __APPLE__
		// A stalled viewer must not hang the exit.
		constexpr std::uint32_t ExitDrainLimitMilliseconds = 5000;

		void drain_capture_at_exit()
		{
			if (TracyIsConnected)
			{
				tracy::GetProfiler().RequestShutdown();
				AZO_DISCARD(poll_until(
					[]() AZO_NOEXCEPT
					{
						return tracy::GetProfiler().HasShutdownFinished();
					},
					ExitDrainLimitMilliseconds));
			}
		}

		// Tracy does not drain at exit on Apple because nothing destroys its profiler.
		[[maybe_unused]] const int g_DrainRegistered = std::atexit(&drain_capture_at_exit);
	#endif
	} // namespace

	void enter_fiber(const char * name, std::int32_t group)
	{
		g_FiberName	 = name;
		g_FiberGroup = group;
		g_Entered	 = false;
		ensure_fiber();
	}

	void ensure_fiber()
	{
	#ifdef TRACY_FIBERS
		if (g_FiberName != nullptr && connected() && (!g_Entered || g_Connection != connection_id()))
		{
			g_Connection = connection_id();
			TracyFiberEnterHint(g_FiberName, g_FiberGroup);
			g_Entered = true;
		}
	#endif
	}

	void leave_fiber()
	{
	#ifdef TRACY_FIBERS
		if (g_Entered && connected() && g_Connection == connection_id())
		{
			TracyFiberLeave;
		}
	#endif

		g_FiberName = nullptr;
		g_Entered	= false;
	}

	bool await_capture() AZO_NOEXCEPT
	{
		const std::uint32_t seconds = azo::getdevenv_number<std::uint32_t>("AZOTH_PROFILE_WAIT_FOR_CAPTURE").value_or(0);

		const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
		while (!TracyIsConnected && std::chrono::steady_clock::now() < deadline)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}

		return TracyIsConnected;
	}

	bool poll_until(bool (*const finished)() AZO_NOEXCEPT, const std::uint32_t limitMilliseconds) AZO_NOEXCEPT
	{
		const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(limitMilliseconds);
		while (!finished())
		{
			if (std::chrono::steady_clock::now() >= deadline)
			{
				return false;
			}

			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		}

		return true;
	}

	const char * intern_pool_name(const char * name) AZO_NOEXCEPT
	{
		if (name == nullptr)
		{
			return nullptr;
		}

		for (const pool_name_cache_entry & entry : g_PoolNameCache)
		{
			if (entry.input == name && std::strcmp(entry.canonical, name) == 0)
			{
				return entry.canonical;
			}
		}

		pool_name_node * const head = g_PoolNames.load(std::memory_order_acquire);
		const char * canonical		= find_pool_name(head, nullptr, name);
		if (canonical == nullptr)
		{
			canonical = publish_pool_name(head, name);
		}

		g_PoolNameCache[g_PoolNameCacheNext] = pool_name_cache_entry{
			.input	   = name,
			.canonical = canonical,
		};

		g_PoolNameCacheNext = (g_PoolNameCacheNext + 1) % g_PoolNameCache.size();

		return canonical;
	}

	const char * current_fiber_name() AZO_NOEXCEPT
	{
		return g_FiberName;
	}

	const char * retain_fiber_name(std::uint64_t identity)
	{
		std::array<char, 64> text{};
		constexpr auto prefix			 = "Job Fiber ";
		constexpr std::size_t prefixSize = 10;
		std::memcpy(text.data(), prefix, prefixSize);
		const auto written = std::to_chars(text.data() + prefixSize, text.data() + text.size(), identity);
		const auto size	   = static_cast<std::size_t>(written.ptr - text.data());
		auto * retained	   = static_cast<char *>(std::malloc(size + 1));
		if (retained == nullptr)
		{
			return "Job Fiber";
		}

		std::memcpy(retained, text.data(), size);
		retained[size] = '\0';

		return retained;
	}
} // namespace azo::profiling

#endif
