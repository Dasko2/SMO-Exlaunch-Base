#pragma once
#include <cstddef>
#include <cstdint>
#include "nn/fs.h"
namespace sd::io {
inline bool readFile(const char* path, void* buf, size_t cap, size_t* out) {
  nn::fs::FileHandle h;
  if (nn::fs::OpenFile(&h, path, nn::fs::OpenMode_Read).IsFailure()) return false;
  int64_t size = 0;
  bool ok = nn::fs::GetFileSize(&size, h).IsSuccess() && size >= 0 && (size_t)size <= cap &&
            nn::fs::ReadFile(h, 0, buf, (size_t)size).IsSuccess();
  nn::fs::CloseFile(h);
  if (ok && out) *out = (size_t)size;
  return ok;
}
inline bool writeFile(const char* path, const void* buf, size_t n) {
  nn::fs::DeleteFile(path);
  if (nn::fs::CreateFile(path, (int64_t)n).IsFailure()) return false;
  nn::fs::FileHandle h;
  if (nn::fs::OpenFile(&h, path, nn::fs::OpenMode_Write).IsFailure()) return false;
  bool ok = nn::fs::WriteFile(h, 0, buf, n, nn::fs::WriteOption::CreateOption(nn::fs::WriteOptionFlag_Flush)).IsSuccess();
  nn::fs::CloseFile(h);
  return ok;
}
}  // namespace sd::io
