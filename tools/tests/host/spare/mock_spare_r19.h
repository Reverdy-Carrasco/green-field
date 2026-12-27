// The spare memory's stand-in for tools/tests/host/spare_test.cpp: PC memory standing for the unit's addresses from
// 0x82000000 to 0x8a000000 (heap 1, below the image, the pack room, both fixed stretches), defined by the harness.
#ifndef OP1F_SPARE_MOCK_SPARE_R19_H
#define OP1F_SPARE_MOCK_SPARE_R19_H
unsigned* mock_spare_words(unsigned address, unsigned bytes);
#endif
