/**
 * Fence
 *  std::atomic_thread_fence 线程间内存同步，可能生成CPU栅栏指令
 *  std::atomic_signal_fence 同线程的纯编译器屏障，防止编译器重排,通常不生成任何CPU指令，不提供线程间同步
 *
 * atomic_thread_fence:
 *  1. std::atomic_thread_fence() memory_order_acq_rel:
 *    full fence: atomic_thread_fence() 阻止任意两个操作跨越栅栏重排。StoreLoad仍可重排
 *  2. memory_order_acquire: 栅栏之后的读写不能排到栅栏之前；栅栏之前的读不能排到栅栏之后
 *  3. memory_order_release: 栅栏之前的读写不能排到栅栏之后；栅栏之后的写不能排到栅栏之前
 *
 *  栅栏本身不提供跨线程同步，必须配合一对作用于同一原子变量的 store/load 来搭桥
 *  标准提到，使用栅栏做同步:
 *    release fence (A)，acquire fence (B)，同一原子对象M上的原子操作X和Y
 *    A sequence-before X，X修改M
 *    Y sequence-before B，Y读到X修改的值
 *
 *
 *  fence的使用场景:
 *  1. 原子操作不归程序控制，或必须保持relaxed。典型情况是，库函数内部做的是 flag.store(true, relaxed)
 *    并且不能被修改
 *     // 生产端
 *      write_payload()
 *      std::atomic_thread_fence(std::memory_order_release)
 *      lib_publish_reladex()
 *     // 消费端
 *      while (!lib.poll_relaxed()) {};
 *      std::atomic_thread_fence(std::memory_order_acquire);
 *      read_payload()
 * */
#include "tester.h"
#include <atomic>
#include <iostream>
#include <string>
#include <thread>

using namespace std::chrono_literals;

namespace cvtest::tester {
TEST_F(Tester, CWMC_Acquire_Release_Fence) {
  std::atomic<std::string *> ptr;
  int data;
  std::atomic<int> atoData;
  auto producer = [&ptr, &data, &atoData]() {
    std::string *p = new std::string("C++11");
    data = 2011;
    atoData.store(2015, std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_release);
    ptr.store(p, std::memory_order_relaxed);
  };

  auto consumer = [&ptr, &data, &atoData]() {
    std::string *p2;
    while (!(p2 = ptr.load(std::memory_order_relaxed)))
      ;
    std::atomic_thread_fence(std::memory_order_acquire);
    std::cout << "*p2: " << *p2 << "\n";
    std::cout << "data: " << data << "\n";
    std::cout << "atoData: " << atoData.load(std::memory_order_relaxed) << "\n";
  };

  std::thread t1(producer);
  std::thread t2(consumer);
  t1.join();
  t2.join();
  delete ptr;
  std::cout << "\n";
}
} // namespace cvtest::tester
