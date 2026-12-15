// Keep the first interval in the original Event for 1.x settings compatibility.
// Extra values are stored as minutes+1 so zero can represent an empty slot.
struct More {
  unsigned short offsets[15];
};
struct AlarmData {
  DWORD magic;
  More rows[64];
  unsigned char art[64];
  // Reuse the former little-endian 0/1 animation flag without moving the rows.
  unsigned char noMotion, keepOnTaskbar;
  unsigned short reserved;
} alarms = {0x18334C41};
static_assert(sizeof(AlarmData) == 1992, "Preserve the 2.9 settings layout");
int offsetAt(int i, int j) {
  if (!j)
    return p.e[i].lead;
  return j < 16 ? alarms.rows[i].offsets[j - 1] - 1 : -1;
}
bool parseOffsets(S text, int &first, More &rest) {
  int vals[16] = {}, n = 0;
  rest = {};
  while (*text) {
    if (*text == L' ' || *text == ',' || *text == ';') {
      ++text;
      continue;
    }
    if (*text < '0' || *text > '9')
      return false;
    int x = 0;
    while (*text >= '0' && *text <= '9') {
      x = x * 10 + *text++ - '0';
      if (x > 1440)
        return false;
    }
    int j = 0;
    while (j < n && vals[j] > x)
      ++j;
    if (j < n && vals[j] == x)
      continue;
    if (n == 16)
      return false;
    for (int k = n; k > j; --k)
      vals[k] = vals[k - 1];
    vals[j] = x;
    n++;
  }
  if (!n)
    return false;
  first = vals[0];
  for (int j = 1; j < n; j++)
    rest.offsets[j - 1] = vals[j] + 1;
  return true;
}
void formatOffsets(int i, wchar_t *out, bool shortForm) {
  *out = 0;
  int n = 0;
  for (; n < 16 && offsetAt(i, n) >= 0; n++) {
    int m = offsetAt(i, n);
    wchar_t tmp[24];
    wsprintf(tmp, L"%d", m);
    if (n)
      wcscat(out, shortForm ? L", " : L" ");
    wcscat(out, shortForm && !m ? L"agora" : tmp);
  }
  if (shortForm) {
    if (!p.e[i].lead)
      wcscpy(out, L"Na hora");
    else if (n == 1)
      wsprintf(out, L"%d min antes", p.e[i].lead);
    else if (n > 3 || wcslen(out) > 15)
      wsprintf(out, L"%d avisos", n);
    else if (offsetAt(i, n - 1))
      wcscat(out, L" min");
    else {
      wchar_t *suffix = wcsstr(out, L", agora");
      if (suffix)
        wcscpy(suffix, L" min + início");
    }
  }
}
void readAlarms() {
  alarms = {0x18334C41};
  FILE *f = _wfopen(cfg, L"rb");
  AlarmData d = {};
  bool good = false;
  if (f) {
    if (!fseek(f, -(long)sizeof d, SEEK_END) &&
        ftell(f) >= long(legacySize + 4))
      good = fread(&d, sizeof d, 1, f) == 1 && d.magic == alarms.magic;
    if (!good) {
      struct Old {
        DWORD magic;
        unsigned short list[64][7];
      } legacy = {};
      if (!fseek(f, -(long)sizeof legacy, SEEK_END) &&
          ftell(f) >= long(legacySize + 4) &&
          fread(&legacy, sizeof legacy, 1, f) == 1 &&
          legacy.magic == 0x17334C41) {
        good = true;
        for (int i = 0; i < 64; i++)
          memcpy(d.rows[i].offsets, legacy.list[i], 14);
      }
    }
    fclose(f);
  }
  if (!good) {
    if (p.e[8].lead == 5)
      alarms.rows[8] = {{2, 1}};
    return;
  }
  alarms.noMotion = d.noMotion == 1;
  alarms.keepOnTaskbar = d.keepOnTaskbar == 1;
  for (int i = 0; i < 64; i++) {
    alarms.art[i] = d.art[i] < 5 ? d.art[i] : 0;
    int last = p.e[i].lead + 1;
    for (int j = 0; j < 15; j++) {
      int value = d.rows[i].offsets[j];
      if (value <= 0 || value >= last)
        break;
      alarms.rows[i].offsets[j] = value;
      last = value;
    }
  }
}
