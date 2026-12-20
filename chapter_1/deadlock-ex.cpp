#include <iostream>
#include <thread>
#include <mutex>

using namespace std;

class CriticalSection {
    mutex m_critSec;

public:
    void Lock() {
        m_critSec.lock();
    }

    void Unlock() {
        m_critSec.unlock();
    }
};

class CriticalSectionLock {
    CriticalSection* m_pCritSec;

public:
    CriticalSectionLock(CriticalSection& critSec) {
        m_pCritSec = &critSec;
        m_pCritSec->Lock();
    }

    ~CriticalSectionLock() {
        m_pCritSec->Unlock();
    }
};

int a;
CriticalSection a_mutex;

int b;
CriticalSection b_mutex;

int main() {

    thread t1([]() {
        while (1) {
            CriticalSectionLock lock(a_mutex);
            a++;

            CriticalSectionLock lock2(b_mutex);
            b++;

            cout << "t1 done.\n";
        }
    });

    thread t2([]() {
        while (1) {
            CriticalSectionLock lock(b_mutex);
            b++;

            CriticalSectionLock lock2(a_mutex);
            a++;

            cout << "t2 done.\n";
        }
    });

    t1.join();
    t2.join();

    return 0;
}
