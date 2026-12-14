#include <sapi.h>
// Only the short-lived helper loads COM and the Windows speech engine.
bool speak(S words) {
  auto ole = LoadLibraryExW(L"ole32.dll", 0, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!ole)
    return false;
  auto init = (decltype(&CoInitializeEx))GetProcAddress(ole, "CoInitializeEx");
  auto create =
      (decltype(&CoCreateInstance))GetProcAddress(ole, "CoCreateInstance");
  auto done = (decltype(&CoUninitialize))GetProcAddress(ole, "CoUninitialize");
  if (!init || !create || !done || FAILED(init(0, COINIT_APARTMENTTHREADED)))
    return false;
  bool ok = false;
  {
    Com<ISpVoice> v;
    if (SUCCEEDED(create(__uuidof(SpVoice), 0, CLSCTX_INPROC_SERVER,
                         __uuidof(ISpVoice), (void **)&v.ptr))) {
#ifdef TEST_WAVE
      Com<ISpStream> stream;
      const GUID fmt = {0xc31adbae,
                        0x527f,
                        0x4ff5,
                        {0xa2, 0x30, 0xf6, 0x2b, 0xb6, 0x1f, 0xf7, 0x0c}};
      WAVEFORMATEX wave = {WAVE_FORMAT_PCM, 1, 22050, 44100, 2, 16, 0};
      if (FAILED(create(__uuidof(SpStream), 0, CLSCTX_INPROC_SERVER,
                        __uuidof(ISpStream), (void **)&stream.ptr)) ||
          FAILED(stream->BindToFile(L"voice-test.wav", SPFM_CREATE_ALWAYS, &fmt,
                                    &wave, 0)) ||
          FAILED(v->SetOutput(stream.ptr, FALSE)))
        return false;
#endif
      ok = SUCCEEDED(v->Speak(words, SPF_IS_NOT_XML, nullptr));
#ifdef TEST_WAVE
      stream->Close();
#endif
    }
  }
  done();
  FreeLibrary(ole);
  return ok;
}
S spokenName(S name) {
  if (!lstrcmpi(name, L"Hellsgate"))
    return L"Réls guêit";
  if (!lstrcmpi(name, L"TDM"))
    return L"T D M";
  if (!lstrcmpi(name, L"Arena PvP"))
    return L"Arena P V P";
  if (!lstrcmpi(name, L"Dark Guardian"))
    return L"Dárk Guárdian";
  return name;
}
#include "auto_voice.h"
// The helper loads only the requested resource, never the whole sound bank.
bool playName(S name, int lead) {
  VoiceKey cached(name, lead);
  if (cached.resource) {
    int i = cached.resource - 300;
    auto res = FindResource(app, MAKEINTRESOURCE(300 + i), RT_RCDATA);
    auto data = res ? LoadResource(app, res) : nullptr;
    auto bytes = data ? LockResource(data) : nullptr;
    if (bytes) {
#ifdef TEST_BANK
      wchar_t path[40];
      wsprintf(path, L"check-%d.wav", i);
      auto f = _wfopen(path, L"wb");
      if (f) {
        fwrite(bytes, SizeofResource(app, res), 1, f);
        fclose(f);
        return true;
      }
#else
      if (PlaySoundW((LPCWSTR)bytes, nullptr,
                     SND_MEMORY | SND_SYNC | SND_NODEFAULT))
        return true;
#endif
    }
  }
  if (!cached.builtin && !cached.blocked() && cached.ready()) {
#ifdef TEST_BANK
    if (CopyFile(cached.path, L"cached-test.wav", FALSE))
      return true;
#else
    if (PlaySoundW(cached.path, 0, SND_FILENAME | SND_SYNC | SND_NODEFAULT))
      return true;
#endif
  }
  return speak(cached.words);
}
bool playNames(S input) {
  bool ok = true;
  while (*input) {
    S end = wcschr(input, L'|');
    size_t len = end ? size_t(end - input) : wcslen(input);
    if (len > 63)
      return false;
    wchar_t name[64] = {};
    wmemcpy(name, input, len);
    S body = name;
    int lead = -1;
    if (len >= 5 && name[4] == L':' && wcsspn(name, L"0123456789") == 4) {
      int code = _wtoi(name);
      if (code > 1441)
        return false;
      lead = code - 1;
      body += 5;
    }
    if (len && !playName(body, lead))
      ok = false;
    if (!end)
      break;
    input = end + 1;
  }
  return ok;
}
void appendVoice(wchar_t *text, const Event &e, int minutes) {
  S name = e.name;
  auto out = text + wcslen(text);
  wsprintf(out, L"%04d:", p.sound == 1 ? minutes + 1 : 0);
  out += 5;
  for (S c = spokenName(name); *c; c++)
    *out++ = *c == '|' || *c == '"' || *c < 32 ? L' ' : *c;
  *out = 0;
}
void announce(S words) {
  if (!p.sound || testing)
    return;
  if ((p.sound == 1 || p.sound == 3) && words && *words) {
    wchar_t exe[MAX_PATH], args[4096];
    GetModuleFileName(0, exe, MAX_PATH);
    wsprintf(args, L"\"%s\" /say ", exe);
    size_t n = wcslen(args);
    for (; *words && n < 4095; words++)
      args[n++] = *words == '"' || *words < 32 ? ' ' : *words;
    args[n] = 0;
    STARTUPINFO si = {sizeof(si)};
    PROCESS_INFORMATION pi = {};
    if (CreateProcess(exe, args, 0, 0, FALSE, CREATE_NO_WINDOW, 0, 0, &si,
                      &pi)) {
      CloseHandle(pi.hThread);
      CloseHandle(pi.hProcess);
      return;
    }
  }
  MessageBeep(MB_ICONASTERISK);
}
int chooseSound(bool preview) {
  HMENU menu = CreatePopupMenu();
  POINT pos;
  GetCursorPos(&pos);
  if (preview) {
    for (int i = 0; i < cache.count; i++)
      if (active(i)) {
        wchar_t label[160];
        int j = 0;
        for (S c = p.e[i].name; *c; c++) {
          if (*c == '&')
            label[j++] = '&';
          label[j++] = *c;
        }
        label[j] = 0;
        if (p.sound == 1 && offsetAt(i, 1) >= 0) {
          auto sub = CreatePopupMenu();
          for (int k = 0; k < 16 && offsetAt(i, k) >= 0; k++) {
            int m = offsetAt(i, k);
            wchar_t t[100];
            if (m)
              wsprintf(t, L"%d min antes    %s", m, voiceStatus(p.e[i], m));
            else
              wsprintf(t, L"Na hora    %s", voiceStatus(p.e[i], m));
            AppendMenu(sub, MF_STRING, 1 + i + 64 * k, t);
          }
          AppendMenu(menu, MF_POPUP, (UINT_PTR)sub, label);
        } else {
          if (p.sound == 1 || p.sound == 3) {
            wcscat(label, L"\t");
            wcscat(label, voiceStatus(p.e[i], p.e[i].lead));
          }
          AppendMenu(menu, MF_STRING, i + 1, label);
        }
      }
  } else {
    S modes[] = {L"Sem som", L"Voz HD • tempo e nome", L"Som do Windows",
                 L"Voz HD • só o nome"};
    int order[] = {1, 3, 2, 0};
    for (int k : order)
      AppendMenu(menu, MF_STRING | (p.sound == k ? MF_CHECKED : 0), k + 1,
                 modes[k]);
  }
  int result = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pos.x,
                              pos.y, 0, win, 0);
  DestroyMenu(menu);
  return result - 1;
}
