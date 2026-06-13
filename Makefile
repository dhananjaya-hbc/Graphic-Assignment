SRCS = main.cpp common.cpp \
       scenes/scene_intro.cpp \
       scenes/scene1.cpp \
       scenes/scene2.cpp \
       scenes/scene3.cpp \
       scenes/scene4.cpp \
       scenes/scene5.cpp \
       scenes/scene_outro.cpp

OBJS = $(SRCS:.cpp=.o)

CXX      = g++
CXXFLAGS = -std=c++11 -O2 -Wall -I. -DGL_SILENCE_DEPRECATION
LDFLAGS  = -framework OpenGL -framework GLUT -framework Cocoa
TARGET   = cg-film

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)