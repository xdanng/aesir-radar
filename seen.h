// Retain only compact fingerprints of displayed or deliberately skipped
// records. A queued event becomes seen only when its toast is actually shown.
using DropId = unsigned long long;
struct SeenDrops {
  DWORD magic, cursor;
  DropId ids[100];
} seen;
bool rememberDirty, canResume, saveFailed;
DropId queueIds[50];
bool caughtUp[50];
int grouped[50];
void resetSeen() {
  seen = {0x31534452, 0};
  canResume = false;
  rememberDirty = false;
}
void restoreSeen() {
  resetSeen();
  SeenDrops disk = {};
  if (farmRead(seenPath, &disk, sizeof disk) && disk.magic == seen.magic &&
      disk.cursor < 100) {
    seen = disk;
    canResume = true;
  }
}
DropId dropId(const RareItem &d, int occurrence) {
  DropId h = 14695981039346656037ULL;
  auto mix = [&](DropId v) { h = (h ^ v) * 1099511628211ULL; };
  mix(d.time);
  mix(d.tier);
  mix(d.source);
  mix(occurrence);
  S fields[] = {d.item, d.nick, d.map, d.mob};
  for (S s : fields) {
    while (*s)
      mix(*s++);
    mix(0);
  }
  return h ? h : 1;
}
bool knownDrop(DropId id) {
  for (auto v : seen.ids)
    if (v == id)
      return true;
  for (int i = 0; i < pendingRare; i++)
    if (queueIds[i] == id)
      return true;
  return false;
}
void markSeen(DropId id) {
  if (!id)
    return;
  seen.ids[seen.cursor] = id;
  seen.cursor = (seen.cursor + 1) % 100;
  rememberDirty = true;
}
void flushSeen() {
  if (!rememberDirty || !*seenPath)
    return;
  saveFailed = !farmWrite(seenPath, &seen, sizeof seen);
  rememberDirty = saveFailed;
}
void shiftQueue() {
  if (!pendingRare)
    return;
  --pendingRare;
  memmove(queueRare, queueRare + 1, pendingRare * sizeof(RareItem));
  memmove(queueIds, queueIds + 1, pendingRare * sizeof(DropId));
  memmove(caughtUp, caughtUp + 1, pendingRare * sizeof(bool));
  memmove(grouped, grouped + 1, pendingRare * sizeof(int));
}
bool enqueueDrop(const RareItem &d, DropId id, bool missed, int extra = 0) {
  if (pendingRare >= 50)
    return false;
  int i = pendingRare++;
  queueRare[i] = d;
  queueIds[i] = id;
  caughtUp[i] = missed;
  grouped[i] = extra;
  return true;
}
void collectDrops(I t) {
  bool baseline = !hasBaseline && !canResume;
  bool catchup = !baseline && (!hasBaseline || t - latestWorld > 600);
  DropId ids[50] = {};
  int lastGeneral = -1, ordinary = 0;
  for (int j = 0; j < incoming.count; j++) {
    auto &d = incoming.rows[j];
    // Show incomplete records in the history without making them alertable.
    if (!d.time || d.dateOnly || !*d.nick)
      continue;
    int same = 0;
    for (int k = 0; k < j; k++)
      if (!incoming.rows[k].dateOnly && sameRare(d, incoming.rows[k]))
        same++;
    auto id = dropId(d, same);
    if (knownDrop(id) || d.time > t + 90)
      continue;
    bool fav = wanted(d);
    Mobile::worldDrop(d,fav,id);
    if ((baseline && (!sinceWorld || d.time <= sinceWorld)) ||
        d.time < t - 86400 || (!fav && !bubbles)) {
      markSeen(id);
      continue;
    }
    if (!fav) {
      if (lastGeneral < 0)
        lastGeneral = j;
      ordinary++;
    }
    ids[j] = id;
  }
  // Prioritize matching items and group long backlogs of ordinary drops.
  for (int pass = 0; pass < 2; pass++)
    for (int j = incoming.count - 1; j >= 0; j--) {
      auto &d = incoming.rows[j];
      if (!ids[j] || wanted(d) != (pass == 0))
        continue;
      bool summary = pass == 1 && catchup && ordinary > 3;
      if (summary && j != lastGeneral) {
        markSeen(ids[j]);
        continue;
      }
      enqueueDrop(d, ids[j], catchup || d.time < t - 600,
                  summary ? ordinary - 1 : 0);
    }
  if (baseline)
    rememberDirty = true;
  canResume = true;
  flushSeen();
}
