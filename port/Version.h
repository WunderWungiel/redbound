#pragma once

// REDBOUND_VERSION comes from VERSION in redbound.pro, unquoted (1.2.0):
// the Symbian build passes defines through MMP MACRO lines, which do not keep
// quotes reliably. Builds without it (the desktop tests) say "dev".
#define REDBOUND_STRINGIFY_(x) #x
#define REDBOUND_STRINGIFY(x) REDBOUND_STRINGIFY_(x)
#ifdef REDBOUND_VERSION
#define REDBOUND_VERSION_STRING REDBOUND_STRINGIFY(REDBOUND_VERSION)
#else
#define REDBOUND_VERSION_STRING "dev"
#endif
