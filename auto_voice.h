// Cache by spoken text. Only the one-shot worker needs Python or network
// access.
struct VoiceKey {
  wchar_t path[MAX_PATH + 64], local[MAX_PATH + 64], hex[513], words[128],
      privacy[17];
  bool builtin = false;
  int resource = 0;
  unsigned long long encode(S name) {
    unsigned long long key = 14695981039346656037ULL;
    int n = 0;
    for (; *name && n < 508; name++) {
      unsigned c = (*name == '"' || *name == '|' || *name < 32) ? 32 : *name;
      for (int shift = 0; shift <= 8; shift += 8) {
        unsigned b = (c >> shift) & 255;
        key = (key ^ b) * 1099511628211ULL;
        S digits = L"0123456789ABCDEF";
        hex[n++] = digits[b >> 4];
        hex[n++] = digits[b & 15];
      }
    }
    hex[n] = 0;
    return key;
  }
  VoiceKey(S name, int lead = -1) {
    name = spokenName(name);
    int index = -1;
    for (int i = 0; i < 9; i++)
      if (!lstrcmpi(name, spokenName(base[i].name)))
        index = i;
    if (index >= 0) {
      if (lead == -1)
        resource = 300 + index;
      if (lead == 5)
        resource = 400 + index;
      if (index < 8 && lead == 1)
        resource = 420 + index;
      if (index < 8 && lead == 0)
        resource = 428 + index;
      if (index == 8 && lead == 1)
        resource = 409;
      if (index == 8 && lead == 0)
        resource = 410;
    }
    builtin = resource != 0;
    wchar_t dir[MAX_PATH + 30];
    folder(dir);
    auto id = encode(name);
    wsprintf(privacy, L"%08X%08X", DWORD(id >> 32), DWORD(id));
    wsprintf(local, L"%s\\%s.local", dir, privacy);
    if (lead < 0)
      wcscpy(words, name);
    else {
      if (index == 6)
        name = L"Tê dê ême";
      if (index == 7)
        name = L"Arena pê vê pê";
      if (index == 8)
        name = L"Réls Guêit";
      S article = index == 7 ? L"a" : index >= 0 ? L"o" : L"o evento";
      if (lead == 0)
        wsprintf(words, L"Começa agora %s %s", article, name);
      else if (lead == 1)
        wsprintf(words, L"Falta um minuto para %s %s", article, name);
      else
        wsprintf(words, L"Faltam %d minutos para %s %s", lead, article, name);
    }
    auto key = encode(words);
    wsprintf(path, L"%s\\%08X%08X.wav", dir, DWORD(key >> 32), DWORD(key));
  }
  static void folder(wchar_t *dir) { wsprintf(dir, L"%s\\Vozes", dataRoot); }
  bool blocked() const {
    return GetFileAttributes(local) != INVALID_FILE_ATTRIBUTES;
  }
  bool ready() const {
    if (builtin)
      return true;
    WIN32_FILE_ATTRIBUTE_DATA a = {};
    return GetFileAttributesEx(path, GetFileExInfoStandard, &a) &&
           !a.nFileSizeHigh && a.nFileSizeLow > 44 && a.nFileSizeLow < 2000000;
  }
  bool allow(bool enabled) {
    if (enabled)
      return !blocked() || DeleteFile(local);
    wchar_t dir[MAX_PATH + 30];
    folder(dir);
    CreateDirectory(dir, 0);
    HANDLE f = CreateFile(local, GENERIC_WRITE, FILE_SHARE_READ, 0, OPEN_ALWAYS,
                          FILE_ATTRIBUTE_NORMAL, 0);
    if (f == INVALID_HANDLE_VALUE)
      return false;
    CloseHandle(f);
    return true;
  }
};
HANDLE synthProcess;
wchar_t lastRequest[513];
bool synthesisFailed = false;
bool runSynth(const VoiceKey &key) {
  wchar_t exe[MAX_PATH], args[1200];
  GetModuleFileName(0, exe, MAX_PATH);
  swprintf(args, 1200, L"\"%ls\" /synth %ls %ls", exe, key.hex, key.privacy);
  STARTUPINFO si = {sizeof(si)};
  PROCESS_INFORMATION pi = {};
  if (!CreateProcess(exe, args, 0, 0, FALSE,
                     CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, 0, 0, &si,
                     &pi))
    return false;
  CloseHandle(pi.hThread);
  synthProcess = pi.hProcess;
  wcscpy(lastRequest, key.hex);
  return true;
}
int nextVoice, voiceRound, farmVoice;
bool queueFarmVoice();
int wishScan;
bool queueDropVoice(bool reset);
bool rescanVoices;
void scanVoices(bool restart) {
  if (testing || !win)
    return;
  if (synthProcess) {
    if (restart)
      rescanVoices = true;
    if (WaitForSingleObject(synthProcess, 0) == WAIT_TIMEOUT)
      return;
    DWORD result = 0;
    GetExitCodeProcess(synthProcess, &result);
    if (result)
      synthesisFailed = true;
    CloseHandle(synthProcess);
    synthProcess = nullptr;
    restart = rescanVoices;
    rescanVoices = false;
  }
  KillTimer(win, 5);
  if (restart) {
    voiceRound = 0;
    nextVoice = 0;
    farmVoice = 0;
    wishScan = 0;
    synthesisFailed = false;
  }
  if (p.sound != 1 && p.sound != 3)
    return;
  while (nextVoice < 16 * cache.count) {
    int j = nextVoice % 16;
    int i = nextVoice++ / 16;
    if (!active(i) || !p.e[i].on || offsetAt(i, j) < 0 ||
        (p.sound == 3 && j > 0))
      continue;
    VoiceKey key(p.e[i].name, p.sound == 1 ? offsetAt(i, j) : -1);
    if (key.ready() || key.blocked())
      continue;
    if (runSynth(key)) {
      SetTimer(win, 5, 1000, 0);
      refresh();
      return;
    }
    synthesisFailed = true;
    break;
  }
  if (queueDropVoice(restart))
    return;
  if (queueFarmVoice())
    return;
  if (synthesisFailed && voiceRound < 2) {
    ++voiceRound;
    nextVoice = 0;
    farmVoice = 0;
    wishScan = 0;
    synthesisFailed = false;
    SetTimer(win, 5, voiceRound == 1 ? 120000 : 900000, 0);
  }
  refresh();
}
S voiceStatus(const Event &e, int minutes) {
  VoiceKey k(e.name, p.sound == 1 ? minutes : -1);
  if (k.builtin)
    return L"HD";
  if (k.blocked())
    return L"Windows";
  if (k.ready())
    return L"HD";
  if (synthProcess && !wcscmp(k.hex, lastRequest))
    return L"Gerando…";
  return L"Windows • HD pendente";
}
