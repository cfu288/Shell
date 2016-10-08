#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define BUFFERSIZE 1024

int main(int argc, char *argv[]){
   char buffer[BUFFERSIZE];
   unsigned int retTime = time(0) + 3;   // Get finishing time.
   while (time(0) < retTime);               // Loop until it arrives.
   
   while (fgets(buffer, BUFFERSIZE , stdin))
   printf("Read: %s", buffer);
   return 0;
}
