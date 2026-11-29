/**
 * Chapter 3 Multithreading
 * JThread
 *  C++20起加入。它扩充了 st::thread。遵循RAII，在destructor中自动Join
 *  它有一个私有成员 std::stop_source。它的构造函数接收管委会std::stop_token，可以用来检查其是否停止
 *
 * 1. t.get_stop_source(), 返回一个 std::stop_source
 * 2. t.get_stop_token()，返回一个std::stop_token
 * 3. t.request_stop(): 停止线程
 * */
#include "tester.h"
#include <iostream>
#include <stop_token>
#include <thread>

using namespace std::chrono_literals;

namespace cvtest::tester {
TEST_F(Tester, CWMC_Thread_Member_Function) {
  std::thread t1([]() { std::cout << "A thread \n"; });
  std::cout << "Thread id: " << t1.get_id() << "\n";
  std::cout << "Total hardware concurrency: "
            << std::thread::hardware_concurrency() << "\n";
}

TEST_F(Tester, CWMC_JThread) {
  std::jthread thr{[](const std::stop_token &token) {
    int i = 0;
    while (!token.stop_requested()) {
      std::cout << "This is a jthread: " << i << "\n";
      i++;
      std::this_thread::sleep_for(100ms);
    }
  }};
  std::cout << "Main thread\n";
  std::this_thread::sleep_for(1000ms);
  thr.request_stop();
  // thr.get_stop_source().request_stop();
}

TEST_F(Tester, CWMC_Jthread_Multi_Stop) {
  std::stop_source shared_source;
  std::stop_token shared_token = shared_source.get_token();

  auto worker = [](const std::stop_token &token) {
    int i = 0;
    while (!token.stop_requested()) {
      std::cout << "This is a jthread: " << std::this_thread::get_id() << " "
                << i << "\n";
      i++;
      std::this_thread::sleep_for(100ms);
    }
  };

  std::jthread thr1{worker, shared_token};
  std::jthread thr2{worker, shared_token};

  std::cout << "Main thread \n";
  std::this_thread::sleep_for(300ms);
  shared_source.request_stop();
}

} // namespace cvtest::tester
