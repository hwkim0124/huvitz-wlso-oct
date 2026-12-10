// pch.h: This is a precompiled header file.
// Files listed below are compiled only once, improving build performance for future builds.

#ifndef PCH_H
#define PCH_H

// add headers that you want to pre-compile here
#include "framework.h"

// Must follow windows.h: OpenCV undefines the min()/max() macros.
#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>

#endif //PCH_H
