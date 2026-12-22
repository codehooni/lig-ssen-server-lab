// g++ -std=c++20 -pthread semaphore-ex.cpp -o semaphore

#include <chrono>
#include <cstdio>
#include <semaphore>
#include <thread>

std::counting_semaphore<2> sema(2);   // 최댓값 2, 초기값 2

void Worker(int id) {
    std::printf("T%d 대기\n", id);
    sema.acquire();                   // Wait: 카운트 -1, 0이면 대기

    std::printf("T%d 진입\n", id);
    std::this_thread::sleep_for(std::chrono::seconds(1));  // 자원 사용
    std::printf("T%d 해제\n", id);

    sema.release();                   // Release: 카운트 +1, 대기 스레드 깨움
}

int main() {
    std::thread t1(Worker, 1);
    std::thread t2(Worker, 2);
    std::thread t3(Worker, 3);

    t1.join();
    t2.join();
    t3.join();
}