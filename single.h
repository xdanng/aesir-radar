wchar_t dataRoot[MAX_PATH];
void initPaths() {
#ifdef QA_BUILD
  GetModuleFileName(0, dataRoot, MAX_PATH);
  *wcsrchr(dataRoot, '\\') = 0;
#else
  DWORD n = GetEnvironmentVariable(L"LOCALAPPDATA", dataRoot, MAX_PATH);
  if (!n || n > MAX_PATH - 55) {
    if (!testing)
      MessageBox(nullptr,
                 L"Não foi possível localizar a pasta de dados. Verifique "
                 L"LOCALAPPDATA e o tamanho do caminho. (17)",
                 L"Aesir Radar 2.7", MB_ICONERROR);
    ExitProcess(17);
  }
  wcscat(dataRoot, L"\\AesirRadar");
  CreateDirectory(dataRoot, 0);
#endif
  wsprintf(cfg, L"%s\\AesirRadar.dat", dataRoot);
}
// Only the /synth worker touches the large resource. It unpacks in a fresh
// temporary directory and waits for the independent one-shot generator.
int createAudio(const char *cmd) {
  char hex[513] = {}, privacy[17] = {};
  if (sscanf(cmd, "%512[0-9A-F] %16[0-9A-F]", hex, privacy) != 2 ||
      strlen(privacy) != 16 || strlen(hex) % 4)
    return 22;
  auto res = FindResource(app, MAKEINTRESOURCE(500), RT_RCDATA);
  if (!res)
    return 23;
  auto data = LockResource(LoadResource(app, res));
  DWORD bytes = SizeofResource(app, res);
  if (!data || !bytes)
    return 24;
  wchar_t temp[MAX_PATH] = {}, folder[MAX_PATH + 64], exe[MAX_PATH + 96],
          args[1900];
  DWORD count = GetTempPath(MAX_PATH, temp);
  if (!count || count > MAX_PATH - 50)
    return 25;
  wsprintf(folder, L"%sAesir-%08X-%08X", temp, GetCurrentProcessId(),
           GetTickCount());
  if (!CreateDirectory(folder, 0))
    return 26;
  wsprintf(exe, L"%s\\Voz.exe", folder);
  HANDLE f = CreateFile(exe, GENERIC_WRITE, 0, 0, CREATE_NEW,
                        FILE_ATTRIBUTE_NORMAL, 0);
  DWORD rc = 27, written = 0;
  if (f != INVALID_HANDLE_VALUE) {
    bool ok = WriteFile(f, data, bytes, &written, 0) && written == bytes;
    HANDLE readLock = INVALID_HANDLE_VALUE;
    if (ok)
      ok = FlushFileBuffers(f) != 0;
    CloseHandle(f);
    if (ok) {
      readLock = CreateFile(exe, GENERIC_READ, FILE_SHARE_READ, 0,
                            OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, 0);
      ok =
          readLock != INVALID_HANDLE_VALUE && GetFileSize(readLock, 0) == bytes;
      BYTE part[32768];
      DWORD got;
      for (DWORD start = 0; ok && start < bytes;) {
        DWORD count = min((DWORD)sizeof part, bytes - start);
        ok = ReadFile(readLock, part, count, &got, 0) && got == count &&
             !memcmp(part, (BYTE *)data + start, count);
        start += count;
      }
    }
    if (ok) {
      swprintf(args, 1900, L"\"%ls\" %hs %hs \"%ls\"", exe, hex, privacy,
               dataRoot);
      PROCESS_INFORMATION pi = {};
      STARTUPINFO si = {sizeof si};
      if (CreateProcess(exe, args, 0, 0, FALSE,
                        CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, 0,
                        folder, &si, &pi)) {
        CloseHandle(pi.hThread);
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &rc);
        CloseHandle(pi.hProcess);
      }
    }
    if (readLock != INVALID_HANDLE_VALUE)
      CloseHandle(readLock);
    DeleteFile(exe);
  }
  RemoveDirectory(folder);
  return rc;
}
