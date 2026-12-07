// The GL-version-specific part of the 2D renderer: projection setup and drawing a
// batch of interleaved vertices (x, y, r, g, b, a). Desktop: fixed-function GL 1.1.
// Android: an OpenGL ES 2.0 shader doing the same.
#pragma once

namespace GLB {
bool init();                                    // after a GL context is current
void begin(float W, float H);                   // top-left origin, W x H logical units
void triangles(const float* verts, int count);  // count = number of vertices
}  // namespace GLB
