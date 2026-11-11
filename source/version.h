#ifndef VERSION_H
#define VERSION_H

// Application version. Overridden at build time by CMake (-DPENDU_VERSION=x.y.z),
// which the release workflow derives from the git tag.
#ifndef PENDU_VERSION
#define PENDU_VERSION "2.0"
#endif

#endif // VERSION_H
