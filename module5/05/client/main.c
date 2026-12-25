#define _POSIX_C_SOURCE 202405L

#include "client_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(const int argc, const char **argv) {
  char message[NL_EXCHANGE_MAX_PAYLOAD];

  if (!client_message_build(argc, argv, message, sizeof(message))) {
    fprintf(stderr, "Message is too long (max %d bytes)\n",
            NL_EXCHANGE_MAX_PAYLOAD - 1);
    return EXIT_FAILURE;
  }

  uint32_t local_port_id = 0;
  const int socket_fd = client_socket_open(&local_port_id);

  if (socket_fd < 0) {
    perror("socket");
    return EXIT_FAILURE;
  }

  printf("Sending to kernel (portid %u): %s\n", local_port_id, message);

  int exit_code = EXIT_FAILURE;

  if (!client_send_request(socket_fd, local_port_id, message)) {
    perror("sendto");
    goto cleanup;
  }

  char reply[NL_EXCHANGE_MAX_PAYLOAD];
  const ssize_t reply_length =
      client_receive_reply(socket_fd, reply, sizeof(reply) - 1);

  if (reply_length < 0) {
    perror("recvfrom");
    goto cleanup;
  }

  printf("Received from kernel: %.*s\n", (int)reply_length, reply);
  exit_code = EXIT_SUCCESS;

cleanup:
  close(socket_fd);
  return exit_code;
}
