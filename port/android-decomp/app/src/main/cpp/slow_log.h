// The "slow:" line of the error log: what every thread of the process did in a stretch of play that fell behind.
//
//   slow: r101, 22.7 new pictures/s for 2.0 s, longest gap 84 ms; per picture 976 draws, GPU 21.4 ms, loading 0 ms,
//       0 programs made, 2 textures decoded; busy (% of one core, core last on): re4-gx-layer 91 (1), GLThread 14
//       88 (0), re4-game 47 (2); clocks 2218 2218 2218 2218 MHz
//
// The other timing lines are averages over 10 or 20 s and do not name the game's thread, so a short fight could not
// be told apart from the minute around it. This one is written only for a window that fell short.
#pragma once

#include <dirent.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace re4slow {

constexpr long long kWindowNs = 2000000000LL;
constexpr double kSlowBelow = 28.5;          // new pictures a second (the game makes 30)
constexpr double kStandingBelow = 3.0;       // fewer: a menu or a still screen draws no new pictures
constexpr long long kHitchNs = 250000000LL;  // one long gap is worth a line in a window otherwise on pace
constexpr long long kRestartNs = 5000000000LL;  // a gap this long is a pause or a loading screen, not play
constexpr int kThreadsShown = 6;

struct ThreadCpu {
  std::string name;
  long long ticks = 0;
  int core = -1;
};

// One /proc/<pid>/task/<tid>/stat line: "tid (name) state ..."; utime and stime are fields 14 and 15, the core last
// run on is field 39. The name may hold spaces and brackets, so it ends at the last ')'.
inline bool ParseStat(const char *line, ThreadCpu &out) {
  const char *open = std::strchr(line, '('), *close = std::strrchr(line, ')');
  if (!open || !close || close < open)
    return false;
  out.name.assign(open + 1, close);
  const char *p = close + 1;
  long long utime = 0, stime = 0;
  for (int field = 3; field <= 39; field++) {
    while (*p == ' ')
      p++;
    if (!*p)
      return false;
    if (field == 14)
      utime = std::atoll(p);
    else if (field == 15)
      stime = std::atoll(p);
    else if (field == 39)
      out.core = std::atoi(p);
    while (*p && *p != ' ')
      p++;
  }
  out.ticks = utime + stime;
  return true;
}

inline std::map<int, ThreadCpu> ReadThreads() {
  std::map<int, ThreadCpu> threads;
  DIR *dir = opendir("/proc/self/task");
  if (!dir)
    return threads;
  while (const dirent *entry = readdir(dir)) {
    const int tid = std::atoi(entry->d_name);
    if (tid <= 0)
      continue;
    char path[64], line[512];
    std::snprintf(path, sizeof(path), "/proc/self/task/%d/stat", tid);
    FILE *file = std::fopen(path, "r");
    if (!file)
      continue;
    ThreadCpu thread;
    if (std::fgets(line, sizeof(line), file) && ParseStat(line, thread))
      threads[tid] = thread;
    std::fclose(file);
  }
  closedir(dir);
  return threads;
}

// The busiest threads between two samples, as "name percent (core)".
inline std::string BusyText(const std::map<int, ThreadCpu> &before, const std::map<int, ThreadCpu> &now,
                            double seconds) {
  const long hz = sysconf(_SC_CLK_TCK);
  std::vector<std::pair<long long, const ThreadCpu *>> used;
  for (const auto &[tid, thread] : now) {
    const auto old = before.find(tid);
    const long long ticks = thread.ticks - (old != before.end() ? old->second.ticks : 0);
    if (ticks > 0)
      used.push_back({ticks, &thread});
  }
  std::sort(used.begin(), used.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
  std::string text;
  for (std::size_t i = 0; i < used.size() && i < static_cast<std::size_t>(kThreadsShown); i++) {
    char item[64];
    std::snprintf(item, sizeof(item), "%s%s %.0f (%d)", i ? ", " : "", used[i].second->name.c_str(),
                  hz > 0 && seconds > 0 ? 100.0 * used[i].first / hz / seconds : 0.0, used[i].second->core);
    text += item;
  }
  return text;
}

// Counts new pictures in windows of kWindowNs.
class Window {
 public:
  // A new picture at `now` (steady clock, ns). True when a window has just ended; then Rate, LongestNs and Seconds
  // describe it and Slow says whether it is worth a line.
  bool Picture(long long now) {
    if (!start || now - last > kRestartNs) {
      start = last = now;
      count = 0;
      longest = 0;
      restarted = true;
      return false;
    }
    longest = std::max(longest, now - last);
    last = now;
    count++;
    if (now - start < kWindowNs)
      return false;
    seconds = (now - start) / 1e9;
    rate = count / seconds;
    longestDone = longest;
    start = now;
    count = 0;
    longest = 0;
    return true;
  }
  // True once after a start over: the caller's earlier sample is stale.
  bool Restarted() {
    const bool was = restarted;
    restarted = false;
    return was;
  }
  bool Slow() const { return rate >= kStandingBelow && (rate < kSlowBelow || longestDone >= kHitchNs); }
  double Rate() const { return rate; }
  double Seconds() const { return seconds; }
  long long LongestNs() const { return longestDone; }

 private:
  long long start = 0, last = 0, longest = 0, longestDone = 0;
  unsigned count = 0;
  double rate = 0, seconds = 0;
  bool restarted = false;
};

}  // namespace re4slow
