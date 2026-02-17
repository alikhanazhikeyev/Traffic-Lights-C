// red LED pin 10 (BCM)
// yellow LED pin 11 (BCM)
// green LED pin 13 (BCM)
// button pin 26 (BCM) (optional)

#include <stdio.h>      // standard library for I/O (printf)
#include <stdlib.h>     // standard library (malloc, free, etc.)
#include <stdint.h>     // library for precise integers (uint32_t)
#include <fcntl.h>      // file management (open() function and O_RDWR, O_SYNC flags)

#include <sys/mman.h>   // memory & file showing (mmap which shows physical addresses
                        // of GPIO registers, and rights settings: PROT_READ, 
                        // PROT_WRITE, MAP_SHARED)

#include <unistd.h>     // system calls (close, sleep)

// libraries with prefix sys allow to interact with OS (Linux)
#include <sys/time.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/ioctl.h>

// others
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <ctype.h>
#include <poll.h>
#include <errno.h>
#include <string.h>
#include <time.h>
#include <pthread.h>

/* The base address of the GPIO peripheral for Raspberry Pi 4 */
#define GPIO_BASE       0xFE200000UL    // physical address where registers managing pins start
                                        // hexadecimal FE200000 unsigned long

#define GPIO_LENGTH     (4*1024)        // size of gpio controller

/* GPIO Register Offsets */
// offset from gpio base – pointer to a specific register
#define GPIO_GPFSEL1    1   // Function Select Register 1 (GPIO 10-19)
#define GPIO_GPFSEL2    2 
#define GPIO_GPSET0     7   // GPIO Set Register 0 (GPIO 0-31)
#define GPIO_GPCLR0     10  // GPIO Clear Register 0 (GPIO 0-31)

/* Configuration */
#define LED_GPFSEL  GPIO_GPFSEL1  // Function Select Register 1 (GPIO 10-19)
#define LED_GPSET   GPIO_GPSET0   // Register to turn LED on (GPIO 0-31)
#define LED_GPCLR   GPIO_GPCLR0   // Register to turn LED off

/* Pointer to the mapped GPIO registers */
volatile uint32_t *gpio; 
// uint32_t – unsigned integer 32 – means guaranteed space of 32 bits for RPi (ARM) with 32 bits  

int main(int argc, char *argv[])
{
    int fd = open("/dev/mem", O_RDWR | O_SYNC);
    // fd = file descriptor
    // open from <unistd.h> library
    // /dev/mem represents pphysical memory of device in Linux
    // O_RDWR = read/write
    // O_SYNC = immediate execution

    if (fd < 0) {   // when open() returns value < 0 – fail to open
        printf("can't open /dev/mem\n");
        return 1;
    }

    gpio = (volatile uint32_t *) mmap(NULL, GPIO_LENGTH, PROT_READ | PROT_WRITE,
                                      MAP_SHARED, fd, GPIO_BASE);
    // mmap = memory map
    // 1st argument = where to store memory, NULL means OS choices
    // GPIO_LENGTH = size allocated (previously mentioned)
    // PROT_READ | PROT_WRITE = rights request for protection
    // MAP_SHARED = "public" changes
    // fd shows access to file 
    
    if (gpio == MAP_FAILED) {
        printf("can't mmap\n");
        close(fd);  // to avoid resource leak
        return 1;
    }

    /* Configure GPIO 10, 11, and 13 as output */
    gpio[LED_GPFSEL] = 0b001000001001; // from right to left: pins 10, 11 and 13 were assigned
                                        // value of 1 – literal value

    gpio[LED_GPCLR] = 0b0010110000000000;

    /* Traffic lights */
    while (1) {
        // 0b0000010000000000 - red
        // 0b0000100000000000 - yellow
        // 0b0010000000000000 - green

        // RED ON
        gpio[LED_GPSET] = 0b0000010000000000;
        sleep(3); 

        // YELLOW ON, RED still ON (attention)
        gpio[LED_GPSET] = 0b0000100000000000;
        sleep(2);

        // GREEN ON (go)
        gpio[LED_GPCLR] = 0b0000110000000000; // RED, YELLOW OFF
        gpio[LED_GPSET] = 0b0010000000000000; // GREEN ON
        sleep(3);   // pause

        // YELLOW blinking (attention)
        gpio[LED_GPCLR] = 0b0010000000000000; // GREEN OFF
        for (int i = 0; i < 3; i++) {
            gpio[LED_GPSET] = 0b0000100000000000; // YELLOW ON
            sleep(1);
            gpio[LED_GPCLR] = 0b0000100000000000; // YELLOW OFF
            sleep(1);
        }
    }

    return 0;
}
