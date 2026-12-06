// Compiles stb_image's implementation exactly once for the whole program.
// Every other file includes "External/stb_image.h" for the declarations only.
#define STB_IMAGE_IMPLEMENTATION
#include "External/stb_image.h"
