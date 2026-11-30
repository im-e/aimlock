//stb_image is a single header library: the header holds the declarations everywhere it's included,
//and the code itself is compiled once, here, by defining this before including it
//third party (public domain, Sean Barrett), credited in the README. use approved by the lecturer
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_ONLY_TGA
#define STBI_ONLY_BMP
#include "Engine/External/stb_image.h"
