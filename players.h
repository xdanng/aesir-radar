bool queueFarmVoice() {
  if (!hd || !warn || synthProcess || !(p.sound == 1 || p.sound == 3))
    return false;
  while (farmVoice < names.n) {
    int i = farmVoice++;
    if (!*names.a[i])
      continue;
    wchar_t phrase[80];
    deathWords(i, phrase);
    VoiceKey key(phrase);
    if (!key.ready() && !key.blocked() && runSynth(key)) {
      SetTimer(win, 5, 1000, 0);
      return true;
    }
  }
  return false;
}
void enableAlerts(bool value) {
  warn = value;
  WritePrivateProfileString(L"Farm", L"Alertas", warn ? L"1" : L"0", farmIni);
  endLog();
  watching = false;
  bootAt = now();
  nextCheck = 0;
  lastPvOk = 0;
  if (warn) {
    nextPoll = 0;
    discoverLog();
    beginLog();
    readLive();
    scanVoices(true);
  }
}
#include "dialog.h"
void farmClick(int id) {
  if (!anyNick() && (id < 20 || id > 23))
    return;
  if (id == 34 || id == 35) {
    int pages = (names.n + 2) / 3;
    if (pages > 1)
      selected = 3 * ((selected / 3 + pages + (id == 34 ? -1 : 1)) % pages);
    offset = 0;
  } else if (id >= 20 && id <= 22 && names.n) {
    int i = selected / 3 * 3 + id - 20;
    if (i < names.n) {
      selected = i;
      offset = 0;
    }
  } else if (id == 23 || (id >= 20 && id <= 22))
    DialogBox(app, MAKEINTRESOURCE(25), win, players);
  else if (id == 24)
    enableAlerts(!warn);
  else if (id == 25 &&
           MessageBox(win,
                      L"Zerar as métricas da sessão para todos os personagens? "
                      L"O histórico de drops será mantido.",
                      L"Nova sessão", MB_YESNO | MB_ICONQUESTION) == IDYES)
    resetStats();
  else if (id == 26 && !job && nextFull <= now() + 10 && now() >= blockUntil) {
    nextFull = 0;
    farmTick();
  } else if (id >= 27 && id <= 30) {
    view = id - 27;
    offset = 0;
  } else if (id == 31 || id == 32)
    offset += (id == 31 ? -1 : 1) * shown;
  else if (id == 33)
    noticeDeath(selected, true);
  refresh();
}
