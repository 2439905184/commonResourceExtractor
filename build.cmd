windres version.rc -o version.o
g++ main.cpp plugin.cpp -o main.exe -lkernel32
cd plugin/AVG32
g++ -shared -I../.. -o avg32.dll AVG32.cpp