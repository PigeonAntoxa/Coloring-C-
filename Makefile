# Makefile for ColoringCC (seq, OpenMP, PThreads, OpenCilk if available)
# Adjust compiler paths if needed

CXX = g++
CXXFLAGS = -O3 -std=c++17 -Wall

# OpenMP
OMPFLAGS = -fopenmp

# OpenCilk (enable only if your system supports it)
CILKFLAGS = -fopencilk -lcilkrts

# PThreads
PTHREAD_FLAGS = -pthread

TARGET = coloring_cc
SRC = coloring_cc.cpp

# default number of threads (can be overridden on make command line)
THREADS ?= 8

all: seq omp pthread cilk

seq:
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)_seq

omp:
	$(CXX) $(CXXFLAGS) $(OMPFLAGS) $(SRC) -o $(TARGET)_omp

pthread:
	$(CXX) $(CXXFLAGS) $(PTHREAD_FLAGS) $(SRC) -o $(TARGET)_pthread

cilk:
	$(CXX) $(CXXFLAGS) $(CILKFLAGS) $(SRC) -o $(TARGET)_cilk || echo "OpenCilk not available"

# convenience run target: MODE can be seq|omp|pthread|cilk, THREADS and GRAPH can be set
# example: make run MODE=omp THREADS=16 GRAPH=mygraph.mtx
run:
	@if [ -z "$(GRAPH)" ]; then echo "Please provide GRAPH=mygraph.mtx"; exit 1; fi
	@if [ -z "$(MODE)" ]; then echo "Please provide MODE=seq|omp|pthread|cilk"; exit 1; fi
	@if [ "$(MODE)" = "seq" ]; then ./$(TARGET)_seq $(GRAPH); fi
	@if [ "$(MODE)" = "omp" ]; then export OMP_NUM_THREADS=$(THREADS); ./$(TARGET)_omp $(GRAPH) $(THREADS); fi
	@if [ "$(MODE)" = "pthread" ]; then ./$(TARGET)_pthread $(GRAPH) $(THREADS); fi
	@if [ "$(MODE)" = "cilk" ]; then ./$(TARGET)_cilk $(GRAPH) $(THREADS); fi

clean:
	rm -f $(TARGET)_seq $(TARGET)_omp $(TARGET)_pthread $(TARGET)_cilk