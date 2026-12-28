// Headless window stub for macOS & Linux CLI/MCP builds.
// Native desktop GUI is currently provided on Windows x64; CLI & MCP run identically on all OSes.
#include <stdint.h>
#include <stddef.h>

int32_t mrw_open(const uint8_t *s, size_t n, uint64_t bg, uint64_t fg) { (void)s; (void)n; (void)bg; (void)fg; return 0; }
int32_t mrw_tick(uint64_t ms) { (void)ms; return 0; }
int32_t mrw_next(uint64_t *args, size_t len) { (void)args; (void)len; return 0; }
void mrw_clear_search(void) {}
uint64_t mrw_query(uint8_t *out, size_t cap) { (void)out; (void)cap; return 0; }
void mrw_rect(uint64_t x, uint64_t y, uint64_t w, uint64_t h, uint64_t rgb, uint64_t r) { (void)x;(void)y;(void)w;(void)h;(void)rgb;(void)r; }
void mrw_stroke_rect(uint64_t x, uint64_t y, uint64_t w, uint64_t h, uint64_t rgb, uint64_t r, uint64_t sw) { (void)x;(void)y;(void)w;(void)h;(void)rgb;(void)r;(void)sw; }
void mrw_line(int64_t x1, int64_t y1, int64_t x2, int64_t y2, uint64_t rgb, uint64_t sw) { (void)x1;(void)y1;(void)x2;(void)y2;(void)rgb;(void)sw; }
void mrw_clip(uint64_t x, uint64_t y, uint64_t w, uint64_t h) { (void)x;(void)y;(void)w;(void)h; }
void mrw_unclip(void) {}
void mrw_text(uint64_t x, uint64_t y, uint64_t w, uint64_t h, uint64_t rgb, uint64_t sz, uint64_t fl, const uint8_t *s, size_t n) { (void)x;(void)y;(void)w;(void)h;(void)rgb;(void)sz;(void)fl;(void)s;(void)n; }
void mrw_field(uint64_t x, uint64_t y, uint64_t w, uint64_t h) { (void)x;(void)y;(void)w;(void)h; }
void mrw_present(void) {}
int32_t mrw_copy(const uint8_t *s, size_t n) { (void)s; (void)n; return 0; }
