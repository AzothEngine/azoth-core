#pragma once

#include "azoth/core/atomic/cc/atomic.h"

#ifdef __cplusplus
	#include "azoth/core/atomic/cc/integer.h"
extern "C"
{
#endif

	inline int32_t azoth_test_atomic_increment(azo_atomic_t(int32_t) * storage)
	{
#ifdef __cplusplus
		return internal_azoth_atomic_fetch_add_int(storage, 1);
#else
	return AZOTH_ATOMIC_FETCH_ADD(storage, 1);
#endif
	}

	typedef int32_t (*azoth_test_atomic_load_fn)(azo_atomic_t(int32_t) * storage);
	void azoth_test_atomic_c_init(azo_atomic_t(int32_t) * storage, int32_t value);
	void azoth_test_atomic_cxx_init(azo_atomic_t(int32_t) * storage, int32_t value);
	void azoth_test_atomic_c_destroy(azo_atomic_t(int32_t) * storage);
	void azoth_test_atomic_cxx_destroy(azo_atomic_t(int32_t) * storage);
	int32_t azoth_test_atomic_c(azo_atomic_t(int32_t) * storage);
	int32_t azoth_test_atomic_cxx(azo_atomic_t(int32_t) * storage);
	azoth_test_atomic_load_fn azoth_test_atomic_c_load_address(void);
	azoth_test_atomic_load_fn azoth_test_atomic_cxx_load_address(void);

#ifdef __cplusplus
}
#endif
