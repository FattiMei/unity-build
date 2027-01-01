all: incremental unity
	./incremental
	./unity


incremental: main.cpp
	g++ -o $@ $^


unity: main.cpp
	g++ -o $@ -DUNITY_BUILD $^

