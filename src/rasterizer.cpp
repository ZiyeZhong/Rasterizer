#include "rasterizer.h"

using namespace std;

namespace CGL {

RasterizerImp::RasterizerImp(PixelSampleMethod psm, LevelSampleMethod lsm,
                                       size_t width, size_t height,
                                       unsigned int sample_rate) {
  this->psm = psm;
  this->lsm = lsm;
  this->width = width;
  this->height = height;
  this->sample_rate = sample_rate;

  supersample_buffer.resize(width * height * sample_rate, Color::White);
}

// Used by rasterize_point and rasterize_line
void RasterizerImp::fill_pixel(size_t x, size_t y, Color c) {
  // TODO: Task 2: You might need to this function to fix points and lines (such as the black rectangle border in test4.svg)
  // NOTE: You are not required to implement proper supersampling for points and lines
  // It is sufficient to use the same color for all supersamples of a pixel for points and lines (not triangles)

  rgb_framebuffer_target[3 * (y * width + x)    ] = (unsigned char)(c.r * 255);
  rgb_framebuffer_target[3 * (y * width + x) + 1] = (unsigned char)(c.g * 255);
  rgb_framebuffer_target[3 * (y * width + x) + 2] = (unsigned char)(c.b * 255);
}

// Optional helper function to add a sample to the supersample_buffer
void RasterizerImp::fill_supersample(size_t x, size_t y, size_t s, Color c) {
  // TODO: Task 2: You may want to implement this function. Hint: our solution uses one line
    supersample_buffer[y * width * sqrt(sample_rate) + x] = c;
};

// Rasterize a point: simple example to help you start familiarizing
// yourself with the starter code.
//
void RasterizerImp::rasterize_point(float x, float y, Color color) {
  // fill in the nearest pixel
//    x = x * sqrt(sample_rate); y = y * sqrt(sample_rate);
  int sx = (int)floor(x) * sqrt(sample_rate);
  int sy = (int)floor(y) * sqrt(sample_rate);

  // check bounds
  if (sx < 0 || sx >= width * sqrt(sample_rate)) return;
  if (sy < 0 || sy >= height * sqrt(sample_rate)) return;

    for (int y0 = sy; y0 < sy + sqrt(sample_rate); y0++) {
        for (int x0 = sx; x0 < sx + sqrt(sample_rate); x0++) {
            fill_supersample(x0, y0, 1, color);
        }
    }
  return;
}

// Rasterize a line.
void RasterizerImp::rasterize_line(float x0, float y0,
  float x1, float y1,
  Color color) {
  if (x0 > x1) {
    swap(x0, x1); swap(y0, y1);
  }

  float pt[] = { x0,y0 };
  float m = (y1 - y0) / (x1 - x0);
  float dpt[] = { 1,m };
  int steep = abs(m) > 1;
  if (steep) {
    dpt[0] = x1 == x0 ? 0 : 1 / abs(m);
    dpt[1] = x1 == x0 ? (y1 - y0) / abs(y1 - y0) : m / abs(m);
  }

  while (floor(pt[0]) <= floor(x1) && abs(pt[1] - y0) <= abs(y1 - y0)) {
    rasterize_point(pt[0], pt[1], color);
    pt[0] += dpt[0]; pt[1] += dpt[1];
  }
}

// Rasterize a triangle.
    
//helper function
bool inside (float x0, float y0,
             float x1, float y1,
             float x2, float y2,
             int x, int y) {
    if (y0 > y1) {swap(y0, y1); swap(x0, x1);}
    if (y0 > y2) {swap(y0, y2); swap(x0, x2);}
    if (y1 > y2) {swap(y1, y2); swap(x1, x2);}
    int y0int = (int)floor(y0);
    int y1int = (int)floor(y1);
    float sx = x + 0.5;
    float sy = y + 0.5;
    float l0 = -(sx - x1)*(y2 - y1) + (sy - y1)*(x2 - x1);
    float l1 = -(sx - x2)*(y0 - y2) + (sy - y2)*(x0 - x2);
    float l2 = -(sx - x0)*(y1 - y0) + (sy - y0)*(x1 - x0);
    if (l0 >= 0 && l1 >= 0 && l2 >= 0) {
        return true;
    } else if (l0 <= 0 && l1 <= 0 && l2 <= 0) {
        return true;
    } else if (y == y0int == y1int) {
        return true;
    } else if (x1 < x2 && l2 == 0) {
        return true;
    } else if (x1 > x2 && l1 == 0) {
        return true;
    }
    return false;
}
    
void RasterizerImp::rasterize_triangle(float x0, float y0,
                                       float x1, float y1,
                                       float x2, float y2,
                                       Color color) {
  // TODO: Task 1: Implement basic triangle rasterization here, no supersampling
    
    float sx0 = x0 * sqrt(sample_rate); float sx1 = x1 * sqrt(sample_rate); float sx2 = x2 * sqrt(sample_rate);
    float sy0 = y0 * sqrt(sample_rate); float sy1 = y1 * sqrt(sample_rate); float sy2 = y2 * sqrt(sample_rate);
    
    std::vector<int> vx{(int)floor(sx0), (int)floor(sx1), (int)floor(sx2)};
    std::vector<int> vy{(int)floor(sy0), (int)floor(sy1), (int)floor(sy2)};
    
    int x_upperleft = *min_element(vx.begin(), vx.end());
    int y_upperleft = *min_element(vy.begin(), vy.end());
    int x_lowerright = *max_element(vx.begin(), vx.end());
    int y_lowerright = *max_element(vy.begin(), vy.end());
    
    for (int x = x_upperleft; x <= x_lowerright; x++) {
        for (int y = y_upperleft; y <= y_lowerright; y++) {
            if (inside(sx0, sy0, sx1, sy1, sx2, sy2, x, y) == true) {
                fill_supersample(x, y, 0, color);
            }
        }
    }
  // TODO: Task 2: Update to implement super-sampled rasterization
}


void RasterizerImp::rasterize_interpolated_color_triangle(float x0, float y0, Color c0,
                                                          float x1, float y1, Color c1,
                                                          float x2, float y2, Color c2)
{
    float sx0 = x0 * sqrt(sample_rate); float sx1 = x1 * sqrt(sample_rate); float sx2 = x2 * sqrt(sample_rate);
    float sy0 = y0 * sqrt(sample_rate); float sy1 = y1 * sqrt(sample_rate); float sy2 = y2 * sqrt(sample_rate);
    
    std::vector<int> vx{(int)floor(sx0), (int)floor(sx1), (int)floor(sx2)};
    std::vector<int> vy{(int)floor(sy0), (int)floor(sy1), (int)floor(sy2)};
    
    int x_upperleft = *min_element(vx.begin(), vx.end());
    int y_upperleft = *min_element(vy.begin(), vy.end());
    int x_lowerright = *max_element(vx.begin(), vx.end());
    int y_lowerright = *max_element(vy.begin(), vy.end());
    
    for (int x = x_upperleft; x <= x_lowerright; x++) {
        for (int y = y_upperleft; y <= y_lowerright; y++) {
            if (inside(sx0, sy0, sx1, sy1, sx2, sy2, x, y) == true) {
                float k0 = (-(x - sx1) * (sy2 - sy1) + (y - sy1) * (sx2 - sx1)) / (-(sx0 - sx1) * (sy2 - sy1) + (sy0 - sy1) * (sx2 - sx1));
                float k1 = (-(x - sx2) * (sy0 - sy2) + (y - sy2) * (sx0 - sx2)) / (-(sx1 - sx2) * (sy0 - sy2) + (sy1 - sy2) * (sx0 - sx2));
                float k2 = 1 - k0 - k1;
                Color c = Color(c0.r * k0 + c1.r * k1 + c2.r * k2, c0.g * k0 + c1.g * k1 + c2.g * k2, c0.b * k0 + c1.b * k1 + c2.b * k2);
                fill_supersample(x, y, 0, c);
            }
        }
    }
  // TODO: Task 4: Rasterize the triangle, calculating barycentric coordinates and using them to interpolate vertex colors across the triangle
  // Hint: You can reuse code from rasterize_triangle

}
    
void RasterizerImp::rasterize_textured_triangle(float x0, float y0, float u0, float v0,
    float x1, float y1, float u1, float v1,
    float x2, float y2, float u2, float v2,
    Texture& tex)
{
    x0 = x0 * sqrt(sample_rate); x1 = x1 * sqrt(sample_rate); x2 = x2 * sqrt(sample_rate);
    y0 = y0 * sqrt(sample_rate); y1 = y1 * sqrt(sample_rate); y2 = y2 * sqrt(sample_rate);
    
    std::vector<int> vx{(int)floor(x0), (int)floor(x1), (int)floor(x2)};
    std::vector<int> vy{(int)floor(y0), (int)floor(y1), (int)floor(y2)};
    
    int x_upperleft = *min_element(vx.begin(), vx.end());
    int y_upperleft = *min_element(vy.begin(), vy.end());
    int x_lowerright = *max_element(vx.begin(), vx.end());
    int y_lowerright = *max_element(vy.begin(), vy.end());
    

    for (int x = x_upperleft; x <= x_lowerright; x++) {
        for (int y = y_upperleft; y <= y_lowerright; y++) {
            if (inside(x0, y0, x1, y1, x2, y2, x, y) == true) {
                float k0 = (-(x - x1) * (y2 - y1) + (y - y1) * (x2 - x1)) / (-(x0 - x1) * (y2 - y1) + (y0 - y1) * (x2 - x1));
                float k1 = (-(x - x2) * (y0 - y2) + (y - y2) * (x0 - x2)) / (-(x1 - x2) * (y0 - y2) + (y1 - y2) * (x0 - x2));
                float k2 = 1 - k0 - k1;
                float u = u0 * k0 + u1 * k1 + u2 * k2;
                float v = v0 * k0 + v1 * k1 + v2 * k2;
                
                float kx0 = (-(x + 1 - x1) * (y2 - y1) + (y - y1) * (x2 - x1)) / (-(x0 - x1) * (y2 - y1) + (y0 - y1) * (x2 - x1));
                float kx1 = (-(x + 1 - x2) * (y0 - y2) + (y - y2) * (x0 - x2)) / (-(x1 - x2) * (y0 - y2) + (y1 - y2) * (x0 - x2));
                float kx2 = 1 - kx0 - kx1;
                float ux = u0 * kx0 + u1 * kx1 + u2 * kx2;
                float vx = v0 * kx0 + v1 * kx1 + v2 * kx2;

                float ky0 = (-(x - x1) * (y2 - y1) + (y + 1 - y1) * (x2 - x1)) / (-(x0 - x1) * (y2 - y1) + (y0 - y1) * (x2 - x1));
                float ky1 = (-(x - x2) * (y0 - y2) + (y + 1 - y2) * (x0 - x2)) / (-(x1 - x2) * (y0 - y2) + (y1 - y2) * (x0 - x2));
                float ky2 = 1 - ky0 - ky1;
                float uy = u0 * ky0 + u1 * ky1 + u2 * ky2;
                float vy = v0 * ky0 + v1 * ky1 + v2 * ky2;

                SampleParams sp;
                sp.p_uv = Vector2D(u, v);
                sp.p_dx_uv = Vector2D(ux, vx);
                sp.p_dy_uv = Vector2D(uy, vy);
                sp.lsm = lsm;
                sp.psm = psm;
                
                Color c = tex.sample(sp);
                fill_supersample(x, y, 0, c);
                
            }
        }
    }
    // TODO: Task 5: Fill in the SampleParams struct and pass it to the tex.sample function.
    // TODO: Task 6: Set the correct barycentric differentials in the SampleParams struct.
    // Hint: You can reuse code from rasterize_triangle/rasterize_interpolated_color_triangle

}

void RasterizerImp::set_sample_rate(unsigned int rate) {
  // TODO: Task 2: You may want to update this function for supersampling support

    this->sample_rate = rate;
    supersample_buffer.resize(width * height * sample_rate, Color::White);
    
}


void RasterizerImp::set_framebuffer_target(unsigned char* rgb_framebuffer,
                                                size_t width, size_t height )
{
  // TODO: Task 2: You may want to update this function for supersampling support

  this->width = width;
  this->height = height;
  this->rgb_framebuffer_target = rgb_framebuffer;
}


void RasterizerImp::clear_buffers() {
  // TODO: Task 2: You may want to update this function for supersampling support
  // Hint: With supersampling, you have an additional buffer to take care of

    std::fill(rgb_framebuffer_target, rgb_framebuffer_target + 3 * width * height, 255);
    supersample_buffer.clear();
    supersample_buffer.resize(width * height * sample_rate, Color::White);
}


// This function is called at the end of rasterizing all elements of the
// SVG file.  If you use a supersample buffer to rasterize SVG elements
// for antialising, you could use this call to fill the target framebuffer
// pixels from the supersample buffer data.
//
void RasterizerImp::resolve_to_framebuffer() {
  // TODO: Task 2: You will likely want to update this function for supersampling support
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            float red = 0;
            float green = 0;
            float blue = 0;
            for (int ry = 0; ry < sqrt(sample_rate); ry++) {
                for (int rx = 0; rx < sqrt(sample_rate); rx++) {
                    red += supersample_buffer[width * (y * sample_rate + ry * sqrt(sample_rate)) + x * sqrt(sample_rate) + rx].r;
                    green += supersample_buffer[width * (y * sample_rate + ry * sqrt(sample_rate)) + x * sqrt(sample_rate) + rx].g;
                    blue += supersample_buffer[width * (y * sample_rate + ry * sqrt(sample_rate)) + x * sqrt(sample_rate) + rx].b;
                }
            }
            Color color = Color(red/sample_rate, green/sample_rate, blue/sample_rate);
            fill_pixel(x, y, color);
        }
    }
  
}

Rasterizer::~Rasterizer() { }

}// CGL
