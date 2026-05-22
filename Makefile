CXX = mpic++
CXXFLAGS = -O2 -std=c++11
TARGET = program

all: $(TARGET)

$(TARGET): main.cpp
	$(CXX) main.cpp $(CXXFLAGS) -o $(TARGET)

clean:
	rm -f $(TARGET)
