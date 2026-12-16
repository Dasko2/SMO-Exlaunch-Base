#pragma once
#include <cstddef>
#include <cstdint>
#include "nn/fs.h"
namespace sd::io {
// Les nn::fs renvoient soit nn::Result soit un u32 selon les en-têtes inclus : 0 = succès.
template <typename R> inline bool isOk(R r) { return static_cast<uint32_t>(r) == 0; }
inline bool readFile(const char* path, void* buf, size_t cap, size_t* out) {
  nn::fs::FileHandle h;
  if (!isOk(nn::fs::OpenFile(&h, path, nn::fs::OpenMode_Read))) return false;
  int64_t size = 0;
  bool ok = isOk(nn::fs::GetFileSize(&size, h)) && size >= 0 && (size_t)size <= cap &&
            isOk(nn::fs::ReadFile(h, 0, buf, (size_t)size));
  nn::fs::CloseFile(h);
  if (ok && out) *out = (size_t)size;
  return ok;
}
inline bool writeFile(const char* path, const void* buf, size_t n) {
  nn::fs::DeleteFile(path);
  if (!isOk(nn::fs::CreateFile(path, (int64_t)n))) return false;
  nn::fs::FileHandle h;
  if (!isOk(nn::fs::OpenFile(&h, path, nn::fs::OpenMode_Write))) return false;
  bool ok = isOk(nn::fs::WriteFile(h, 0, buf, n, nn::fs::WriteOption::CreateOption(nn::fs::WriteOptionFlag_Flush)));
  nn::fs::CloseFile(h);
  return ok;
}
}  // namespace sd::io
