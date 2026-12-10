#include <fcntl.h>      // O_CREAT, O_EXCL, O_RDWR for shm_open
#include <sys/mman.h>   // shm_open, shm_unlink, mmap
#include <unistd.h>     // ftruncate, usleep, _exit
#include <semaphore.h>  // sem_t, sem_init, sem_wait, sem_post
#include <cstring>      // strcpy, memset
#include <cstdlib>      // atof, atoi
#include <ctime>        // clock_gettime, localtime
#include <cstdio>       // fprintf
#include <random>       // default_random_engine, normal_distribution
#include <signal.h>     // signal, SIGINT
#include <cctype>       // to use to_upper()
#include <string>      

using namespace std;

struct makhzan_slot {
    char name[11];
    double price;
    int maliana;
};

struct makhzan { 
    int N;
    sem_t mutex, empty, full, count_lock;
    int in, out;
    int usrs;
    makhzan_slot buffer[40];
};

makhzan* shm;
sem_t* lock;           
volatile int stage = 0;//// volatile -> dont psostpone write on it

void stop(int) { 
    if (stage == 1) sem_post(&shm->empty);
    else if (stage == 2) { sem_post(&shm->mutex); sem_post(&shm->empty); }
    else if (stage == 3) { sem_post(&shm->mutex); sem_post(&shm->full); }
    else if (stage == 4) sem_post(&shm->full);
    sem_wait(lock);
    sem_wait(&shm->count_lock);
    shm->usrs = shm->usrs - 1;   // same as shm->producers -= 1;
    sem_post(&shm->count_lock);

    if (shm->usrs == 0) {
        shm_unlink("/shared_memo"); 
        sem_unlink("/shared_lock");
    }
    sem_post(lock);
    _exit(0); 
}

string printTime() {
    time_t now = time(NULL);
    char buf[40];
    strftime(buf, sizeof(buf), "%m/%d/%Y %H:%M:%S", localtime(&now));
    return buf;
}

int main(int parameters_count, char* parameters[]) {
    if (parameters_count != 6) { printf("usage: %s name  mean dev sleep_ms N\n", parameters[0]); return 1; }
    if (!(strcmp(parameters[1], "ALUMINIUM") == 0 || strcmp(parameters[1], "COPPER") == 0 || strcmp(parameters[1], "COTTON") == 0 || strcmp(parameters[1], "CRUDEOIL") == 0 || strcmp(parameters[1], "GOLD") == 0 || strcmp(parameters[1], "LEAD") == 0 || strcmp(parameters[1], "MENTHAOIL") == 0 || strcmp(parameters[1], "NATURALGAS") == 0 || strcmp(parameters[1], "NICKEL") == 0 || strcmp(parameters[1], "SILVER") == 0 || strcmp(parameters[1], "ZINC") == 0))
    {
        printf("Invalid producer name: %s\n", parameters[1]); return 1;
    }
    char* name = parameters[1];
    double mean  = atof(parameters[2]);
    double dev = atof(parameters[3]);
    int sleep_ms = atoi(parameters[4]);
    int N = atoi(parameters[5]);
    if (N < 1 || N > 40){
        printf("N must be from 1 to 40 maximum\n"); return 1; 
    }

    lock = sem_open("/shared_lock", O_CREAT, 0666, 1);    
    sem_wait(lock);
    bool creator = true;
    int fd = shm_open("/shared_memo", O_CREAT | O_EXCL | O_RDWR, 0666); //O_EXCL it say if there is mem already so fail so fd < 0  +  we make this bec many producer we have(creator who initizalize)
    
    if (fd < 0) { // to read/write only on the exist one bec we get here bec O_excl found that there is mem already 
        creator = false;
        fd = shm_open("/shared_memo", O_RDWR, 0666);
   
        int existingN;
        pread(fd, &existingN, sizeof(int), 0);
        if (existingN != N) {
            printf("N does not match the existing shared memory\n"); sem_post(lock);
            return 1;
        }
    }

    ftruncate(fd, sizeof(makhzan));
    shm = (makhzan*) mmap(NULL, sizeof(makhzan), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    if (creator) {
        memset(shm, 0, sizeof(makhzan));
        shm->N = N;
        sem_init(&shm->mutex, 1, 1);
        sem_init(&shm->empty, 1, N);
        sem_init(&shm->full, 1, 0);
        sem_init(&shm->count_lock, 1, 1);
    }
    sem_wait(&shm->count_lock);
    shm->usrs++;
    sem_post(&shm->count_lock);

    sem_post(lock);

    signal(SIGINT, stop);
    signal(SIGTERM, stop);

    random_device rd;
    default_random_engine generator(rd());
    normal_distribution<double> dist(mean , dev);

    /////////////////////critical///////////////////////
    while (true) {
        double price = dist(generator);

        fprintf(stderr, "%s %s: generating a new value %.2f\n", printTime().c_str(), name, price);
        fprintf(stderr, "%s %s: trying to get mutex on shared buffer\n", printTime().c_str(), name);
        sem_wait(&shm->empty);
        stage = 1;
        sem_wait(&shm->mutex);
        stage = 2;
        strcpy(shm->buffer[shm->in].name, name);
        shm->buffer[shm->in].price = price;
        shm->in = (shm->in + 1) % N;
        stage = 3;
        fprintf(stderr, "%s %s: placing %.2f on shared buffer\n", printTime().c_str(), name, price);
        sem_post(&shm->mutex);
        stage = 4;
        sem_post(&shm->full);
        stage = 0;
        fprintf(stderr, "%s %s: sleeping for %d ms\n", printTime().c_str(), name, sleep_ms);

        usleep(sleep_ms * 1000);
    }
    /////////////////////critical///////////////////////

}