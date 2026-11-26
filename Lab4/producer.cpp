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

struct BufferItem
{
    char commodity[11];
    double price;
};

struct SharedMemory
{
    BufferItem buffer[1000];
    int inIndex, outIndex;
};

void setupSharedMem();
void setupSemaphores(int bufferSize);
double generatePrice(double mean, double stdDeviation);
std::string getTimeStr();

sem_t* semMutex;
sem_t* semEmpty;
sem_t* semFull;
SharedMemory* sharedPtr;

int main(int argc, char* argv[])
{
    if (argc != 6)
    {
        printf("Error! 6 arguments are required (commodity name, price mean, price std dev, sleep length in ms, buffer size)");
        exit(1);
    }
    std::string name = argv[1];
    double mean = std::stod(argv[2]);
    double stdDev = std::stod(argv[3]);
    int sleepLen = std::stoi(argv[4]);
    int bufferSize = std::stoi(argv[5]);
    setupSharedMem();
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
        strncpy(sharedPtr->buffer[sharedPtr->inIndex].commodity, argv[1], 10);
        sharedPtr->buffer[sharedPtr->inIndex].commodity[10] = '\0';
        std::cerr << getTimeStr() << " " << name << ": placing " << price << " on shared buffer " << "\n";
        sharedPtr->inIndex = (sharedPtr->inIndex + 1) % bufferSize;
        sem_post(semFull);
        sem_post(semMutex);

        std::cerr << getTimeStr() << " " << name << ": sleeping for " << sleepLen << "ms" << "\n";

        usleep(sleepLen * 1000); // * 1000 to convert to microseconds
    }
}

void setupSharedMem()
{
    int sharedMemSize = sizeof(SharedMemory);
    int shmFD = shm_open("/buffer", O_CREAT | O_RDWR, 0666);
    ftruncate(shmFD, sharedMemSize);
    sharedPtr = (SharedMemory*)mmap(NULL, sharedMemSize, PROT_READ | PROT_WRITE, MAP_SHARED, shmFD, 0);
}
void setupSemaphores(int bufferSize)
{
    semMutex = sem_open("/mutex", O_CREAT, 0666, 1);
    semEmpty = sem_open("/empty", O_CREAT, 0666, bufferSize);
    semFull = sem_open("/full", O_CREAT, 0666, 0);
}

double generatePrice(double mean, double stdDeviation)
{
    static std::random_device rd;
    static std::default_random_engine generator(rd());
    std::normal_distribution<double> dist(mean, stdDeviation);
    return dist(generator);
}

std::string getTimeStr()
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);

    char timeBuf[20];
    strftime(timeBuf, sizeof(timeBuf), "%m/%d/%Y %H:%M:%S", localtime(&ts.tv_sec));

    char finalTime[30];
    snprintf(finalTime, sizeof(finalTime), "[%s.%03ld]", timeBuf, ts.tv_nsec / 1000000);
    return std::string(finalTime);
}