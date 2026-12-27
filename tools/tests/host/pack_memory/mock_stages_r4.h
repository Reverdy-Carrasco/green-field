// Exercise spare RAM only. Any attempt to spill into the heap fails.
static int mock_heap_free(int) { return 0; }
static void* mock_heap_take(int, unsigned) { return 0; }
static unsigned mock_mask() { return 0; }
static void mock_unmask(unsigned) {}
