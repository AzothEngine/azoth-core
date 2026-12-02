#include "c_api_linkage.h"

extern inline int32_t azoth_test_atomic_increment(azo_atomic_t(int32_t) * storage);

void azoth_test_atomic_c_init(azo_atomic_t(int32_t) * storage, int32_t value)
{
	AZOTH_ATOMIC_INIT(storage, value);
}

void azoth_test_atomic_c_destroy(azo_atomic_t(int32_t) * storage)
{
	AZOTH_ATOMIC_DESTROY(storage);
}

int32_t azoth_test_atomic_c(azo_atomic_t(int32_t) * storage)
{
	return azoth_test_atomic_increment(storage);
}

azoth_test_atomic_load_fn azoth_test_atomic_c_load_address(void)
{
	return &internal_azoth_atomic_load_int;
}
