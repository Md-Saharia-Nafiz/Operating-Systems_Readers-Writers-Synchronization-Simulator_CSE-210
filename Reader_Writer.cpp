/*
 * Reader_Writer.cpp  --  The Readers-Writers Problem
 * CSE 210: Operating Systems project (C++20)
 *
 * Several READER threads and several WRITER threads share one piece of data.
 *   - Many readers may read at the same time.
 *   - A writer needs EXCLUSIVE access: no other writer, and no reader.
 *
 * Synchronization used:
 *   read_count : how many readers are inside                 (shared integer)
 *   rc_mutex   : std::mutex that protects read_count          (mutual exclusion)
 *   rw_sem     : std::binary_semaphore, 1 = data is free.
 *                Held by ONE writer, or by the GROUP of readers
 *                (the first reader takes it, the last reader gives it back).
 *
 * Policies (choose with -p):
 *   reader : First readers-writers problem (READERS PREFERENCE)  [default]
 *            A new reader never waits while other readers are reading.
 *            Writers can STARVE when readers keep arriving.
 *   writer : Second readers-writers problem (WRITERS PREFERENCE)
 *            Once a writer is waiting, new readers are blocked (read_try).
 *            Readers can starve when writers keep arriving.
 *   fair   : Third readers-writers problem (FAIR / NO STARVATION)
 *            Everyone passes one "service_queue" turnstile in arrival
 *            order, so neither side can starve.
 *   none   : NO synchronization. Only to show the race condition.
 *
 * Build:  make            Run:  ./rw -h
 */
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <random>
#include <semaphore>
#include <sstream>
#include <string>
#include <thread>
#include <unistd.h>   // getopt, isatty
#include <vector>

using namespace std;
using Clock = chrono::steady_clock;

// Timing of the simulation, in milliseconds
constexpr int READ_MIN = 300,   READ_MAX = 700;
constexpr int RTHINK_MIN = 100, RTHINK_MAX = 400;
constexpr int WRITE_MIN = 200,  WRITE_MAX = 400;
constexpr int WTHINK_MIN = 300, WTHINK_MAX = 800;

enum class Policy { Reader, Writer, Fair, None };
enum class State  { Idle, Waiting, Active };

// ================= 1. The shared resource =================
// A writer sets value and copy to the same number, in two steps.
// A reader that sees value != copy has read a half-written record.
struct SharedData { volatile int value = 0; volatile int copy = 0; };
SharedData db;

// ================= 2. Synchronization objects =================
int             read_count = 0;          // readers inside (or entering)
mutex           rc_mutex;                // protects read_count
binary_semaphore rw_sem{1};              // writer exclusivity (1 = free)

int             write_count = 0;         // writer-preference only
mutex           wc_mutex;                // protects write_count
binary_semaphore read_try{1};            // writer-preference only

binary_semaphore service_queue{1};       // fair policy only

// ================= 3. Configuration =================
Policy   policy      = Policy::Reader;
int      n_readers   = 5;
int      n_writers   = 2;
int      run_seconds = 10;
unsigned base_seed   = 0;
bool     quiet       = false;            // hide "wants to ..." lines
bool     use_color   = true;
atomic<bool> running{true};              // false = time is over

// ================= 4. Monitoring (only for checking / printing) =================
atomic<int> readers_in_cs{0}, writers_in_cs{0};
atomic<int> violations{0}, dirty_reads{0}, max_concurrent_readers{0}, total_writes{0};

mutex         status_mutex;              // one line printed at a time
vector<State> rstate, wstate;
Clock::time_point t_start;

struct Stats {
    int    id = 0;            // 1-based
    mt19937 rng;              // each thread has its own random generator
    long   ops = 0;           // reads or writes completed
    double total_wait = 0;    // seconds spent waiting to enter
    double max_wait = 0;
    bool   gave_up = false;   // was still waiting when time ran out
};

// ---------------- small helpers ----------------
double now() { return chrono::duration<double>(Clock::now() - t_start).count(); }
void   msleep(int ms) { this_thread::sleep_for(chrono::milliseconds(ms)); }
int    rand_between(mt19937 &g, int lo, int hi) { return uniform_int_distribution<int>(lo, hi)(g); }

void atomic_max(atomic<int> &m, int v)
{
    int old = m.load();
    while (v > old && !m.compare_exchange_weak(old, v)) {}
}

const char *col(const char *code) { return use_color ? code : ""; }
#define RESET  col("\033[0m")
#define GREEN  col("\033[32m")
#define RED    col("\033[31m")
#define YELLOW col("\033[33m")
#define BOLD   col("\033[1m")
#define DIM    col("\033[2m")

const char *policy_name(Policy p)
{
    switch (p) {
    case Policy::Reader: return "READERS-PREFERENCE (first readers-writers problem)";
    case Policy::Writer: return "WRITERS-PREFERENCE (second readers-writers problem)";
    case Policy::Fair:   return "FAIR / FIFO (third readers-writers problem, no starvation)";
    default:             return "NO SYNCHRONIZATION (unsafe, race-condition demo)";
    }
}

/*
 * Print one event and a snapshot of the whole system:
 *   [time] who  what | Reading(n): ... | Writing: ... | Waiting: ...
 * status_mutex keeps lines from mixing and makes the snapshot consistent.
 */
void log_event(char kind, int id, State new_state, const string &msg)
{
    lock_guard<mutex> lock(status_mutex);
    (kind == 'R' ? rstate : wstate)[id - 1] = new_state;
    if (quiet && new_state == State::Waiting) return;

    ostringstream out;
    int nread = count(rstate.begin(), rstate.end(), State::Active);
    out << DIM << "[" << fixed << setprecision(2) << setw(6) << now() << "s]" << RESET << " "
        << (kind == 'R' ? GREEN : RED) << kind << left << setw(2) << id << RESET << " "
        << setw(34) << msg << right << DIM << " |" << RESET << " Reading(" << nread << "):";

    bool any = false;
    for (int i = 0; i < n_readers; i++)
        if (rstate[i] == State::Active) { out << " R" << i + 1; any = true; }
    if (!any) out << " -";

    out << DIM << " |" << RESET << " Writing:";
    any = false;
    for (int i = 0; i < n_writers; i++)
        if (wstate[i] == State::Active) { out << " " << RED << "W" << i + 1 << RESET; any = true; }
    if (!any) out << " -";

    out << DIM << " |" << RESET << " Waiting:";
    any = false;
    for (int i = 0; i < n_readers; i++)
        if (rstate[i] == State::Waiting) { out << " R" << i + 1; any = true; }
    for (int i = 0; i < n_writers; i++)
        if (wstate[i] == State::Waiting) { out << " " << YELLOW << "W" << i + 1 << RESET; any = true; }
    if (!any) out << " -";

    cout << out.str() << endl;
}

string fmt(const char *f, double a) { char b[96]; snprintf(b, sizeof b, f, a); return b; }
string fmt(const char *f, int a, double b2) { char b[96]; snprintf(b, sizeof b, f, a, b2); return b; }

// ================= 5. Entry / exit protocols =================

// Used by every safe policy: the first reader locks writers out.
void first_reader_lock()
{
    lock_guard<mutex> lock(rc_mutex);   // critical section for read_count
    read_count++;
    if (read_count == 1)                // I am the first reader ...
        rw_sem.acquire();               // ... so take the resource for all readers
}                                       // rc_mutex is unlocked here automatically

// The last reader to leave lets writers in again.
void last_reader_unlock()
{
    lock_guard<mutex> lock(rc_mutex);
    read_count--;
    if (read_count == 0)                // I am the last reader ...
        rw_sem.release();               // ... so release the resource
}

void reader_enter()
{
    switch (policy) {
    case Policy::Reader:
        first_reader_lock();
        break;
    case Policy::Writer:
        read_try.acquire();             // closed while any writer is waiting
        first_reader_lock();
        read_try.release();
        break;
    case Policy::Fair:
        service_queue.acquire();        // stand in the single FIFO queue
        first_reader_lock();
        service_queue.release();        // let the next one in the queue go
        break;
    case Policy::None:
        read_count++;                   // unprotected: race condition!
        break;
    }
}

void reader_exit()
{
    if (policy == Policy::None) { read_count--; return; }
    last_reader_unlock();
}

void writer_enter()
{
    switch (policy) {
    case Policy::Reader:
        rw_sem.acquire();               // wait until no reader and no writer
        break;
    case Policy::Writer: {
        {
            lock_guard<mutex> lock(wc_mutex);
            write_count++;
            if (write_count == 1)       // first waiting writer ...
                read_try.acquire();     // ... blocks all NEW readers
        }
        rw_sem.acquire();
        break;
    }
    case Policy::Fair:
        service_queue.acquire();        // wait for my turn in the queue
        rw_sem.acquire();               // wait for current readers to finish
        service_queue.release();
        break;
    case Policy::None:
        break;                          // no protection at all
    }
}

void writer_exit()
{
    switch (policy) {
    case Policy::Reader:
    case Policy::Fair:
        rw_sem.release();
        break;
    case Policy::Writer: {
        rw_sem.release();
        lock_guard<mutex> lock(wc_mutex);
        write_count--;
        if (write_count == 0)           // last writer leaves ...
            read_try.release();         // ... readers may enter again
        break;
    }
    case Policy::None:
        break;
    }
}

// ================= 6. Thread functions =================
void record_wait(Stats &s, double w)
{
    s.total_wait += w;
    s.max_wait = max(s.max_wait, w);
}

void reader(Stats &s)
{
    while (running) {
        msleep(rand_between(s.rng, RTHINK_MIN, RTHINK_MAX));      // do other work
        if (!running) break;

        log_event('R', s.id, State::Waiting, "wants to read");
        double t0 = now();
        reader_enter();                                           // ENTRY section
        double waited = now() - t0;
        record_wait(s, waited);

        if (!running) {                       // time ran out while waiting
            s.gave_up = true;
            log_event('R', s.id, State::Idle, fmt("time over, leaves (waited %.2fs)", waited));
            reader_exit();
            break;
        }

        // ---------- CRITICAL SECTION (reading) ----------
        int inside = ++readers_in_cs;
        atomic_max(max_concurrent_readers, inside);
        if (writers_in_cs > 0) violations++;

        int v = db.value;
        log_event('R', s.id, State::Active, fmt("START reading value=%d (waited %.2fs)", v, waited));
        msleep(rand_between(s.rng, READ_MIN, READ_MAX));          // reading takes time
        int c = db.copy;
        if (v != c) dirty_reads++;
        s.ops++;
        log_event('R', s.id, State::Idle, "END   reading");

        --readers_in_cs;
        // ---------- end of critical section ----------
        reader_exit();                                            // EXIT section
    }
}

void writer(Stats &s)
{
    while (running) {
        msleep(rand_between(s.rng, WTHINK_MIN, WTHINK_MAX));      // prepare new data
        if (!running) break;

        log_event('W', s.id, State::Waiting, "wants to write");
        double t0 = now();
        writer_enter();                                           // ENTRY section
        double waited = now() - t0;
        record_wait(s, waited);

        if (!running) {
            s.gave_up = true;
            log_event('W', s.id, State::Idle, fmt("time over, leaves (waited %.2fs)", waited));
            writer_exit();
            break;
        }

        // ---------- CRITICAL SECTION (writing) ----------
        int w = ++writers_in_cs;
        if (w > 1 || readers_in_cs > 0) violations++;

        int ms = rand_between(s.rng, WRITE_MIN, WRITE_MAX);
        int newv = db.value + 1;                  // read-modify-write in steps
        log_event('W', s.id, State::Active, fmt("START writing value -> %d (waited %.2fs)", newv, waited));
        msleep(ms / 2);
        db.value = newv;                          // half of the record updated ...
        msleep(ms - ms / 2);
        db.copy = newv;                           // ... and now the other half
        total_writes++;
        s.ops++;
        log_event('W', s.id, State::Idle, "END   writing");

        --writers_in_cs;
        // ---------- end of critical section ----------
        writer_exit();                                            // EXIT section
    }
}

// ================= 7. main =================
void usage(const char *prog)
{
    printf("Usage: %s [-p reader|writer|fair|none] [-r readers] [-w writers]\n"
           "          [-t seconds] [-s seed] [-q] [-n]\n"
           "  -p  policy (default: reader)\n"
           "        reader = readers-preference (writers may starve)\n"
           "        writer = writers-preference (readers may starve)\n"
           "        fair   = FIFO order, no starvation\n"
           "        none   = no synchronization (shows the race condition)\n"
           "  -r  number of reader threads, 1..20 (default 5)\n"
           "  -w  number of writer threads, 1..10 (default 2)\n"
           "  -t  run time in seconds (default 10)\n"
           "  -s  random seed, for repeatable runs (default: time)\n"
           "  -q  quiet: do not print the \"wants to ...\" lines\n"
           "  -n  no colors\n", prog);
}

void print_stats(const char *title, char kind, const vector<Stats> &st)
{
    printf("%s%s%s\n", BOLD, title, RESET);
    printf("  %-6s %8s %12s %12s  %s\n", "Thread", "Done", "Avg wait", "Max wait", "Note");
    for (const Stats &s : st) {
        long attempts = s.ops + (s.gave_up ? 1 : 0);
        double avg = attempts ? s.total_wait / attempts : 0.0;
        bool starved = s.ops == 0 || s.max_wait > run_seconds * 0.5;
        printf("  %c%-5d %8ld %11.2fs %11.2fs  %s%s%s\n", kind, s.id, s.ops, avg, s.max_wait,
               starved ? YELLOW : "", starved ? "<-- STARVATION (waited very long)" : "ok", RESET);
    }
}

int main(int argc, char *argv[])
{
    base_seed = (unsigned)time(nullptr);
    use_color = isatty(STDOUT_FILENO);

    int opt;
    while ((opt = getopt(argc, argv, "p:r:w:t:s:qnh")) != -1) {
        switch (opt) {
        case 'p':
            if      (!strcmp(optarg, "reader")) policy = Policy::Reader;
            else if (!strcmp(optarg, "writer")) policy = Policy::Writer;
            else if (!strcmp(optarg, "fair"))   policy = Policy::Fair;
            else if (!strcmp(optarg, "none"))   policy = Policy::None;
            else { usage(argv[0]); return 1; }
            break;
        case 'r': n_readers   = atoi(optarg); break;
        case 'w': n_writers   = atoi(optarg); break;
        case 't': run_seconds = atoi(optarg); break;
        case 's': base_seed   = (unsigned)strtoul(optarg, nullptr, 10); break;
        case 'q': quiet = true; break;
        case 'n': use_color = false; break;
        default:  usage(argv[0]); return opt == 'h' ? 0 : 1;
        }
    }
    if (n_readers < 1 || n_readers > 20 || n_writers < 1 || n_writers > 10 || run_seconds < 1) {
        usage(argv[0]);
        return 1;
    }
    rstate.assign(n_readers, State::Idle);
    wstate.assign(n_writers, State::Idle);

    printf("%s=================== READERS-WRITERS PROBLEM ===================%s\n", BOLD, RESET);
    printf("Policy  : %s%s%s\n", BOLD, policy_name(policy), RESET);
    printf("Threads : %d readers, %d writers   Run time: %d s   Seed: %u\n",
           n_readers, n_writers, run_seconds, base_seed);
    printf("Rules   : many readers together | one writer alone | no reading while writing\n");
    printf("===============================================================\n");
    fflush(stdout);

    t_start = Clock::now();

    vector<Stats> rs(n_readers), ws(n_writers);
    vector<thread> threads;
    for (int i = 0; i < n_readers; i++) {
        rs[i].id = i + 1;
        rs[i].rng.seed(base_seed + 101u * (i + 1));
        threads.emplace_back(reader, ref(rs[i]));     // create reader thread
    }
    for (int i = 0; i < n_writers; i++) {
        ws[i].id = i + 1;
        ws[i].rng.seed(base_seed + 977u * (i + 1));
        threads.emplace_back(writer, ref(ws[i]));     // create writer thread
    }

    this_thread::sleep_for(chrono::seconds(run_seconds));
    running = false;
    {
        lock_guard<mutex> lock(status_mutex);
        cout << BOLD << "--------------- time over, waiting for threads to finish ---------------"
             << RESET << endl;
    }
    for (thread &t : threads) t.join();               // wait for every thread

    // ---------------- summary ----------------
    printf("\n%s========================== SUMMARY ==========================%s\n", BOLD, RESET);
    printf("Policy: %s\n\n", policy_name(policy));
    print_stats("Readers", 'R', rs);
    print_stats("Writers", 'W', ws);

    bool ok_value = db.value == total_writes && db.value == db.copy;
    printf("\n%sCorrectness checks%s\n", BOLD, RESET);
    printf("  Max readers reading at the same time : %d %s\n", max_concurrent_readers.load(),
           max_concurrent_readers > 1 ? "(concurrent reading works)" : "");
    printf("  Mutual-exclusion violations          : %d\n", violations.load());
    printf("  Dirty (half-written) reads           : %d\n", dirty_reads.load());
    printf("  Final value / total writes           : %d / %d  %s\n", (int)db.value,
           total_writes.load(), ok_value ? "(no lost update)" : "(LOST UPDATES!)");

    if (violations == 0 && dirty_reads == 0 && ok_value)
        printf("  %sRESULT: shared data stayed consistent.%s\n", GREEN, RESET);
    else
        printf("  %sRESULT: RACE CONDITION! shared data was corrupted.%s\n", RED, RESET);
    return 0;
}

