#include <stdlib.h>
#include <string.h>

void leaky_function(void) {
    char* buf = malloc(1024);   // intentional leak
    memset(buf, 'A', 1024);
    // no free
}

int main(void) {
    char* a = malloc(256);
    char* b = malloc(512);
    free(a);                    // freed
    leaky_function();           // leaks 1024 bytes
    // b not freed — another leak
    return 0;
}
