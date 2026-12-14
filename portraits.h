#include <wincodec.h>
constexpr int side = 56;
struct Portrait {
  wchar_t path[144];
  DWORD pixels[side * side];
};
void portraitFile(int i, wchar_t *path) {
  wcscpy(path, dailyPath);
  wsprintf(path + wcslen(path), L".%d", i);
}
bool readPortrait(int i, Portrait &out) {
  wchar_t file[MAX_PATH + 40];
  portraitFile(i, file);
  FILE *f = _wfopen(file, L"rb");
  if (!f)
    return false;
  bool ok = fread(&out, sizeof out, 1, f) == 1;
  fclose(f);
  return ok && !out.path[143] && !wcscmp(out.path, cache.site[i].image);
}
template <class T> struct Com {
  T *ptr = nullptr;
  ~Com() {
    if (ptr)
      ptr->Release();
  }
  T *operator->() { return ptr; }
};
bool decodeIcon(IWICImagingFactory *f, BYTE *bytes, DWORD size, Portrait &out) {
  Com<IWICStream> stream;
  Com<IWICBitmapDecoder> decoder;
  Com<IWICBitmapFrameDecode> frame;
  Com<IWICBitmapScaler> scaler;
  Com<IWICFormatConverter> converter;
  UINT w = 0, h = 0;
  return SUCCEEDED(f->CreateStream(&stream.ptr)) &&
         SUCCEEDED(stream->InitializeFromMemory(bytes, size)) &&
         SUCCEEDED(f->CreateDecoderFromStream(
             stream.ptr, 0, WICDecodeMetadataCacheOnDemand, &decoder.ptr)) &&
         SUCCEEDED(decoder->GetFrame(0, &frame.ptr)) &&
         SUCCEEDED(frame->GetSize(&w, &h)) && w && h && w <= 2048 &&
         h <= 2048 && SUCCEEDED(f->CreateBitmapScaler(&scaler.ptr)) &&
         SUCCEEDED(scaler->Initialize(frame.ptr, side, side,
                                      WICBitmapInterpolationModeFant)) &&
         SUCCEEDED(f->CreateFormatConverter(&converter.ptr)) &&
         SUCCEEDED(converter->Initialize(
             scaler.ptr, GUID_WICPixelFormat32bppBGR, WICBitmapDitherTypeNone,
             0, 0, WICBitmapPaletteTypeCustom)) &&
         SUCCEEDED(converter->CopyPixels(0, side * 4, sizeof out.pixels,
                                         (BYTE *)out.pixels));
}
bool storeImage(int i, char *b, DWORD len) {
  auto ole = LoadLibraryExW(L"ole32.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!ole)
    return false;
  auto init = (decltype(&CoInitializeEx))GetProcAddress(ole, "CoInitializeEx");
  auto create =
      (decltype(&CoCreateInstance))GetProcAddress(ole, "CoCreateInstance");
  auto done = (decltype(&CoUninitialize))GetProcAddress(ole, "CoUninitialize");
  if (!init || !create || !done || FAILED(init(0, COINIT_APARTMENTTHREADED)))
    return false;
  Portrait pic = {};
  bool ok = false;
  {
    Com<IWICImagingFactory> fac;
    if (SUCCEEDED(create(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER,
                         IID_IWICImagingFactory, (void **)&fac.ptr)))
      ok = decodeIcon(fac.ptr, (BYTE *)b, len, pic);
  }
  done();
  FreeLibrary(ole);
  if (!ok)
    return false;
  wcscpy(pic.path, cache.site[i].image);
  wchar_t file[MAX_PATH + 40];
  portraitFile(i, file);
  FILE *f = _wfopen(file, L"wb");
  if (!f)
    return false;
  ok = fwrite(&pic, sizeof pic, 1, f) == 1;
  fclose(f);
  return ok;
}
bool paintPortrait(int i, HDC dc, int x, int y, int z) {
  Portrait p;
  if (!readPortrait(i, p))
    return false;
  BITMAPINFO info = {};
  auto &b = info.bmiHeader;
  b.biSize = sizeof b;
  b.biWidth = side;
  b.biHeight = -side;
  b.biPlanes = 1;
  b.biBitCount = 32;
  int s = SaveDC(dc);
  auto rg = CreateRoundRectRgn(x, y, x + z + 1, y + z + 1, 12, 12);
  POINT org{};
  GetViewportOrgEx(dc, &org);
  OffsetRgn(rg, org.x, org.y);
  SelectClipRgn(dc, rg);
  SetStretchBltMode(dc, HALFTONE);
  SetBrushOrgEx(dc, 0, 0, nullptr);
  StretchDIBits(dc, x, y, z, z, 0, 0, side, side, p.pixels, &info,
                DIB_RGB_COLORS, SRCCOPY);
  RestoreDC(dc, s);
  DeleteObject(rg);
  return true;
}
