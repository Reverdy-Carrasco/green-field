// Keep the gap between the two stretches and preserve every supported alignment.
alignas(4096) static unsigned ram[16 << 20];
static unsigned* mock_spare_words(unsigned address, unsigned) {
    return ram + ((address - (0x8600u << 16)) >> 2);
}
