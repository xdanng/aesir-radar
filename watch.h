// Only metadata and newly appended lines from the shared client log.
wchar_t liveLog[MAX_PATH + 64];
DWORD logPos;
FILETIME birth;
bool watching;
char partial[1024];
int used;
I seenTick[16];
int ring;
void endLog();
bool retryRead;
void discoverLog() {
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snap == INVALID_HANDLE_VALUE)
    return;
  PROCESSENTRY32W e = {sizeof(e)};
  wchar_t found[MAX_PATH + 64] = {};
  if (Process32FirstW(snap, &e))
    do {
      if (lstrcmpi(e.szExeFile, L"Game_x64.exe"))
        continue;
      auto h =
          OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, 0, e.th32ProcessID);
      if (!h)
        continue;
      DWORD n = MAX_PATH;
      wchar_t name[MAX_PATH + 64] = {};
      bool ok = QueryFullProcessImageNameW(h, 0, name, &n);
      CloseHandle(h);
      if (ok && wcsrchr(name, '\\')) {
        wcscpy(wcsrchr(name, '\\'), L"\\Logs\\premium_client.txt");
        if (GetFileAttributes(name) != INVALID_FILE_ATTRIBUTES) {
          wcscpy(found, name);
          break;
        }
      }
    } while (Process32NextW(snap, &e));
  CloseHandle(snap);
  if (lstrcmpi(found, liveLog)) {
    endLog();
    wcscpy(liveLog, found);
    watching = false;
    used = 0;
  }
}
bool zeroLife(char *line) {
  if (!strstr(line, "[sempre:passive_chamada]") || !strstr(line, " vida=0 "))
    return false;
  auto tick = strstr(line, " tick=");
  if (!tick)
    return false;
  I t = _atoi64(tick + 6);
  if (t <= 0)
    return false;
  for (auto x : seenTick)
    if (x == t)
      return false;
  seenTick[ring++ % 16] = t;
  return true;
}
void readLive() {
  retryRead = false;
  if (!*liveLog || !warn)
    return;
  WIN32_FILE_ATTRIBUTE_DATA a;
  if (!GetFileAttributesEx(liveLog, GetFileExInfoStandard, &a)) {
    if (GetLastError() == ERROR_FILE_NOT_FOUND) {
      logPos = 0;
      used = 0;
    } else
      retryRead = true;
    return;
  }
  if (a.nFileSizeHigh) {
    watching = false;
    return;
  }
  if (!watching) {
    logPos = a.nFileSizeLow;
    birth = a.ftCreationTime;
    watching = true;
    used = 0;
    return;
  }
  if (CompareFileTime(&birth, &a.ftCreationTime) || a.nFileSizeLow < logPos) {
    logPos = 0;
    used = 0;
    birth = a.ftCreationTime;
  }
  if (a.nFileSizeLow == logPos)
    return;
  if (a.nFileSizeLow - logPos > 65536) {
    logPos = a.nFileSizeLow - 65536;
    used = 0;
  }
  auto h = CreateFile(liveLog, GENERIC_READ,
                      FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0,
                      OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
  if (h == INVALID_HANDLE_VALUE) {
    retryRead = true;
    return;
  }
  LARGE_INTEGER at = {};
  at.QuadPart = logPos;
  char b[4096];
  DWORD n = 0;
  if (SetFilePointerEx(h, at, 0, FILE_BEGIN) && ReadFile(h, b, sizeof b, &n, 0))
    logPos += n;
  retryRead = logPos < a.nFileSizeLow;
  CloseHandle(h);
  bool alert = false;
  for (DWORD j = 0; j < n; j++) {
    if (b[j] == '\n') {
      partial[used] = 0;
      if (zeroLife(partial))
        alert = true;
      used = 0;
    } else if (used < 1023)
      partial[used++] = b[j];
  }
  if (alert) {
    noticeDeath(-1);
    saveFarm();
    if (tab == 3)
      refresh();
  }
}
constexpr int logMessage = WM_APP + 20, pvpMessage = WM_APP + 21;
HANDLE directory = INVALID_HANDLE_VALUE, waitToken;
OVERLAPPED io = {};
DWORD changes[1024];
UINT generation;
void CALLBACK deliverLog(void *context, BOOLEAN) {
  PostMessage(win, logMessage, (WPARAM)context, 0);
}
void endLog() {
  ++generation;
  if (waitToken) {
    UnregisterWaitEx(waitToken, INVALID_HANDLE_VALUE);
    waitToken = 0;
  }
  if (directory != INVALID_HANDLE_VALUE) {
    if (io.hEvent) {
      CancelIoEx(directory, &io);
      DWORD n;
      GetOverlappedResult(directory, &io, &n, TRUE);
    }
    CloseHandle(directory);
    directory = INVALID_HANDLE_VALUE;
  }
  if (io.hEvent)
    CloseHandle(io.hEvent);
  io = {};
}
bool armLog() {
  HANDLE ev = io.hEvent;
  io = {};
  io.hEvent = ev;
  ResetEvent(ev);
  if (!ReadDirectoryChangesW(directory, changes, sizeof changes, FALSE,
                             FILE_NOTIFY_CHANGE_FILE_NAME |
                                 FILE_NOTIFY_CHANGE_SIZE |
                                 FILE_NOTIFY_CHANGE_LAST_WRITE,
                             nullptr, &io, nullptr)) {
    CloseHandle(directory);
    directory = INVALID_HANDLE_VALUE;
    CloseHandle(ev);
    io = {};
    return false;
  }
  if (!RegisterWaitForSingleObject(&waitToken, ev, deliverLog,
                                   (void *)(UINT_PTR)++generation, INFINITE,
                                   WT_EXECUTEONLYONCE)) {
    waitToken = 0;
    endLog();
    return false;
  }
  return true;
}
void beginLog() {
  if (!warn || !*liveLog || waitToken)
    return;
  wchar_t folder[MAX_PATH + 64];
  wcscpy(folder, liveLog);
  auto cut = wcsrchr(folder, '\\');
  if (!cut)
    return;
  *cut = 0;
  directory = CreateFile(folder, FILE_LIST_DIRECTORY,
                         FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         0, OPEN_EXISTING,
                         FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, 0);
  if (directory == INVALID_HANDLE_VALUE)
    return;
  io.hEvent = CreateEvent(0, TRUE, FALSE, 0);
  if (!io.hEvent) {
    endLog();
    return;
  }
  armLog();
}
void changedLog(WPARAM tag) {
  if (tag != generation || !waitToken)
    return;
  UnregisterWaitEx(waitToken, INVALID_HANDLE_VALUE);
  waitToken = 0;
  DWORD n;
  if (!GetOverlappedResult(directory, &io, &n, FALSE)) {
    endLog();
    return;
  }
  armLog();
  readLive();
}
bool runningFull;
I nextCheck, lastPvOk, blockUntil;
int failures;
bool querying;
Response pv;
DWORD WINAPI pollPvp(void *) {
  int err = fetchFarm(false, pv);
  PostMessage(win, pvpMessage, err, 0);
  return 0;
}
void finishPvp(int err) {
  querying = false;
  if (!warn || !anyNick() || !names.same(pv.who))
    return;
  const I t = now();
  bool repaint = !lastPvOk || failures || nextFull - t <= 10;
  if (!err && pv.pvp) {
    failures = 0;
    lastPvOk = t;
    acceptFarm(pv);
  } else {
    if (!failures) alarmLog("pvp-error", -1, err);
    failures = min(5, failures + 1);
    nextPoll = t + min(300, 10 << failures);
    if (pv.retry) {
      blockUntil = t + pv.retry;
      nextPoll = max(nextPoll, blockUntil);
    }
  }
  if ((repaint || failures) && tab == 3 && IsWindowVisible(win))
    refresh();
}
void pollNow(I t) {
  if (!warn || querying || !anyNick() || t < nextPoll || t < blockUntil)
    return;
  nextPoll = t + 4;
  if (!prepareResponse(pv, false))
    return;
  querying = QueueUserWorkItem(pollPvp, 0, WT_EXECUTEDEFAULT) != 0;
}
void farmTick() {
  if (!anyNick())
    return;
  I t = now();
  if (t >= nextCheck) {
    if (warn) {
      discoverLog();
      beginLog();
      readLive();
    }
    nextCheck = t + 60;
  } else if (!waitToken || retryRead)
    readLive();
  if (job && WaitForSingleObject(job, 0) != WAIT_TIMEOUT) {
    DWORD result;
    GetExitCodeProcess(job, &result);
    CloseHandle(job);
    job = 0;
    onlineFarm = false;
    if (!result && readResponse()) {
      if (answer.retry) {
        blockUntil = t + answer.retry;
        nextFull = max(blockUntil, nextFull);
      }
      acceptFarm();
    }
    releaseResponse(answer);
    DeleteFile(farmOut);
    if (tab == 3 && IsWindowVisible(win))
      refresh();
  }
  pollNow(t);
  if (job || t < nextFull || t < blockUntil)
    return;
  nextFull = t + 60;
  wchar_t path[MAX_PATH], args[MAX_PATH + 40];
  GetModuleFileName(0, path, MAX_PATH);
  wsprintf(args, L"\"%s\" /farm", path);
  PROCESS_INFORMATION pi = {};
  STARTUPINFO si = {sizeof si};
  if (CreateProcess(path, args, 0, 0, FALSE,
                    CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, 0, 0, &si,
                    &pi)) {
    CloseHandle(pi.hThread);
    job = pi.hProcess;
    runningFull = true;
  }
  if (tab == 3 && IsWindowVisible(win))
    refresh();
}
void startFarm() {
  KillTimer(win, 8);
  endLog();
  if (!anyNick() && job) {
    CloseHandle(job);
    job = 0;
  }
  if (anyNick()) {
    nextCheck = nextFull = nextPoll = 0;
    farmTick();
    SetTimer(win, 8, 2000, 0);
  }
}
