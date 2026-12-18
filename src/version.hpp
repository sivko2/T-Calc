#ifndef TCALC_VERSION_HPP
#define TCALC_VERSION_HPP

#include <string>

// Application name
#define APP_NAME "T-Calc"

// Major version number
#define APP_VERSION_MAJOR 0

// Minor version number
#define APP_VERSION_MINOR 1

// Copyright holder
#define APP_COPYRIGHT "Pronic Apps, Roman Verhocvsek s.p."

/*
 * Returns the build number assigned by the build system.
 *
 * Returns: Build number (starts with 1 and is increased on each build).
 */
int getBuildNumber();

/*
 * Returns the full version string in format v<MAJOR>.<MINOR>-b<BUILD>.
 *
 * Returns: Version string, e.g. "v0.1-b1".
 */
std::string getVersionString();

#endif
