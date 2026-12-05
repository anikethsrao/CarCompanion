// FaceScreen.h - frame buffer between CarFace and a 240x240 round SPI display.
//
// CarFace draws into an 8-bit buffer (one colour index per pixel, 57.6 KB)
// and hands over its palette every frame. display() then sends only the
// rectangle that was drawn on this frame or the last one, converting each row
// to RGB565 on the way out, so a typical face frame is ~40 KB instead of
// 115 KB and there is no flicker (the screen is never cleared on its own).
//
// TFT is any Adafruit_SPITFT display (Adafruit_GC9A01A): it needs
// startWrite(), setAddrWindow(x, y, w, h), writePixels(colors, n), endWrite().
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

namespace carface {

template <class TFT, int W = 240, int H = 240>
class FaceScreen {
 public:
  explicit FaceScreen(TFT& tft) : tft_(tft) {}

  // Allocates the buffer. Returns false if there wasn't room.
  bool begin() {
    if (!buf_) buf_ = (uint8_t*)malloc(W * H);
    if (!buf_) return false;
    memset(buf_, 0, W * H);
    for (int i = 0; i < 256; i++) pal_[i] = 0;
    // first frame clears the whole panel
    px0_ = 0; py0_ = 0; px1_ = W - 1; py1_ = H - 1;
    resetBox();
    return true;
  }

  void fillScreen(uint8_t c) {
    if (!buf_) return;
    // Only what was drawn last time needs wiping (the rest is already c).
    if (c == 0 && x1_ >= x0_) {
      for (int y = y0_; y <= y1_; y++) memset(buf_ + y * W + x0_, 0, x1_ - x0_ + 1);
    } else if (c != 0 || x1_ >= x0_) {
      memset(buf_, c, W * H);
    }
    // keep last frame's box so display() wipes it on the panel too
    px0_ = min(px0_, x0_); py0_ = min(py0_, y0_); px1_ = max(px1_, x1_); py1_ = max(py1_, y1_);
    resetBox();
    if (c != 0) { px0_ = 0; py0_ = 0; px1_ = W - 1; py1_ = H - 1; }
  }
  void drawFastHLine(int x, int y, int w, uint8_t c) {
    if (!buf_ || y < 0 || y >= H || w <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (x + w > W) w = W - x;
    if (w <= 0) return;
    memset(buf_ + y * W + x, c, w);
    grow(x, y, x + w - 1, y);
  }
  void drawFastVLine(int x, int y, int h, uint8_t c) {
    if (!buf_ || x < 0 || x >= W || h <= 0) return;
    if (y < 0) { h += y; y = 0; }
    if (y + h > H) h = H - y;
    if (h <= 0) return;
    uint8_t* p = buf_ + y * W + x;
    for (int i = 0; i < h; i++, p += W) *p = c;
    grow(x, y, x, y + h - 1);
  }
  void setPalette(const uint16_t* rgb565, int n) {
    for (int i = 0; i < n && i < 256; i++) pal_[i] = rgb565[i];
  }

  // Send the changed rectangle (this frame's drawing plus last frame's).
  void display() {
    if (!buf_) return;
    int x0 = min(px0_, x0_), y0 = min(py0_, y0_), x1 = max(px1_, x1_), y1 = max(py1_, y1_);
    if (x1 >= x0 && y1 >= y0) {
      int w = x1 - x0 + 1;
      tft_.startWrite();
      tft_.setAddrWindow(x0, y0, w, y1 - y0 + 1);
      for (int y = y0; y <= y1; y++) {
        const uint8_t* s = buf_ + y * W + x0;
        for (int i = 0; i < w; i++) row_[i] = pal_[s[i]];
        tft_.writePixels(row_, w);
      }
      tft_.endWrite();
    }
    px0_ = x0_; py0_ = y0_; px1_ = x1_; py1_ = y1_;
  }

  const uint8_t* buffer() const { return buf_; }
  const uint16_t* palette() const { return pal_; }
  int width() const { return W; }
  int height() const { return H; }

 private:
  TFT& tft_;
  uint8_t* buf_ = nullptr;
  uint16_t pal_[256];
  uint16_t row_[W];
  int x0_, y0_, x1_, y1_;      // drawn this frame
  int px0_, py0_, px1_, py1_;  // drawn last frame (still on the panel)

  static int min(int a, int b) { return a < b ? a : b; }
  static int max(int a, int b) { return a > b ? a : b; }
  void resetBox() { x0_ = W; y0_ = H; x1_ = -1; y1_ = -1; }
  void grow(int xa, int ya, int xb, int yb) {
    if (xa < x0_) x0_ = xa;
    if (ya < y0_) y0_ = ya;
    if (xb > x1_) x1_ = xb;
    if (yb > y1_) y1_ = yb;
  }
};

}  // namespace carface
