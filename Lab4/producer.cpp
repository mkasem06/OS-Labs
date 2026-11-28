#include <iostream>
#include <string>
#include <random>
#include <chrono>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <unistd.h>
#include <cstring>
#include <csignal>

struct BufferItem
{
    char commodity[11];
    double price;
};

struct SharedMemory
{
    BufferItem buffer[1000];
    int inIndex, outIndex, bufferSize;
};

void setupSharedMem();
void setupSemaphores(int bufferSize);
double generatePrice(double mean, double stdDeviation);
std::string getTimeStr();
void cleanup(int sig);

sem_t* semMutex;
sem_t* semEmpty;
sem_t* semFull;
SharedMemory* sharedPtr;

int main(int argc, char* argv[])
{
    signal(SIGINT, cleanup);
    if (argc != 6)
    {
        printf("Error! 6 arguments are required (commodity name, price mean, price std dev, sleep length in ms, buffer size)");
        exit(1);
    }
    std::string name = argv[1];
    if (name.length() > 10)
    {
        printf("Error: Wrong name!");
        exit(1);
    }
    double mean = std::stod(argv[2]);
    if (mean < 0)
    {
        printf("Error: mean can't be negative!");
        exit(1);
    }
    double stdDev = std::stod(argv[3]);
    int sleepLen = std::stoi(argv[4]);
    int bufferSize = std::atoi(argv[5]);
    setupSharedMem();
    if(sharedPtr->bufferSize == 0)
    {
        sharedPtr->bufferSize = bufferSize;
    }
    else if (sharedPtr->bufferSize != bufferSize)
    {
        printf("Error: buffer size of consumer and producer are not the same!");
        exit(1);
    }
    setupSemaphores(bufferSize);

    while (true)
    {
        double price = generatePrice(mean, stdDev);
        std::string time = getTimeStr();
        std::cerr << getTimeStr() << " " << name << ": generating a new value " << price << "\n";
        std::cerr << getTimeStr() << " " << name << ": trying to get mutex on shared buffer " << "\n";
        
        sem_wait(semEmpty);
        sem_wait(semMutex);
        sharedPtr->buffer[sharedPtr->inIndex].price = price;
        strncpy(sharedPtr->buffer[sharedPtr->inIndex].commodity, argv[1], 10); // copy name of commodity to the buffer
        sharedPtr->buffer[sharedPtr->inIndex].commodity[10] = '\0';
        std::cerr << getTimeStr() << " " << name << ": placing " << price << " on shared buffer " << "\n";
        sharedPtr->inIndex = (sharedPtr->inIndex + 1) % bufferSize; // this equation is for the circular queue or ring buffer
        sem_post(semFull);
        sem_post(semMutex);

        std::cerr << getTimeStr() << " " << name << ": sleeping for " << sleepLen << " ms" << "\n";

        usleep(sleepLen * 1000); // * 1000 to convert to microseconds
    }
}

void setupSharedMem()
{
    int sharedMemSize = sizeof(SharedMemory);
    int shmFD = shm_open("/buffer", O_CREAT | O_RDWR, 0666); // this si a file disc for shared memory. we open it and give it the name "/buffer", the "/" is to make sure that it is created under /dev/shm/ and to work with all OS. We create with flags creat and read and write permissions
    ftruncate(shmFD, sharedMemSize); // this sets the size of the shared memory in bytes to the shared meory size we have
    sharedPtr = (SharedMemory*)mmap(NULL, sharedMemSize, PROT_READ | PROT_WRITE, MAP_SHARED, shmFD, 0); // mmap maps the shared memory to the virtual address space, we pass null because we don;t care were the os will map, PROT is for protection, the process can read and write from/to the mapped space, MAP_SHARED makes sharedPtr visible to all other processes that map the same object, and the offset is 0 so that it starts from the beg of the shared memory obj
}
void setupSemaphores(int bufferSize)
{
    semMutex = sem_open("/mutex", O_CREAT, 0666, 1); // create the mutex semaphore with inital value 1
    semEmpty = sem_open("/empty", O_CREAT, 0666, bufferSize); // create the empty semaphore with inital value buffersize
    semFull = sem_open("/full", O_CREAT, 0666, 0); // create the full semaphore with inital value 0, so it waits for another process to post
}

double generatePrice(double mean, double stdDeviation)
{
    static std::random_device rd; // asks the os for a hardware-based random number.
    static std::default_random_engine generator(rd()); // creates a random number generator and gives it rd once.
    std::normal_distribution<double> dist(mean, stdDeviation); // this defines the curve of the normal distribution
    return dist(generator); // gets random bits from the generator and transforms them through dist and returns a double price
}

std::string getTimeStr()
{
    struct timespec ts; // declares a timespec struct that has two fields, t_sec and tv_nsec
    clock_gettime(CLOCK_REALTIME, &ts); // checks the os real time and populates ts with the current seconds and ns

    char timeBuf[20]; // alocates a 20 byte char buffer to hold the date and time string 
    strftime(timeBuf, sizeof(timeBuf), "%m/%d/%Y %H:%M:%S", localtime(&ts.tv_sec));  // localtime() converts raw unix seconds into struct tm which is then formatted using strftime()

    char finalTime[30];
    snprintf(finalTime, sizeof(finalTime), "%s", timeBuf);
    return std::string(finalTime);
}

void cleanup(int sig)
{
    munmap(sharedPtr, sizeof(SharedMemory));
    sem_close(semMutex);
    sem_close(semEmpty);
    sem_close(semFull);
    exit(0);
}