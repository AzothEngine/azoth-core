#include "c_api_linkage.h"

void azoth_test_atomic_cxx_init(azo_atomic_t(int32_t) * storage, int32_t value)
{
	internal_azoth_atomic_init_int(storage, value);
}

void azoth_test_atomic_cxx_destroy(azo_atomic_t(int32_t) * storage)
{
	internal_azoth_atomic_destroy_int(storage);
}

int32_t azoth_test_atomic_cxx(azo_atomic_t(int32_t) * storage)
{
	return azoth_test_atomic_increment(storage);
}

azoth_test_atomic_load_fn azoth_test_atomic_cxx_load_address()
{
	return &internal_azoth_atomic_load_int;
}
