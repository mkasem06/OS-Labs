CXX = g++

CXXFLAGS = -Wall -g

LDFLAGS = -pthread -lrt

.PHONY: all clean

all: producer consumer

producer: producer.cpp
	$(CXX) $(CXXFLAGS) producer.cpp -o producer $(LDFLAGS)

consumer: consumer.cpp
	$(CXX) $(CXXFLAGS) consumer.cpp -o consumer $(LDFLAGS)

#delete the virtual dir in ram created to share semaphores and shared memory 
clean:
	rm -f producer consumer
	rm -f /dev/shm/sem.mutex /dev/shm/sem.empty /dev/shm/sem.full /dev/shm/buffer