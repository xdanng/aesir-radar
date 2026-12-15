bool queueFarmVoice() {
  if (!hd || !warn || !(deathNotices & pvpNotice) || synthProcess || !(p.sound == 1 || p.sound == 3))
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
void setDeathNotices(int mask) {
  wchar_t setting[] = {wchar_t(L'0' + mask), 0};
  if (!WritePrivateProfileString(L"Farm", L"AvisosMorte", setting, farmIni)) {
    MessageBox(win, L"Não foi possível salvar os avisos de morte.",
               L"Meu farm", MB_ICONWARNING);
    return;
  }
  bool resumed = (mask & pvpNotice) && !(deathNotices & pvpNotice);
  deathNotices = mask;
  if (visibleDeath && !(mask & visibleDeath)) {
    KillTimer(pop, 4);
    ShowWindow(pop, SW_HIDE);
    visibleDeath = 0;
  }
  if (!warn && mask) {
    warn = true;
    bootAt = now();
    nextCheck = nextPoll = 0;
  }
  if (resumed) {
    // Ignore delayed PvP reports from the muted interval for display only.
    pvpMutedThrough = now();
    if (hd) scanVoices(true);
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
    setDeathNotices(deathNotices ? 0 : allNotices);
  else if (id == 36 || id == 37)
    setDeathNotices(deathNotices ^ (id == 36 ? pvpNotice : logNotice));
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
