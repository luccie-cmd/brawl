#include "mathx.h"
#include <ctime>

static Rng g_rng((uint32_t)std::time(nullptr) * 2654435761u);

float frand() { return g_rng.next(); }
