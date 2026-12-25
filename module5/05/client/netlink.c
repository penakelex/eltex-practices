#define _POSIX_C_SOURCE 202405L

#include "client_internal.h"

#include <errno.h>
#include <linux/netlink.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static struct sockaddr_nl kernel_address_init(void) {
  struct sockaddr_nl address = {0};

  address.nl_family = AF_NETLINK;
  address.nl_pid = 0;
  address.nl_groups = 0;
  return address;
}

static int socket_bind_local(const int socket_fd, uint32_t *out_port_id) {
  struct sockaddr_nl local_address = {0};

  local_address.nl_family = AF_NETLINK;

  if (bind(socket_fd, (struct sockaddr *)&local_address,
           sizeof(local_address)) < 0) {
    return -1;
  }

  socklen_t address_length = sizeof(local_address);

  if (getsockname(socket_fd, (struct sockaddr *)&local_address,
                  &address_length) < 0) {
    return -1;
  }

  *out_port_id = local_address.nl_pid;
  return 0;
}

int client_socket_open(uint32_t *out_port_id) {
  if (out_port_id == nullptr) {
    return -1;
  }

  const int socket_fd = socket(AF_NETLINK, SOCK_RAW, NL_EXCHANGE_PROTOCOL);

  if (socket_fd < 0) {
    return -1;
  }

  if (socket_bind_local(socket_fd, out_port_id) < 0) {
    const int saved_errno = errno;

    close(socket_fd);
    errno = saved_errno;
    return -1;
  }

  return socket_fd;
}

bool client_send_request(const int socket_fd, const uint32_t local_port_id,
                         const char *message) {
  char buffer[NLMSG_SPACE(NL_EXCHANGE_MAX_PAYLOAD)] = {0};
  struct nlmsghdr *const header = (struct nlmsghdr *)buffer;
  const size_t payload_size = strlen(message) + 1;

  header->nlmsg_len = (uint32_t)NLMSG_LENGTH(payload_size);
  header->nlmsg_type = NL_EXCHANGE_MSG_TYPE;
  header->nlmsg_seq = 1;
  header->nlmsg_pid = local_port_id;
  memcpy(NLMSG_DATA(header), message, payload_size);

  const struct sockaddr_nl kernel_address = kernel_address_init();
  const ssize_t sent =
      sendto(socket_fd, buffer, header->nlmsg_len, 0,
             (const struct sockaddr *)&kernel_address, sizeof(kernel_address));

  return sent >= 0 && (uint32_t)sent == header->nlmsg_len;
}

ssize_t client_receive_reply(const int socket_fd, char *output,
                             const size_t capacity) {
  char buffer[NLMSG_SPACE(NL_EXCHANGE_MAX_PAYLOAD)] = {0};
  const ssize_t received =
      recvfrom(socket_fd, buffer, sizeof(buffer), 0, nullptr, nullptr);

  if (received < (ssize_t)NLMSG_HDRLEN) {
    errno = EBADMSG;
    return -1;
  }

  const struct nlmsghdr *const header = (const struct nlmsghdr *)buffer;
  const size_t reply_size = header->nlmsg_len;

  if (reply_size < NLMSG_HDRLEN || reply_size > (size_t)received) {
    errno = EBADMSG;
    return -1;
  }

  const size_t text_length = reply_size - NLMSG_HDRLEN;

  if (text_length > capacity) {
    errno = EMSGSIZE;
    return -1;
  }

  memcpy(output, NLMSG_DATA(header), text_length);
  return (ssize_t)text_length;
}
