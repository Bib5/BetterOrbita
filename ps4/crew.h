// Four threads for what touches the whole screen: the others sleep until there are rows to do.
#pragma once
#include <pthread.h>
#include <atomic>

struct Crew {
    enum { HANDS = 3, BAND = 60 }; // besides the caller; rows at a time
    pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t start = PTHREAD_COND_INITIALIZER, done = PTHREAD_COND_INITIALIZER;
    void (*job)(void *, int, int) = 0;
    void *arg = 0;
    std::atomic<int> next{0};
    int rows = 0, round = 0, busy = 0, hands = -1; // hands: threads that really started
    void work() {
        for (int y; (y = next.fetch_add(BAND)) < rows;) job(arg, y, y + BAND < rows ? y + BAND : rows);
    }
    static void *hand(void *p) {
        Crew *c = (Crew *)p;
        for (int seen = 0;;) {
            pthread_mutex_lock(&c->lock);
            while (c->round == seen) pthread_cond_wait(&c->start, &c->lock);
            seen = c->round;
            pthread_mutex_unlock(&c->lock);
            c->work();
            pthread_mutex_lock(&c->lock);
            if (--c->busy == 0) pthread_cond_signal(&c->done);
            pthread_mutex_unlock(&c->lock);
        }
        return 0;
    }
    void run(int n, void (*f)(void *, int, int), void *a) {
        if (hands < 0) {
            hands = 0;
            for (int i = 0; i < HANDS; i++) {
                pthread_t t;
                if (pthread_create(&t, 0, hand, this) == 0) pthread_detach(t), hands++;
            }
        }
        pthread_mutex_lock(&lock);
        job = f, arg = a, rows = n, next = 0, busy = hands, round++;
        pthread_cond_broadcast(&start);
        pthread_mutex_unlock(&lock);
        work();
        pthread_mutex_lock(&lock);
        while (busy) pthread_cond_wait(&done, &lock);
        pthread_mutex_unlock(&lock);
    }
};
static Crew crew;
// calls f(first row, row after the last) until all n rows are done
template <class F> static void eachRows(int n, const F &f) {
    crew.run(n, [](void *a, int y0, int y1) { (*(const F *)a)(y0, y1); }, (void *)&f);
}
