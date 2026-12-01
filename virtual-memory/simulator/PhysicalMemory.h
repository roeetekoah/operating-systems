#pragma once
#include "MemoryConstants.h"

void PMread(uint64_t address, word_t* destination);
void PMwrite(uint64_t address, word_t value);
void PMevict(uint64_t frame, uint64_t page);
void PMrestore(uint64_t frame, uint64_t page);
