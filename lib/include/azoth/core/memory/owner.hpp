#pragma once

#ifdef AZOTH_CONFIG_GSL_OWNER_HEADER
	#include AZOTH_CONFIG_GSL_OWNER_HEADER // IWYU pragma: export
#elif defined(gsl_FEATURE_GSL_COMPATIBILITY_MODE) && gsl_FEATURE_GSL_COMPATIBILITY_MODE && __has_include(<gsl-lite/gsl-lite.hpp>)
	#include <gsl-lite/gsl-lite.hpp> // IWYU pragma: export
#elif !defined(GSL_POINTERS_H) && !defined(GSL_GSL_LITE_HPP_INCLUDED)
	#if __has_include(<gsl/pointers>)
		#include <gsl/pointers> // IWYU pragma: export
	#elif __has_include(<gsl/gsl>)
		#include <gsl/gsl> // IWYU pragma: export
	#else
		#include <type_traits>

namespace gsl
{
	template <class T, std::enable_if_t<std::is_pointer_v<T>, bool> = true>
	using owner = T;
} // namespace gsl
	#endif
#endif
