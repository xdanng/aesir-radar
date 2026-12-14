#pragma once
static constexpr wchar_t channel[] = L"xdanng/aesir-radar";
#include "public.h"
#include "recovery.h"
#include <wincrypt.h>
namespace Updates {
#include "version.h"
struct Manifest {
  char magic[4];
  DWORD version;
  BYTE digest[32], sig[384];
};
static_assert(sizeof(Manifest) == 424, "format");
struct Paths {
  wchar_t exe[MAX_PATH], part[MAX_PATH], old[MAX_PATH], meta[MAX_PATH];
  bool init() {
    DWORD n = GetModuleFileName(0, exe, MAX_PATH);
    if (!n || n > MAX_PATH - 24)
      return false;
    wsprintf(old, L"%s.radar-prev", exe);
    wsprintf(part, L"%s.radar-new", exe);
    wsprintf(meta, L"%s.radar-info", exe);
    return true;
  }
};
struct Crypto {
  HCRYPTPROV ctx = 0;
  HCRYPTHASH hash = 0;
  HCRYPTKEY key = 0;
  ~Crypto() {
    if (key)
      CryptDestroyKey(key);
    if (hash)
      CryptDestroyHash(hash);
    if (ctx)
      CryptReleaseContext(ctx, 0);
  }
  bool begin() {
    return CryptAcquireContext(&ctx, 0, 0, PROV_RSA_AES, CRYPT_VERIFYCONTEXT) &&
           CryptCreateHash(ctx, CALG_SHA_256, 0, 0, &hash);
  }
};
bool signedBy(Manifest &m, const BYTE *blob, DWORD size) {
  Crypto c;
  return !memcmp(m.magic, "AES1", 4) && c.begin() &&
         CryptImportKey(c.ctx, blob, size, 0, 0, &c.key) &&
         CryptHashData(c.hash, (BYTE *)&m, 40, 0) &&
         CryptVerifySignature(c.hash, m.sig, sizeof m.sig, c.key, 0, 0);
}
bool authentic(Manifest &m) {
  return signedBy(m, radarKey, sizeof radarKey) ||
         signedBy(m, recoveryKey, sizeof recoveryKey);
}
bool fileDigest(HANDLE f, BYTE *digest) {
  BY_HANDLE_FILE_INFORMATION info;
  if (!GetFileInformationByHandle(f, &info) ||
      (info.dwFileAttributes &
       (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)))
    return false;
  Crypto c;
  BYTE buf[32768];
  DWORD len = 32, n;
  LARGE_INTEGER size;
  if (!GetFileSizeEx(f, &size) || size.QuadPart < 1 ||
      size.QuadPart > 64 * 1024 * 1024 || !c.begin())
    return false;
  for (;;) {
    if (!ReadFile(f, buf, sizeof buf, &n, 0))
      return false;
    if (!n)
      break;
    if (!CryptHashData(c.hash, buf, n, 0))
      return false;
  }
  return CryptGetHashParam(c.hash, HP_HASHVAL, digest, &len, 0) && len == 32;
}
bool matches(HANDLE f, const Manifest &m) {
  BYTE result[32];
  return fileDigest(f, result) && !memcmp(result, m.digest, 32);
}
HANDLE readOnly(S path) {
  return CreateFile(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING,
                    FILE_FLAG_OPEN_REPARSE_POINT, 0);
}
HANDLE fresh(S path) {
  return CreateFile(path, GENERIC_WRITE, 0, 0, CREATE_NEW,
                    FILE_ATTRIBUTE_NORMAL, 0);
}
bool fetch(S asset, HANDLE file, Manifest *info) {
  HMODULE mod = LoadLibraryExW(L"winhttp.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!mod)
    return false;
#define UP_API(n)                                                              \
  auto fn##n = (decltype(&WinHttp##n))GetProcAddress(mod, "WinHttp" #n);       \
  if (!fn##n)                                                                  \
    return false;
  UP_API(Open)
  UP_API(Connect)
  UP_API(OpenRequest)
  UP_API(SendRequest) UP_API(ReceiveResponse) UP_API(QueryHeaders)
      UP_API(ReadData) UP_API(CloseHandle) UP_API(SetTimeouts) UP_API(SetOption)
#undef UP_API
          wchar_t path[256];
  wsprintf(path, L"/%s/releases/latest/download/%s", channel, asset);
  auto s =
      fnOpen(L"AesirRadar/" RADAR_VERSION, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, 0, 0, 0);
  if (!s)
    return false;
  fnSetTimeouts(s, 5000, 6000, 8000, 15000);
  auto c = fnConnect(s, L"github.com", 443, 0);
  auto r = c ? fnOpenRequest(c, L"GET", path, 0, 0, 0,
                             WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH)
             : 0;
  DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP,
        status = 0, len = 4;
  bool ok =
      r && fnSetOption(r, WINHTTP_OPTION_REDIRECT_POLICY, &policy, 4) &&
      fnSendRequest(r, 0, 0, 0, 0, 0, 0) && fnReceiveResponse(r, 0) &&
      fnQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                     0, &status, &len, 0) &&
      status == 200;
  BYTE buf[32768];
  DWORD n, out, total = 0, limit = info ? sizeof(Manifest) : 64 * 1024 * 1024;
  ULONGLONG start = GetTickCount64();
  while (ok) {
    if (GetTickCount64() - start > 240000 ||
        !fnReadData(r, buf, sizeof buf, &n) || n > limit - total) {
      ok = false;
      break;
    }
    if (!n)
      break;
    if (info)
      memcpy((BYTE *)info + total, buf, n);
    else
      ok = WriteFile(file, buf, n, &out, 0) && out == n;
    total += n;
  }
  if (r)
    fnCloseHandle(r);
  if (c)
    fnCloseHandle(c);
  fnCloseHandle(s);
  FreeLibrary(mod);
  return ok && (info ? total == limit : total > 0);
}
bool staged(Paths &p, Manifest &m) {
  HANDLE f = readOnly(p.meta);
  if (f == INVALID_HANDLE_VALUE)
    return false;
  DWORD n;
  bool ok = ReadFile(f, &m, sizeof m, &n, 0) && n == sizeof m &&
            GetFileSize(f, nullptr) == sizeof m && authentic(m) &&
            m.version > RADAR_BUILD;
  CloseHandle(f);
  return ok;
}
int check() {
#ifdef RADAR_LOCAL
  return 0;
#endif
  Paths p;
  Manifest m = {};
  if (!p.init())
    return 11;
  if (!fetch(L"Radar.bin", 0, &m))
    return 12;
  if (!authentic(m))
    return 13;
  if (m.version <= RADAR_BUILD)
    return 0;
  DeleteFile(p.meta);
  DeleteFile(p.part);
  HANDLE f = fresh(p.part);
  if (f == INVALID_HANDLE_VALUE)
    return 14;
  bool ok = fetch(L"AesirRadar.exe", f, nullptr) && FlushFileBuffers(f);
  CloseHandle(f);
  if (ok) {
    f = readOnly(p.part);
    ok = f != INVALID_HANDLE_VALUE && matches(f, m);
    if (f != INVALID_HANDLE_VALUE)
      CloseHandle(f);
  }
  if (ok) {
    f = fresh(p.meta);
    DWORD n;
    ok = f != INVALID_HANDLE_VALUE && WriteFile(f, &m, sizeof m, &n, 0) &&
         n == sizeof m && FlushFileBuffers(f);
    if (f != INVALID_HANDLE_VALUE)
      CloseHandle(f);
  }
  if (!ok) {
    DeleteFile(p.part);
    DeleteFile(p.meta);
    return 15;
  }
  return 1;
}
HANDLE worker = nullptr, locked = INVALID_HANDLE_VALUE;
bool cleanOld = false;
bool manualCheck = false, prompt = false, install = false;
Paths paths;
constexpr UINT timer = 51;
HANDLE launch(S path, S args) {
  wchar_t line[MAX_PATH + 80];
  wsprintf(line, L"\"%s\" %s", path, args);
  STARTUPINFO si = {sizeof si};
  PROCESS_INFORMATION pi = {};
  if (!CreateProcess(path, line, 0, 0, FALSE, 0, 0, 0, &si, &pi))
    return 0;
  CloseHandle(pi.hThread);
  return pi.hProcess;
}
Manifest savedOriginal = {};
bool restore(Paths &p) {
  for (int i = 0; i < 30; i++) {
    if (MoveFileEx(p.old, p.exe,
                   MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
      return true;
    Sleep(100);
  }
  return false;
}
bool swap(Paths &p) {
  Manifest m;
  if (!staged(p, m))
    return false;
  HANDLE before = readOnly(p.part);
  if (before == INVALID_HANDLE_VALUE)
    return false;
  bool verified = matches(before, m);
  CloseHandle(before);
  if (!verified)
    return false;
  HANDLE original = readOnly(p.exe);
  if (original == INVALID_HANDLE_VALUE)
    return false;
  bool safe = fileDigest(original, savedOriginal.digest);
  CloseHandle(original);
  if (!safe)
    return false;
  if (!MoveFileEx(p.exe, p.old,
                  MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    return false;
  if (!MoveFileEx(p.part, p.exe, MOVEFILE_WRITE_THROUGH)) {
    restore(p);
    return false;
  }
  locked = readOnly(p.exe);
  if (locked != INVALID_HANDLE_VALUE && matches(locked, m))
    return true;
  if (locked != INVALID_HANDLE_VALUE)
    CloseHandle(locked);
  locked = INVALID_HANDLE_VALUE;
  restore(p);
  return false;
}
bool restart(Paths &p, S args) {
  wchar_t updated[64];
  wsprintf(updated, L"%s /updated", args);
  auto h = launch(p.exe, updated);
  CloseHandle(locked);
  locked = INVALID_HANDLE_VALUE;
  bool ok = h && WaitForSingleObject(h, 5000) == WAIT_TIMEOUT;
  if (h)
    CloseHandle(h);
  DeleteFile(p.meta);
  if (!ok) {
    bool recovered = restore(p);
    HANDLE restored = recovered ? readOnly(p.exe) : INVALID_HANDLE_VALUE;
    auto previous =
        restored != INVALID_HANDLE_VALUE && matches(restored, savedOriginal)
            ? launch(p.exe, args)
            : nullptr;
    if (restored != INVALID_HANDLE_VALUE)
      CloseHandle(restored);
    if (previous)
      CloseHandle(previous);
    MessageBox(
        0,
        previous
            ? L"A nova versão não iniciou. O Radar voltou à versão anterior."
            : L"Falha ao validar a recuperação. Baixe novamente o Radar no "
              L"repositório oficial.",
        L"Aesir Radar", MB_ICONWARNING);
  }
  return ok;
}
void start(bool user) {
#ifdef RADAR_LOCAL
  if (user)
    MessageBox(win, L"Atualizações desativadas nesta compilação local.",
               L"Aesir Radar", MB_ICONINFORMATION);
  return;
#endif
  if (prompt || install)
    return;
  if (worker) {
    manualCheck |= user;
    return;
  }
  manualCheck = user;
  if (paths.init())
    worker = launch(paths.exe, L"/update-check");
  SetTimer(win, timer, worker ? 1000 : 86400000, 0);
  if (user && !worker)
    MessageBox(win, L"Não foi possível iniciar a consulta.", L"Aesir Radar",
               MB_ICONWARNING);
}
void tick() {
  if (cleanOld) {
    DeleteFile(paths.old);
    cleanOld = false;
  }
  if (prompt || install)
    return;
  if (!worker) {
    start(false);
    return;
  }
  if (WaitForSingleObject(worker, 0) != WAIT_OBJECT_0 ||
      !IsWindowEnabled(win) || GetLastActivePopup(win) != win)
    return;
  DWORD result = 99;
  GetExitCodeProcess(worker, &result);
  CloseHandle(worker);
  worker = 0;
  SetTimer(win, timer, 86400000, 0);
  prompt = true;
  if (result == 1) {
    Manifest m;
    if (staged(paths, m)) {
      wchar_t message[384];
      wsprintf(message,
               L"Versão %u.%u.%u disponível. O download e a assinatura foram "
               L"verificados.\n\nReiniciar o Radar agora para instalar? Suas "
               L"configurações e a sessão de Farm serão mantidas.\n\nSe "
               L"preferir esperar, use Verificar atualizações no menu lateral.",
               m.version / 10000, m.version / 100 % 100, m.version % 100);
      if (MessageBox(win, message, L"Atualização do Aesir Radar",
                     MB_YESNO | MB_ICONINFORMATION | MB_DEFBUTTON2) == IDYES) {
        if (swap(paths)) {
          install = true;
          DestroyWindow(win);
        } else
          MessageBox(win,
                     L"Não foi possível substituir o arquivo. Confira a "
                     L"permissão de escrita na pasta e tente novamente.",
                     L"Aesir Radar", MB_ICONWARNING);
      }
    } else
      result = 13;
  }
  if (result != 1 &&
      (manualCheck || result == 13 || result == 14 || result == 15))
    MessageBox(
        win,
        result == 0    ? L"Você já tem a versão mais recente."
        : result == 13 ? L"Assinatura inválida. A atualização foi recusada."
        : result == 14 ? L"Use uma pasta com permissão de escrita."
        : result == 15 ? L"Falha ao baixar ou validar o executável. A "
                         L"atualização foi cancelada."
                       : L"Não foi possível consultar a publicação no GitHub. "
                         L"Tente mais tarde.",
        L"Aesir Radar " RADAR_VERSION, result ? MB_ICONWARNING : MB_ICONINFORMATION);
  prompt = false;
}
void init(bool updated) {
#ifdef RADAR_LOCAL
  return;
#endif
  cleanOld = updated;
  if (!paths.init())
    return;
  SetTimer(win, timer, 15000, 0);
}
} // namespace Updates
