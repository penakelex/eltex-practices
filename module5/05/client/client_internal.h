#pragma once

#include <nl_protocol.h>

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

bool client_message_build(const int argc, const char **argv, char *output,
                          const size_t capacity);
int client_socket_open(uint32_t *out_port_id);
bool client_send_request(const int socket_fd, const uint32_t local_port_id,
                         const char *message);
ssize_t client_receive_reply(const int socket_fd, char *output,
                             const size_t capacity);
