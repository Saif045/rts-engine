
#pragma once

#ifdef RTS_ENABLE_TRACY
#include <tracy/Tracy.hpp>

#define RTS_PROFILE_ZONE(name) ZoneScopedN(name)
#define RTS_PROFILE_FRAME() FrameMark

#else

#define RTS_PROFILE_ZONE(name) ((void)0)
#define RTS_PROFILE_FRAME() ((void)0)

#endif
