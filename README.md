=> g++ -std=c++17 -D_WIN32_WINNT=0x0601 -I"/d/Assigments/Bus Queue/Crow/include" -I"/d/Assigments/Bus Queue/asio/include" app.cpp -o server -lpthread -lws2_32 -lmswsock
=> ./server.exe
