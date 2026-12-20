#ifndef BRIDGE_H
#define BRIDGE_H

#ifdef __cplusplus
// cpp function in qt gramps.cpp
void qtReadPixels(int width, int height, unsigned int type, unsigned char* buffer);
extern "C" {
#endif

// C-compatible function signature
void qtGLwindowSize(int *width, int *height);

#ifdef __cplusplus
}
#endif

#endif // BRIDGE_H
