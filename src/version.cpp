#include "version.hpp"

#ifndef TCALC_BUILD
// Fallback build number used when the Makefile does not provide one
#define TCALC_BUILD 0
#endif

/*
 * Returns the build number assigned by the build system.
 *
 * Returns: Build number (starts with 1 and is increased on each build).
 */
int getBuildNumber()
{
    return TCALC_BUILD;
}

/*
 * Returns the full version string in format v<MAJOR>.<MINOR>-b<BUILD>.
 *
 * Returns: Version string, e.g. "v0.2-b1".
 */
std::string getVersionString()
{
    std::string version = "v" + std::to_string(APP_VERSION_MAJOR) + "." + std::to_string(APP_VERSION_MINOR) + "-b"
        + std::to_string(getBuildNumber());

    return version;
}
