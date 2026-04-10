#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <errno.h>
#include <err.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include "net.h"
#include "jbod.h"

/* the client socket descriptor for the connection to the server */
int cli_sd = -1;

/* attempts to read n bytes from fd; returns true on success and false on
 * failure */
static bool nread(int fd, int len, uint8_t *buf) {
  int read_bytes = 0;
  int bytes_to_read = 0;
  while (read_bytes < len) {
  	bytes_to_read = read(fd, &buf[read_bytes], len - read_bytes);
  	if (bytes_to_read == -1) {
  	    return false;
  	}
  	read_bytes += bytes_to_read;
  }
  return true;
}

/* attempts to write n bytes to fd; returns true on success and false on
 * failure */
static bool nwrite(int fd, int len, uint8_t *buf) {
  int written_bytes = 0;
  int bytes_to_write = 0;
  while (written_bytes < len) {
  	bytes_to_write = write(fd, &buf[written_bytes], len - written_bytes);
  	if (bytes_to_write == -1) {
  	    return false;
  	}
  	written_bytes += bytes_to_write;
  }
  return true;
}

/* attempts to receive a packet from fd; returns true on success and false on
 * failure */
static bool recv_packet(int fd, uint32_t *op, uint16_t *ret, uint8_t *block) {
    uint8_t t_buf[HEADER_LEN];
    if (nread(fd, HEADER_LEN, t_buf) != true) {
    	return false;
    }
    int byte_num = 0;
    uint16_t len;
    uint16_t *packet_len;
    packet_len = &len;

    memcpy(packet_len, t_buf, sizeof(*packet_len));
    len = htons(len);
    
    *op = htonl(*op);
    byte_num += sizeof(*packet_len);
    memcpy(op, t_buf + byte_num, sizeof(*op));
    
    *ret = htons(*ret);
    byte_num += sizeof(*op);
    memcpy(ret, t_buf + byte_num, sizeof(*ret));
    
    bool return_code;
    if (len == HEADER_LEN + JBOD_BLOCK_SIZE) {
    	return_code = nread(fd, JBOD_BLOCK_SIZE, block);
    	if (return_code) {
    	    return true;
    	}
    } else {
    	return false;
    }
    return true;
}

/* attempts to send a packet to sd; returns true on success and false on
 * failure */
static bool send_packet(int sd, uint32_t op, uint8_t *block) {
    uint16_t len = HEADER_LEN;
    if (op >> 26 == JBOD_WRITE_BLOCK) {
    	len = HEADER_LEN + JBOD_BLOCK_SIZE;
    }
    uint8_t buf[len];
    len = htons(len);
    memcpy(buf, &len, 2);
    uint32_t net_op = htonl(op);
    memcpy(buf + 2, &net_op, 4);
    
    if (op >> 26 == JBOD_WRITE_BLOCK) {
    	memcpy(buf + HEADER_LEN, block, JBOD_BLOCK_SIZE);
    	nwrite(sd, HEADER_LEN + JBOD_BLOCK_SIZE, buf);
    	return true;
    }
    nwrite(sd, HEADER_LEN, buf);
    return true;
}

/* attempts to connect to server and set the global cli_sd variable to the
 * socket; returns true if successful and false if not. */
bool jbod_connect(const char *ip, uint16_t port) {

    if (ip == NULL) {
    	ip = JBOD_SERVER;
    }
    
    if (port == 0) {
    	port = JBOD_PORT;
    }

    struct sockaddr_in caddr;
    caddr.sin_family = AF_INET;
    caddr.sin_port = htons(port);
    if ( inet_aton(ip, &caddr.sin_addr) == 0 ) {
    	printf("Error: inet_aton function failed\n");
    	return false;
    }
    cli_sd = socket(AF_INET, SOCK_STREAM, 0);
    if (cli_sd == -1) {
    	printf ("Error on socket creation\n");
    	return false;
    }
    
    if (connect(cli_sd, (const struct sockaddr *)&caddr, sizeof(caddr)) == -1) {
    	printf ("Error on socket connect\n");
    	return false;
    }
    return true;
}

/* disconnects from the server and resets cli_sd */
void jbod_disconnect(void) {
    close(cli_sd);
    cli_sd = -1;
}

/* sends the JBOD operation to the server and receives and processes the
 * response. */
int jbod_client_operation(uint32_t op, uint8_t *block) {
    uint16_t temp;
    send_packet(cli_sd, op, block);
    recv_packet(cli_sd, &op, &temp, block);
    return temp;

}
