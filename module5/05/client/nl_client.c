#define _POSIX_C_SOURCE 202405L

#include <nl_protocol.h>

#include <linux/netlink.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define DEFAULT_USER_MESSAGE "Hello from userspace"

static int build_user_message(int argc, char **argv, char *buffer,
                              size_t buffer_size) {
  size_t used = 0;

  if (argc <= 1) {
    int length = snprintf(buffer, buffer_size, "%s", DEFAULT_USER_MESSAGE);

    if (length < 0 || (size_t)length >= buffer_size) {
      return -1;
    }
    return 0;
  }

  buffer[0] = '\0';
  for (int index = 1; index < argc; ++index) {
    int written = snprintf(buffer + used, buffer_size - used, "%s%s",
                           index > 1 ? " " : "", argv[index]);

    if (written < 0 || (size_t)written >= buffer_size - used) {
      return -1;
    }
    used += (size_t)written;
  }

  return 0;
}

int main(int argc, char **argv) {
  char user_message[NL_EXCHANGE_MAX_PAYLOAD];
  char send_buffer[NLMSG_SPACE(NL_EXCHANGE_MAX_PAYLOAD)];
  char receive_buffer[NLMSG_SPACE(NL_EXCHANGE_MAX_PAYLOAD)];
  struct sockaddr_nl local_address;
  struct sockaddr_nl kernel_address;
  struct nlmsghdr *request_header;
  struct nlmsghdr *reply_header;
  socklen_t address_length;
  uint32_t local_port_id;
  size_t payload_size;
  ssize_t sent_bytes;
  ssize_t received_bytes;
  int socket_fd;

  if (build_user_message(argc, argv, user_message, sizeof(user_message)) != 0) {
    fprintf(stderr, "Message is too long (max %d bytes)\n",
            NL_EXCHANGE_MAX_PAYLOAD - 1);
    return EXIT_FAILURE;
  }

  socket_fd = socket(AF_NETLINK, SOCK_RAW, NL_EXCHANGE_PROTOCOL);
  if (socket_fd < 0) {
    perror("socket");
    return EXIT_FAILURE;
  }

  memset(&local_address, 0, sizeof(local_address));
  local_address.nl_family = AF_NETLINK;
  local_address.nl_pid = 0;

  if (bind(socket_fd, (struct sockaddr *)&local_address,
           sizeof(local_address)) < 0) {
    perror("bind");
    close(socket_fd);
    return EXIT_FAILURE;
  }

  memset(&local_address, 0, sizeof(local_address));
  address_length = sizeof(local_address);
  if (getsockname(socket_fd, (struct sockaddr *)&local_address,
                  &address_length) < 0) {
    perror("getsockname");
    close(socket_fd);
    return EXIT_FAILURE;
  }
  local_port_id = local_address.nl_pid;

  payload_size = strlen(user_message) + 1;
  memset(send_buffer, 0, sizeof(send_buffer));
  request_header = (struct nlmsghdr *)send_buffer;
  request_header->nlmsg_len = (uint32_t)NLMSG_LENGTH(payload_size);
  request_header->nlmsg_type = NL_EXCHANGE_MSG_TYPE;
  request_header->nlmsg_flags = 0;
  request_header->nlmsg_seq = 1;
  request_header->nlmsg_pid = local_port_id;
  memcpy(NLMSG_DATA(request_header), user_message, payload_size);

  memset(&kernel_address, 0, sizeof(kernel_address));
  kernel_address.nl_family = AF_NETLINK;
  kernel_address.nl_pid = 0;
  kernel_address.nl_groups = 0;

  printf("Sending to kernel (portid %u): %s\n", local_port_id, user_message);
  sent_bytes =
      sendto(socket_fd, send_buffer, request_header->nlmsg_len, 0,
             (struct sockaddr *)&kernel_address, sizeof(kernel_address));
  if (sent_bytes < 0 || (uint32_t)sent_bytes != request_header->nlmsg_len) {
    perror("sendto");
    close(socket_fd);
    return EXIT_FAILURE;
  }

  received_bytes = recvfrom(socket_fd, receive_buffer, sizeof(receive_buffer),
                            0, nullptr, nullptr);
  if (received_bytes < (ssize_t)NLMSG_HDRLEN) {
    perror("recvfrom");
    close(socket_fd);
    return EXIT_FAILURE;
  }

  reply_header = (struct nlmsghdr *)receive_buffer;
  if (reply_header->nlmsg_len < NLMSG_HDRLEN ||
      reply_header->nlmsg_len > (uint32_t)received_bytes) {
    fprintf(stderr, "Malformed reply header from kernel\n");
    close(socket_fd);
    return EXIT_FAILURE;
  }

  int reply_text_length = (int)(reply_header->nlmsg_len - NLMSG_HDRLEN);
  printf("Received from kernel: %.*s\n", reply_text_length,
         (const char *)NLMSG_DATA(reply_header));

  close(socket_fd);
  return EXIT_SUCCESS;
}
