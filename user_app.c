/*
 * user_app.c — Simple test program for /dev/v_sensor
 */
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <string.h>

#define DEVICE_PATH    "/dev/v_sensor"
#define IOCTL_SET_RATE _IOW('s', 1, int) /* must match the driver */

int main(void)
{
	int fd;
	int rate = 500;
	char wbuf[] = "temp=23.5C";
	char rbuf[64] = {0};
	ssize_t n;

	printf("[user_app] Opening %s...\n", DEVICE_PATH);
	fd = open(DEVICE_PATH, O_RDWR);
	if (fd < 0) {
		perror("[user_app] open failed");
		return 1;
	}
	printf("[user_app] Device opened (fd=%d)\n", fd);

	printf("[user_app] Writing: \"%s\"\n", wbuf);
	n = write(fd, wbuf, strlen(wbuf));
	if (n < 0) {
		perror("[user_app] write failed");
		close(fd);
		return 1;
	}
	printf("[user_app] Wrote %zd bytes\n", n);

	lseek(fd, 0, SEEK_SET); /* rewind so read starts at beginning */

	printf("[user_app] Reading back...\n");
	n = read(fd, rbuf, sizeof(rbuf) - 1);
	if (n < 0) {
		perror("[user_app] read failed");
		close(fd);
		return 1;
	}
	rbuf[n] = '\0';
	printf("[user_app] Read %zd bytes: \"%s\"\n", n, rbuf);

	printf("[user_app] Setting sampling rate to %d Hz via ioctl...\n", rate);
	if (ioctl(fd, IOCTL_SET_RATE, &rate) < 0) {
		perror("[user_app] ioctl failed");
		close(fd);
		return 1;
	}
	printf("[user_app] Sampling rate updated to %d Hz\n", rate);

	close(fd);
	printf("[user_app] Device closed. Done.\n");
	return 0;
}
