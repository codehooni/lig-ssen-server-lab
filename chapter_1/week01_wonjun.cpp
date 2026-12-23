#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

using namespace std;

constexpr int THREADS = 4;
constexpr int ITERATIONS = 1'000'000;
constexpr int EXPECTED = THREADS * ITERATIONS;

class CriticalSection {
    mutex m_critSec;

public:
    void Lock() { m_critSec.lock(); }
    void Unlock() { m_critSec.unlock(); }
};

// RAII: 생성자에서 잠그고, 소멸자에서 푼다
class CriticalSectionLock {
    CriticalSection& m_critSec;

public:
    explicit CriticalSectionLock(CriticalSection& critSec) : m_critSec(critSec) {
        m_critSec.Lock();
    }
    ~CriticalSectionLock() { m_critSec.Unlock(); }

    CriticalSectionLock(const CriticalSectionLock&) = delete;
    CriticalSectionLock& operator=(const CriticalSectionLock&) = delete;
};

// work를 THREADS개의 스레드에서 실행하고 걸린 시간(ms)을 돌려준다
template <typename Func>
double run(Func work) {
    atomic<bool> start{false};
    vector<thread> threads;

    for (int t = 0; t < THREADS; ++t) {
        threads.emplace_back([&] {
            while (!start.load()) {}  // 모든 스레드가 동시에 출발하도록 대기
            for (int i = 0; i < ITERATIONS; ++i) work();
        });
    }

    auto begin = chrono::steady_clock::now();
    start.store(true);
    for (auto& th : threads) th.join();
    auto end = chrono::steady_clock::now();

    return chrono::duration<double, milli>(end - begin).count();
}

void print(const char* name, int result, double ms) {
    cout << name << " 결과: " << result << " / " << EXPECTED
         << (result == EXPECTED ? " (정확)" : " (틀림)")
         << ", 시간: " << ms << " ms\n";
}

int main() {
    // 1) 동기화 없음: 경쟁상태 발생
    // volatile은 -O2가 반복문을 "+= 1000000" 한 번으로 합치지 못하게 하는 용도.
    // 스레드 안전성을 주지는 않는다 (이 코드는 일부러 만든 data race).
    volatile int unsafeCounter = 0;
    double unsafeMs = run([&] { unsafeCounter = unsafeCounter + 1; });
    print("[동기화 없음]", unsafeCounter, unsafeMs);

    // 2) std::mutex: 임계 영역을 한 번에 한 스레드만 실행
    int mutexCounter = 0;
    CriticalSection cs;
    double mutexMs = run([&] {
        CriticalSectionLock lock(cs);
        ++mutexCounter;
    });
    print("[std::mutex ]", mutexCounter, mutexMs);

    // 3) std::atomic: 읽기-증가-쓰기를 나눌 수 없는 하나의 연산으로 수행
    atomic<int> atomicCounter{0};
    double atomicMs = run([&] { atomicCounter.fetch_add(1, memory_order_relaxed); });
    print("[std::atomic]", atomicCounter.load(), atomicMs);

    cout << "mutex / atomic 시간 비율: " << mutexMs / atomicMs << "배\n";
    return 0;
}
