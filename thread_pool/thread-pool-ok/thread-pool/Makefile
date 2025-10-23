
all:thread-pool.so
	g++ thread-pool-test.cpp -o thread-pool-test -L . -lthread-pool

thread-pool.so:
	gcc -fpic -shared thread-pool.c linkqueue.c -o libthread-pool.so -lpthread
