// Host stand-in for the SD card: files live in the directory g_sd_root.
#pragma once
#include "Arduino.h"
#include <stdio.h>
#include <string>
#include <memory>
#define FILE_READ "r"
#define FILE_WRITE "w"
extern std::string g_sd_root;
class File {
  std::shared_ptr<FILE> f_;
 public:
  File() {}
  File(FILE *f) : f_(f, [](FILE *p) { if (p) fclose(p); }) {}
  operator bool() const { return (bool)f_; }
  bool operator==(bool b) const { return (bool)f_ == b; }
  void close() { f_.reset(); }
  int read(uint8_t *b, size_t n) { return f_ ? (int)fread(b, 1, n, f_.get()) : 0; }
  int read() { return f_ ? fgetc(f_.get()) : -1; }
  bool seek(uint32_t p) { return f_ && fseek(f_.get(), p, SEEK_SET) == 0; }
  bool available() { if (!f_) return false; int c = fgetc(f_.get()); if (c == EOF) return false; ungetc(c, f_.get()); return true; }
  size_t write(const uint8_t *b, size_t n) { return f_ ? fwrite(b, 1, n, f_.get()) : 0; }
  void flush() { if (f_) fflush(f_.get()); }
  size_t size() { if (!f_) return 0; long c = ftell(f_.get()); fseek(f_.get(), 0, SEEK_END); long e = ftell(f_.get()); fseek(f_.get(), c, SEEK_SET); return e; }
  size_t position() { return f_ ? ftell(f_.get()) : 0; }
  size_t print(const char *c) { return f_ ? fwrite(c, 1, strlen(c), f_.get()) : 0; }
  size_t print(const String &c) { return print(c.c_str()); }
  size_t print(int v) { return print(std::to_string(v).c_str()); }
  size_t print(float v) { return print(String(v).c_str()); }
  size_t print(long v) { return print(std::to_string(v).c_str()); }
  size_t print(unsigned v) { return print(std::to_string(v).c_str()); }
  size_t println(const char *c) { return print(c) + print("\r\n"); }
};
struct SDMock {
  File open(const char *p, const char *m = "r") { return File(fopen((g_sd_root + p).c_str(), m)); }
  bool remove(const char *p) { return ::remove((g_sd_root + p).c_str()) == 0; }
  bool exists(const char *p) { FILE *f = fopen((g_sd_root + p).c_str(), "r"); if (f) fclose(f); return f != nullptr; }
  bool rename(const char *a, const char *b) { return ::rename((g_sd_root + a).c_str(), (g_sd_root + b).c_str()) == 0; }
};
extern SDMock SD;
