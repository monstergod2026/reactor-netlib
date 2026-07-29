reactor_server:Main.cc Channel.cc
	g++ -o $@ $^ -std=c++17 -Wall -Wextra -pedantic
.PHONY:clean
clean:
	rm -f reactor_server