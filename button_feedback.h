#pragma once

// Visual feedback for controls that handle the original, unadjusted tap.
// Drawing a control never runs a tap handler, changes its hit area or
// registers a second action. The press origin matches onTap(tX0,tY0).
static uint32_t buttonView();
void uiText(const UiFont &f, int x, int y, const char *s, uint16_t color, int align);

struct ButtonFeedback {
  int x = 0, y = 0;
  uint32_t view = 0, until = 0;
  bool armed = false, immediate = false, visible = false;
  uint16_t color = 0;

  void begin(int px, int py, bool instant = false) {
    x = px;
    y = py;
    immediate = instant;
    armed = touchProfile.enabled && (instant || !swallowGesture);
    view = armed ? buttonView() : 0;
    until = 0;
  }

  void accepted() {
    if (armed) until = millis() + 190;
  }

  void frame() {
    const uint32_t now = millis();
    bool down = wasPressed && (immediate || (!holdFired && !swallowGesture &&
                !highlight.valid() && touchTrace.peak < 40 && now-tStart < 1500));
    if (armed && (alarmRinging || gStandbyOn || (!wasPressed && !timeOn(now,until)) ||
                  view != buttonView())) armed = false;
    bool show = armed && (down || !wasPressed);
    if (galleryOpen && show != visible) galleryDirty = true;
    visible = show;
    color = down ? 0x171b : 0x6f0d;  // cyan while held, green after a tap
  }

  bool inside(int bx, int by, int w, int h) const {
    return visible && x >= bx && x <= bx+w && y >= by && y <= by+h;
  }

  bool disk(int cx, int cy, int r) const {
    int dx=x-cx, dy=y-cy;
    return visible && dx*dx + dy*dy <= r*r;
  }

  // Some controls (notably battle cells) have a hit box larger than the art.
  // Reuse the actual hit test in those cases.
  void paint(int bx, int by, int w, int h, int radius, uint16_t fill, bool hit) const {
    if (!visible || !hit) {
      gfx->fillRoundRect(bx,by,w,h,radius,fill);
      return;
    }
    // Keep a bright rim when the label is white.
    uint16_t tint = (fill == UI_BAR_BAD || fill == UI_BAR_OK || fill == 0x1b0e)
                  ? (wasPressed ? 0x0350 : 0x0326) : color;
    gfx->fillRoundRect(bx,by,w,h,radius,tint);
    gfx->drawRoundRect(bx+2,by+2,w-4,h-4,radius-2,tint == color ? UI_INK : color);
  }

  void rect(int bx, int by, int w, int h, int radius, uint16_t fill, bool enabled = true) const {
    paint(bx,by,w,h,radius,fill,enabled && inside(bx,by,w,h));
  }

  void circle(int cx, int cy, int radius, uint16_t fill, bool hit) const {
    gfx->fillCircle(cx,cy,radius,visible && hit ? color : fill);
    if (visible && hit) gfx->drawCircle(cx,cy,radius-2,UI_INK);
  }

  void back(int baseline, bool enabled = true, StrId label = S_BACK) const {
    bool hit = enabled && inside(CX-85,baseline-26,170,38);
    if (hit) gfx->fillRoundRect(CX-85,baseline-26,170,38,14,color);
    uiText(UIF_SMALL,CX,baseline,T(label),hit || label == S_DETAIL_BACK ? UI_INK : UI_TRACK_TEXT,1);
  }
};

static ButtonFeedback pressPaint;
