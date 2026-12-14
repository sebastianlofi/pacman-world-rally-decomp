#ifndef PMR_PACKOWNERSHIP_H
#define PMR_PACKOWNERSHIP_H

#if defined(_WIN64)
bool DataPack_RangeHas64(long long begin, long long end, const void* addr);
#elif defined(__LP64__)
bool DataPack_RangeHas64(long begin, long end, const void* addr);
#endif

#endif
