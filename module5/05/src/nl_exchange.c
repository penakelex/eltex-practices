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

static void nl_exchange_receive(struct sk_buff *skb) {
  struct nlmsghdr *request_header;
  struct sk_buff *reply_skb;
  struct nlmsghdr *reply_header;
  char request_text[NL_EXCHANGE_MAX_PAYLOAD + 1];
  char reply_text[NL_EXCHANGE_MAX_PAYLOAD];
  size_t copy_length;
  size_t reply_payload;
  u32 port_id;
  int payload_length;
  int reply_length;
  int result;

  if (skb == NULL) {
    return;
  }

  request_header = (struct nlmsghdr *)skb->data;
  if (!nlmsg_ok(request_header, skb->len)) {
    pr_warn("nl_exchange: malformed netlink message ignored\n");
    return;
  }

  payload_length = nlmsg_len(request_header);
  if (payload_length < 0) {
    return;
  }

  copy_length = min_t(size_t, (size_t)payload_length, NL_EXCHANGE_MAX_PAYLOAD);
  if (copy_length > 0) {
    memcpy(request_text, nlmsg_data(request_header), copy_length);
  }
  request_text[copy_length] = '\0';

  port_id = NETLINK_CB(skb).portid;
  pr_info("nl_exchange: received from portid %u (%d bytes): %s\n", port_id,
          payload_length, request_text);

  reply_length = scnprintf(reply_text, sizeof(reply_text), REPLY_PREFIX "%s",
                           request_text);
  reply_payload = (size_t)reply_length + 1;

  reply_skb = nlmsg_new(reply_payload, GFP_KERNEL);
  if (reply_skb == NULL) {
    pr_err("nl_exchange: failed to allocate reply skb\n");
    return;
  }

  reply_header = nlmsg_put(reply_skb, 0, request_header->nlmsg_seq,
                           NL_EXCHANGE_MSG_TYPE, (int)reply_payload, 0);
  if (reply_header == NULL) {
    kfree_skb(reply_skb);
    return;
  }

  memcpy(nlmsg_data(reply_header), reply_text, reply_payload);
  NETLINK_CB(reply_skb).dst_group = 0;

  result = nlmsg_unicast(nl_socket, reply_skb, port_id);
  if (result < 0) {
    pr_warn_ratelimited("nl_exchange: unicast to portid %u failed: %d\n",
                        port_id, result);
  }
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
