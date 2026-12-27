// The memory unit's stand-ins for tools/tests/host/spare_test.cpp: the C runtime's heaps by number and the interrupt
// mask, defined by the harness.
#ifndef OP1F_SPARE_MOCK_STAGES_R4_H
#define OP1F_SPARE_MOCK_STAGES_R4_H
void* mock_heap_take(int index, unsigned bytes);
int mock_heap_free(int index);
unsigned mock_mask();
void mock_unmask(unsigned mask);
#endif
