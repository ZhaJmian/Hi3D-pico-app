#pragma once
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>
#include "hi3d-Checkpoint.h"
namespace Tabletop {
// The XR thread gives this worker an immutable snapshot. There is at most one writing
// snapshot and one waiting snapshot, so slow storage cannot build up a queue.
class AsyncJournal {
 Journal journal_;
 std::mutex mutex_;
 std::condition_variable cv_;
 std::optional<ResumeData> pending_;
 std::thread worker_;
 bool writing_=false,closing_=false;
 std::atomic<bool> healthy_{true};
 void Run(){
  std::unique_lock<std::mutex> lock(mutex_);
  for(;;){
   cv_.wait(lock,[&]{return pending_||closing_;});
   if(!pending_)break;
   auto data=std::move(*pending_);pending_.reset();writing_=true;lock.unlock();
   try{healthy_.store(journal_.Save(data));}catch(const std::exception&){healthy_.store(false);}
   lock.lock();writing_=false;cv_.notify_all();
  }
 }
public:
 bool Load(const std::string& dir,ResumeData& data){journal_.dir=dir;return journal_.Load(data);}
 void Submit(ResumeData data){
  std::lock_guard<std::mutex> lock(mutex_);
  if(!worker_.joinable())try{worker_=std::thread(&AsyncJournal::Run,this);}catch(const std::exception&){healthy_.store(false);return;}
  pending_=std::move(data);cv_.notify_one();
 }
 bool Healthy()const{return healthy_.load();}
 void Flush(){std::unique_lock<std::mutex> lock(mutex_);cv_.wait(lock,[&]{return !pending_&&!writing_;});}
 ~AsyncJournal(){if(!worker_.joinable())return;{std::lock_guard<std::mutex> lock(mutex_);closing_=true;cv_.notify_all();}worker_.join();}
};
}
