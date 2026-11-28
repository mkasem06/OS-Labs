#include <iostream>
#include <string>
#include <random>
#include <chrono>
#include <fcntl.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <unistd.h>
#include <map>
#include <csignal>

struct BufferItem
{
    char commodity[11];
    double price;
};

struct SharedMemory
{
    BufferItem buffer[1000];
    int inIndex, outIndex;
    int bufferSize;
};

struct CommodityData
{
    double currentPrice = 0.00;
    double prevPrice = 0.00;
    double currentAvg = 0.00;
    double prevAvg = 0.00;
    std::vector<double> history; // vector to hold the prev 5 hisotry to calculate the avg
};

void setupSharedMem();
void setupSemaphores(int bufferSize);
void drawDashboard(std::map<std::string, CommodityData> dashboardData);
void cleanup(int sig);

SharedMemory* sharedPtr;
sem_t* semMutex;
sem_t* semFull;
sem_t* semEmpty;
std::map<std::string, CommodityData> dashboardData;
int bufferSize;
std::string names[11] = {
        "ALUMINIUM", "COPPER", "COTTON", "CRUDEOIL", "GOLD", "LEAD", "MENTHAOIL", "NATURALGAS", "NICKEL", "SILVER", "ZINC"
    };

int main(int argc, char* argv[])
{
    signal(SIGINT, cleanup);
    if(argc == 2)
    {
        bufferSize = std::atoi(argv[1]);
        if (bufferSize <= 0 || bufferSize > 1000)
        {
            printf("Invalid buffersize value!\n");
            exit(1);
        }
        
    }
    else
    {
        printf("Error! 1 argument is required (buffer size)");
        exit(1);
    }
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
    
    for (size_t i = 0; i < 11; i++)
    {
        dashboardData[names[i]] = CommodityData(); // create for each commodity name, commodityData
    }
    drawDashboard(dashboardData);
    while (true)
    {
        sem_wait(semFull);
        sem_wait(semMutex);
        std::string currName = sharedPtr->buffer[sharedPtr->outIndex].commodity;
        double currPrice = sharedPtr->buffer[sharedPtr->outIndex].price;
        sharedPtr->outIndex = (sharedPtr->outIndex + 1) % bufferSize; // same as in producer, equation for circular queue
        sem_post(semMutex);
        sem_post(semEmpty);

        CommodityData& currComodity = dashboardData[currName];
        currComodity.prevPrice = currComodity.currentPrice; 
        currComodity.currentPrice = currPrice;
        currComodity.history.insert(currComodity.history.begin(), currPrice); // place the price in the first position in the vector so i can use pop to remove the old prices
        if (currComodity.history.size() > 5)
        {
            currComodity.history.pop_back();
        }
        currComodity.prevAvg = currComodity.currentAvg;
        double currAvg, sum = 0;
        for (size_t i = 0; i < currComodity.history.size(); i++)
        {
            sum = sum + currComodity.history[i];
        }
        currAvg = sum / currComodity.history.size();
        currComodity.currentAvg = currAvg;
        drawDashboard(dashboardData);
    }
}

void setupSharedMem()
{
    int sharedMemSize = sizeof(SharedMemory);
    int shmFD = shm_open("/buffer", O_CREAT | O_RDWR, 0666);
    if(shmFD == -1)
    {
        perror("Failed to find memory!");
        exit(1);
    }
    ftruncate(shmFD, sharedMemSize);
    sharedPtr = (SharedMemory*)mmap(NULL, sharedMemSize, PROT_READ | PROT_WRITE, MAP_SHARED, shmFD, 0);
}

void setupSemaphores(int bufferSize)
{
    semMutex = sem_open("/mutex", O_CREAT, 0666, 1);
    semEmpty = sem_open("/empty", O_CREAT, 0666, bufferSize);
    semFull = sem_open("/full", O_CREAT, 0666, 0);
}

void drawDashboard(std::map<std::string, CommodityData> dashboardData)
{
    printf("\e[1;1H\e[2J");
    printf("+---------------------------------------+\n");
    printf("| Currency      |   Price   | AvgPrice  |\n");
    printf("+---------------------------------------+\n");

    for (size_t i = 0; i < 11; i++)
    {
        std::string name = names[i];
        CommodityData data = dashboardData[name];
        std::string color = "\033[0m";
        std::string arrow = " ";

        if(data.currentPrice > data.prevPrice)
        {
            color = "\033[32m";
            arrow = "↑";
        }
        else if (data.currentPrice < data.prevPrice)
        {
            color = "\033[31m";
            arrow = "↓";
        }
        printf("| %-13s | %s%7.2lf%s | %s%7.2lf %s%s |\n", name.c_str(), color.c_str(), data.currentPrice, "\033[0m", color.c_str(), data.currentAvg, arrow.c_str(), "\033[0m");
    }
}

void cleanup(int sig)
{
    munmap(sharedPtr, sizeof(SharedMemory));
    sem_close(semMutex);
    sem_close(semEmpty);
    sem_close(semFull);
    shm_unlink("/buffer");
    sem_unlink("/mutex");
    sem_unlink("/empty");
    sem_unlink("/full");
    exit(0);
}