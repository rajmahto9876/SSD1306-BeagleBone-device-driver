#include <stdio.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>

/* IOCTL */
#define SSD1306_IOCTL_MAGIC     'm'
#define SSD1306_GET_ACCEL_X     _IOR(SSD1306_FILE_NAME, 1, int)

#define SSD1306_FILE_NAME       "/dev/ssd1306_device"

int main()
{
    int fd;
    int accel_x;

    struct pollfd pfd;

    fd = open(MPU_FILE_NAME, O_RDONLY);
    
    /*
         ioctl(fd, MPU_GET_ACCEL_X);
    */

    pfd.fd = fd;
    pfd.events = POLLIN;

    while (1)
    {
        poll(&pfd, 1, -1);
        if (pfd.revents & POLLIN)
        {
            read(fd, &accel_x, sizeof(accel_x));
            printf("Accel X = %d\n", accel_x);
        }
    }

    close(fd);
    return 0;
}