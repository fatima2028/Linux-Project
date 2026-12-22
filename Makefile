CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

all: toolkit hello_prog

toolkit: main.cpp
	$(CXX) $(CXXFLAGS) -o toolkit main.cpp

hello_prog: hello_prog.cpp
	$(CXX) $(CXXFLAGS) -o hello_prog hello_prog.cpp

clean:
	rm -f toolkit hello_prog
