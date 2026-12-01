#pragma once
#include "MemoryConstants.h"

void VMinitialize();
int VMread(uint64_t address, word_t* destination);
int VMwrite(uint64_t address, word_t value);
