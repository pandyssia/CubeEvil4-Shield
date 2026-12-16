// The mipmaps made for game textures (gx_mips.h), on a thread of their own: about 5 ms a texture on the Shield
// Tablet's K1, which the render thread does not have (report of 15.12.2026: 2000 textures, 10.5 s in one session,
// pictures of 10 to 27 ms of it). The texture is drawn with level 0 alone until its levels are here.
// The thread only computes: every GL call stays on the render thread (GxCore::ApplyMips).
#pragma once

#include "gx_mips.h"

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>
#ifdef __ANDROID__
#include <pthread.h>
#endif

namespace re4gx {

struct MipJob {
  std::uint64_t key = 0;     // the texture's
  std::uint32_t serial = 0;  // Texture::mipJob: a texture deleted or made anew since no longer has it
  unsigned width = 0, height = 0, levels = 1, format = 0;
  std::vector<std::uint8_t> level0;               // RGBA; uploaded again with them
  std::vector<std::vector<std::uint8_t>> lower;   // levels 1 and on
  bool cutout = false;
};

// The levels below level 0: each the 2x2 average of the one above (a cut-out by alpha, its coverage kept).
inline void MakeMips(MipJob &job) {
  const std::uint8_t *top = job.level0.data();
  // (the intensity formats I4 and I8 have alpha = intensity: their colour stays the plain average, as the game's own
  // levels of them, only their coverage is kept)
  job.cutout = GxCutout(top, job.width, job.height);
  const bool byAlpha = job.cutout && job.format != 0 && job.format != 1;
  const float coverage = job.cutout ? GxCoverage(top, job.width, job.height) : 0.0f;
  unsigned w = job.width, h = job.height;
  job.lower.clear();
  job.lower.reserve(job.levels > 0 ? job.levels - 1 : 0);
  std::vector<std::uint8_t> below;
  for (unsigned l = 1; l < job.levels; l++) {
    GxMipDown(l == 1 ? job.level0.data() : job.lower.back().data(), w, h, byAlpha, below);
    w = w > 1 ? w / 2 : 1;
    h = h > 1 ? h / 2 : 1;
    if (job.cutout)
      GxKeepCoverage(below.data(), w, h, coverage);
    job.lower.push_back(below);
  }
}

class MipWorker {
 public:
  MipWorker() : thread_([this] { Loop(); }) {}
  ~MipWorker() {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      stop_ = true;
    }
    wake_.notify_one();
    thread_.join();
  }
  MipWorker(const MipWorker &) = delete;
  MipWorker &operator=(const MipWorker &) = delete;

  void Add(MipJob &&job) {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      todo_.push_back(std::move(job));
    }
    wake_.notify_one();
  }
  // The oldest finished job; false: none.
  bool Take(MipJob &out) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (done_.empty())
      return false;
    out = std::move(done_.front());
    done_.pop_front();
    return true;
  }
  // Nothing waiting or finished is wanted any more (all textures dropped).
  void Clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    todo_.clear();
    done_.clear();
  }

 private:
  void Loop() {
#ifdef __ANDROID__
    pthread_setname_np(pthread_self(), "re4-gx-mips");  // in the "slow:" line, profiles and crash reports
#endif
    std::unique_lock<std::mutex> lock(mutex_);
    for (;;) {
      wake_.wait(lock, [this] { return stop_ || !todo_.empty(); });
      if (stop_)
        return;
      MipJob job = std::move(todo_.front());
      todo_.pop_front();
      lock.unlock();
      MakeMips(job);
      lock.lock();
      done_.push_back(std::move(job));
    }
  }

  std::mutex mutex_;
  std::condition_variable wake_;
  std::deque<MipJob> todo_;
  std::deque<MipJob> done_;
  bool stop_ = false;
  std::thread thread_;  // last: it uses all of the above
};

}  // namespace re4gx
