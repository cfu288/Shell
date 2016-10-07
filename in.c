#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define BUFFERSIZE 1024

int main(int argc, char *argv[]){
   char buffer[BUFFERSIZE];
   while (fgets(buffer, BUFFERSIZE , stdin))
   printf("Read: %s", buffer);
   return 0;
}
