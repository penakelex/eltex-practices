#include <nl_protocol.h>

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/netlink.h>
#include <linux/skbuff.h>
#include <linux/string.h>
#include <net/net_namespace.h>
#include <net/netlink.h>
#include <net/sock.h>

#define REPLY_PREFIX "Kernel reply: "
static struct sock *nl_socket;

static int copy_request_text(const struct nlmsghdr *header, char *output,
                             const size_t capacity) {
  if (output == NULL || capacity == 0) {
    return -EINVAL;
  }

  const int payload_length = nlmsg_len(header);

  if (payload_length < 0) {
    return -EINVAL;
  }

  const size_t copy_length =
      min_t(size_t, (size_t)payload_length, capacity - 1);

  if (copy_length > 0) {
    memcpy(output, nlmsg_data(header), copy_length);
  }

  output[copy_length] = '\0';
  return (int)copy_length;
}

static void send_reply(const uint32_t port_id, const uint32_t sequence,
                       const char *request_text) {
  char reply_text[NL_EXCHANGE_MAX_PAYLOAD];
  const int reply_length = scnprintf(reply_text, sizeof(reply_text), "%s%s",
                                     REPLY_PREFIX, request_text);
  const size_t reply_payload = (size_t)reply_length + 1;
  struct sk_buff *const reply_skb = nlmsg_new(reply_payload, GFP_KERNEL);

  if (reply_skb == NULL) {
    pr_err("nl_exchange: failed to allocate reply skb\n");
    return;
  }

  struct nlmsghdr *const reply_header = nlmsg_put(
      reply_skb, 0, sequence, NL_EXCHANGE_MSG_TYPE, (int)reply_payload, 0);

  if (reply_header == NULL) {
    kfree_skb(reply_skb);
    return;
  }

  memcpy(nlmsg_data(reply_header), reply_text, reply_payload);
  NETLINK_CB(reply_skb).dst_group = 0;

  const int result = nlmsg_unicast(nl_socket, reply_skb, port_id);

  if (result < 0) {
    pr_warn_ratelimited("nl_exchange: unicast to portid %u failed: %d\n",
                        port_id, result);
  }
}

static void nl_exchange_receive(struct sk_buff *skb) {
  if (skb == NULL) {
    return;
  }

  struct nlmsghdr *const header = (struct nlmsghdr *)skb->data;

  if (!nlmsg_ok(header, (int)skb->len)) {
    pr_warn("nl_exchange: malformed netlink message ignored\n");
    return;
  }

  char request_text[NL_EXCHANGE_MAX_PAYLOAD];
  const int copied =
      copy_request_text(header, request_text, sizeof(request_text));

  if (copied < 0) {
    return;
  }

  const uint32_t port_id = NETLINK_CB(skb).portid;

  pr_info("nl_exchange: received from portid %u (%d bytes): %s\n", port_id,
          copied, request_text);
  send_reply(port_id, header->nlmsg_seq, request_text);
}

static struct netlink_kernel_cfg nl_config = {
    .groups = 0,
    .input = nl_exchange_receive,
};

static int __init nl_exchange_init(void) {
  nl_socket =
      netlink_kernel_create(&init_net, NL_EXCHANGE_PROTOCOL, &nl_config);

  if (nl_socket == NULL) {
    pr_err("nl_exchange: failed to create netlink socket on protocol %d\n",
           NL_EXCHANGE_PROTOCOL);
    return -ENOMEM;
  }

  pr_info("nl_exchange: listening on netlink protocol %d\n",
          NL_EXCHANGE_PROTOCOL);
  return 0;
}

static void __exit nl_exchange_exit(void) {
  if (nl_socket != NULL) {
    netlink_kernel_release(nl_socket);
    nl_socket = NULL;
  }

  pr_info("nl_exchange: netlink socket released\n");
}

module_init(nl_exchange_init);
module_exit(nl_exchange_exit);

MODULE_AUTHOR("penakelex");
MODULE_DESCRIPTION(
    "Module 5 task 5: bidirectional exchange with userspace via netlink");
MODULE_LICENSE("GPL");
