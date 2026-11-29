/*
 * reti - indirizzo IPv4 dell'interfaccia (vedi indirizzo.h).
 */
#include <arpa/inet.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <net/if.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

#include "indirizzo.h"

static int fd_nl = -1;

int ind_apri(void)
{
    struct sockaddr_nl a = { .nl_family = AF_NETLINK, .nl_groups = RTMGRP_IPV4_IFADDR };
    fd_nl = socket(AF_NETLINK, SOCK_RAW | SOCK_CLOEXEC | SOCK_NONBLOCK, NETLINK_ROUTE);
    if (fd_nl >= 0 && bind(fd_nl, (struct sockaddr *)&a, sizeof(a)) < 0) {
        close(fd_nl);
        fd_nl = -1;
    }
    return fd_nl;
}

int ind_fd(void)
{
    return fd_nl;
}

void ind_chiudi(void)
{
    if (fd_nl >= 0)
        close(fd_nl);
    fd_nl = -1;
}

void ind_svuota(void)
{
    char buf[4096];
    while (fd_nl >= 0 && recv(fd_nl, buf, sizeof(buf), 0) > 0)
        ;                               /* conta solo che qualcosa e' cambiato */
}

void ind_attuale(const char *iface, char *buf, size_t n)
{
    struct ifreq r;
    buf[0] = '\0';
    int fd = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return;
    memset(&r, 0, sizeof(r));
    strncpy(r.ifr_name, iface, IFNAMSIZ - 1);
    if (ioctl(fd, SIOCGIFADDR, &r) == 0)
        inet_ntop(AF_INET, &((struct sockaddr_in *)&r.ifr_addr)->sin_addr, buf, (socklen_t)n);
    close(fd);
}
