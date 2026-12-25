#include "blacklist_internal.h"

#include <linux/ip.h>
#include <linux/netfilter.h>
#include <linux/netfilter_ipv4.h>
#include <linux/skbuff.h>
#include <net/net_namespace.h>

static unsigned int blacklist_out_hook(void *priv, struct sk_buff *skb,
                                       const struct nf_hook_state *state) {
  if (skb == NULL) {
    return NF_ACCEPT;
  }

  const struct iphdr *const ip_header = ip_hdr(skb);

  if (ip_header == NULL) {
    return NF_ACCEPT;
  }

  const __be32 dest_address = ip_header->daddr;

  if (blacklist_contains(dest_address)) {
    pr_info_ratelimited("ip_blacklist: dropped outgoing packet to %pI4\n",
                        &dest_address);
    return NF_DROP;
  }

  return NF_ACCEPT;
}

static struct nf_hook_ops blacklist_hooks[] = {
    {
        .hook = blacklist_out_hook,
        .pf = NFPROTO_IPV4,
        .hooknum = NF_INET_LOCAL_OUT,
        .priority = NF_IP_PRI_FILTER,
    },
};

int blacklist_hook_register(void) {
  const int result = nf_register_net_hooks(&init_net, blacklist_hooks,
                                           ARRAY_SIZE(blacklist_hooks));

  return result < 0 ? result : 0;
}

void blacklist_hook_unregister(void) {
  nf_unregister_net_hooks(&init_net, blacklist_hooks,
                          ARRAY_SIZE(blacklist_hooks));
}
