#include "texture.h"
#include "CGL/color.h"

#include <algorithm>
#include <cmath>

namespace CGL {

Color Texture::sample(const SampleParams &sp) {
  // TODO: Task 6: Fill this in.
  // return magenta for invalid level
    if (sp.lsm == L_ZERO) {
        if (sp.psm == P_NEAREST) {
            return sample_nearest(sp.p_uv, 0);
        } else {
            return sample_bilinear(sp.p_uv, 0);
        }
    } else if (sp.lsm == L_NEAREST) {
        int level = round(get_level(sp));
        if (level < 0 ) { level = 0;}
        if (level > kMaxMipLevels) {level = kMaxMipLevels;}
        if (sp.psm == P_NEAREST) {
            return sample_nearest(sp.p_uv, level);
        } else {
            return sample_bilinear(sp.p_uv, level);
        }
    } else if (sp.lsm == L_LINEAR) {
        float level = get_level(sp);
        float upperlevel = ceil(level);
        float lowerlevel = upperlevel - 1;
        float d = level - lowerlevel;
        if (upperlevel < 1 ) { upperlevel = 1; lowerlevel = 0; d = 0.5;}
        if (upperlevel > kMaxMipLevels) {upperlevel = kMaxMipLevels; lowerlevel = kMaxMipLevels - 1; d = 0.5;}
        if (sp.psm == P_NEAREST) {
            Color c_lower = sample_nearest(sp.p_uv, lowerlevel);
            Color c_upper = sample_nearest(sp.p_uv, upperlevel);
            Color c = Color(c_lower.r + (c_upper.r - c_lower.r) * d, c_lower.g + (c_upper.g - c_lower.g) * d, c_lower.b + (c_upper.b - c_lower.b) * d);
            return c;
        } else {
            Color c_lower = sample_bilinear(sp.p_uv, lowerlevel);
            Color c_upper = sample_bilinear(sp.p_uv, upperlevel);
            Color c = Color(c_lower.r + (c_upper.r - c_lower.r) * d, c_lower.g + (c_upper.g - c_lower.g) * d, c_lower.b + (c_upper.b - c_lower.b) * d);
            return c;
        }
    }
  return Color(1, 0, 1);
}

float Texture::get_level(const SampleParams &sp) {
  // TODO: Task 6: Fill this in.

    Vector2D d1 = Vector2D((sp.p_dx_uv - sp.p_uv).x * width, (sp.p_dx_uv - sp.p_uv).y * height);
    Vector2D d2 = Vector2D((sp.p_dy_uv - sp.p_uv).x * width, (sp.p_dy_uv - sp.p_uv).y * height);
    
    float L = max(d1.norm(), d2.norm());
    float D = log2f(L);
    return D;
}

Color MipLevel::get_texel(int tx, int ty) {
  return Color(&texels[tx * 3 + ty * width * 3]);
}

Color Texture::sample_nearest(Vector2D uv, int level) {
  // TODO: Task 5: Fill this in.
  // return magenta for invalid level
    int x = round(uv.x * mipmap[level].width);
    int y = round(uv.y * mipmap[level].height);
    if (x < 0) {x = 0;}
    if (x >= mipmap[level].width - 1) {x = mipmap[level].width - 1;}
    if (y < 0) {y = 0;}
    if (y >= mipmap[level].height) {y = mipmap[level].height - 1;}
//    if (x >= 0 && x < mipmap[level].width && y >= 0 && y < mipmap[level].height) {
    return mipmap[level].get_texel(x, y);
//    } else {
//        return Color(1, 0, 1);
//    }
}

Color Texture::sample_bilinear(Vector2D uv, int level) {
  // TODO: Task 5: Fill this in.
  // return magenta for invalid level

    int x0 = floor(uv.x * mipmap[level].width);
    float rx = uv.x * mipmap[level].width - x0;
    int y0 = floor(uv.y * mipmap[level].height);
    float ry = uv.y * mipmap[level].height - y0;
    
    if (x0 < 0) {x0 = 0;}
    if (x0 > mipmap[level].width - 2) {x0 = mipmap[level].width - 2;}
    if (y0 < 0) {y0 = 0;}
    if (y0 > mipmap[level].height - 2) {y0 = mipmap[level].height - 2;}

    Color cx0y0 = mipmap[level].get_texel(x0, y0);
    Color cx1y0 = mipmap[level].get_texel(x0 + 1, y0);
    Color cy0 = Color(cx0y0.r + (cx1y0.r - cx0y0.r) * rx, cx0y0.g + (cx1y0.g - cx0y0.g) * rx, cx0y0.b + (cx1y0.b - cx0y0.b) * rx);
    Color cx0y1 = mipmap[level].get_texel(x0, y0 + 1);
    Color cx1y1 = mipmap[level].get_texel(x0 + 1, y0 + 1);
    Color cy1 = Color(cx0y1.r + (cx1y1.r - cx0y1.r) * rx, cx0y1.g + (cx1y1.g - cx0y1.g) * rx, cx0y1.b + (cx1y1.b - cx0y1.b) * rx);
        
    Color cx = Color(cy0.r + (cy1.r - cy0.r) * ry, cy0.g + (cy1.g - cy0.g) * ry, cy0.b + (cy1.b - cy0.b) * ry);
    return cx;
//    } else {
//        return Color(1, 0, 1);
//    }
}

/****************************************************************************/

// Helpers

inline void uint8_to_float(float dst[3], unsigned char *src) {
  uint8_t *src_uint8 = (uint8_t *)src;
  dst[0] = src_uint8[0] / 255.f;
  dst[1] = src_uint8[1] / 255.f;
  dst[2] = src_uint8[2] / 255.f;
}

inline void float_to_uint8(unsigned char *dst, float src[3]) {
  uint8_t *dst_uint8 = (uint8_t *)dst;
  dst_uint8[0] = (uint8_t)(255.f * max(0.0f, min(1.0f, src[0])));
  dst_uint8[1] = (uint8_t)(255.f * max(0.0f, min(1.0f, src[1])));
  dst_uint8[2] = (uint8_t)(255.f * max(0.0f, min(1.0f, src[2])));
}

void Texture::generate_mips(int startLevel) {

  // make sure there's a valid texture
  if (startLevel >= mipmap.size()) {
    std::cerr << "Invalid start level";
  }

  // allocate sublevels
  int baseWidth = mipmap[startLevel].width;
  int baseHeight = mipmap[startLevel].height;
  int numSubLevels = (int)(log2f((float)max(baseWidth, baseHeight)));

  numSubLevels = min(numSubLevels, kMaxMipLevels - startLevel - 1);
  mipmap.resize(startLevel + numSubLevels + 1);

  int width = baseWidth;
  int height = baseHeight;
  for (int i = 1; i <= numSubLevels; i++) {

    MipLevel &level = mipmap[startLevel + i];

    // handle odd size texture by rounding down
    width = max(1, width / 2);
    // assert (width > 0);
    height = max(1, height / 2);
    // assert (height > 0);

    level.width = width;
    level.height = height;
    level.texels = vector<unsigned char>(3 * width * height);
  }

  // create mips
  int subLevels = numSubLevels - (startLevel + 1);
  for (int mipLevel = startLevel + 1; mipLevel < startLevel + subLevels + 1;
       mipLevel++) {

    MipLevel &prevLevel = mipmap[mipLevel - 1];
    MipLevel &currLevel = mipmap[mipLevel];

    int prevLevelPitch = prevLevel.width * 3; // 32 bit RGB
    int currLevelPitch = currLevel.width * 3; // 32 bit RGB

    unsigned char *prevLevelMem;
    unsigned char *currLevelMem;

    currLevelMem = (unsigned char *)&currLevel.texels[0];
    prevLevelMem = (unsigned char *)&prevLevel.texels[0];

    float wDecimal, wNorm, wWeight[3];
    int wSupport;
    float hDecimal, hNorm, hWeight[3];
    int hSupport;

    float result[3];
    float input[3];

    // conditional differentiates no rounding case from round down case
    if (prevLevel.width & 1) {
      wSupport = 3;
      wDecimal = 1.0f / (float)currLevel.width;
    } else {
      wSupport = 2;
      wDecimal = 0.0f;
    }

    // conditional differentiates no rounding case from round down case
    if (prevLevel.height & 1) {
      hSupport = 3;
      hDecimal = 1.0f / (float)currLevel.height;
    } else {
      hSupport = 2;
      hDecimal = 0.0f;
    }

    wNorm = 1.0f / (2.0f + wDecimal);
    hNorm = 1.0f / (2.0f + hDecimal);

    // case 1: reduction only in horizontal size (vertical size is 1)
    if (currLevel.height == prevLevel.height) {
      // assert (currLevel.height == 1);

      for (int i = 0; i < currLevel.width; i++) {
        wWeight[0] = wNorm * (1.0f - wDecimal * i);
        wWeight[1] = wNorm * 1.0f;
        wWeight[2] = wNorm * wDecimal * (i + 1);

        result[0] = result[1] = result[2] = 0.0f;

        for (int ii = 0; ii < wSupport; ii++) {
          uint8_to_float(input, prevLevelMem + 3 * (2 * i + ii));
          result[0] += wWeight[ii] * input[0];
          result[1] += wWeight[ii] * input[1];
          result[2] += wWeight[ii] * input[2];
        }

        // convert back to format of the texture
        float_to_uint8(currLevelMem + (3 * i), result);
      }

      // case 2: reduction only in vertical size (horizontal size is 1)
    } else if (currLevel.width == prevLevel.width) {
      // assert (currLevel.width == 1);

      for (int j = 0; j < currLevel.height; j++) {
        hWeight[0] = hNorm * (1.0f - hDecimal * j);
        hWeight[1] = hNorm;
        hWeight[2] = hNorm * hDecimal * (j + 1);

        result[0] = result[1] = result[2] = 0.0f;
        for (int jj = 0; jj < hSupport; jj++) {
          uint8_to_float(input, prevLevelMem + prevLevelPitch * (2 * j + jj));
          result[0] += hWeight[jj] * input[0];
          result[1] += hWeight[jj] * input[1];
          result[2] += hWeight[jj] * input[2];
        }

        // convert back to format of the texture
        float_to_uint8(currLevelMem + (currLevelPitch * j), result);
      }

      // case 3: reduction in both horizontal and vertical size
    } else {

      for (int j = 0; j < currLevel.height; j++) {
        hWeight[0] = hNorm * (1.0f - hDecimal * j);
        hWeight[1] = hNorm;
        hWeight[2] = hNorm * hDecimal * (j + 1);

        for (int i = 0; i < currLevel.width; i++) {
          wWeight[0] = wNorm * (1.0f - wDecimal * i);
          wWeight[1] = wNorm * 1.0f;
          wWeight[2] = wNorm * wDecimal * (i + 1);

          result[0] = result[1] = result[2] = 0.0f;

          // convolve source image with a trapezoidal filter.
          // in the case of no rounding this is just a box filter of width 2.
          // in the general case, the support region is 3x3.
          for (int jj = 0; jj < hSupport; jj++)
            for (int ii = 0; ii < wSupport; ii++) {
              float weight = hWeight[jj] * wWeight[ii];
              uint8_to_float(input, prevLevelMem +
                                        prevLevelPitch * (2 * j + jj) +
                                        3 * (2 * i + ii));
              result[0] += weight * input[0];
              result[1] += weight * input[1];
              result[2] += weight * input[2];
            }

          // convert back to format of the texture
          float_to_uint8(currLevelMem + currLevelPitch * j + 3 * i, result);
        }
      }
    }
  }
}

} // namespace CGL
