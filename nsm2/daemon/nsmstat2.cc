// ----------------------------------------------------------------------
// -- nsmstat2.cc
//
// 20190524  renamed from nsmshmdump.cc written by Nils Braun
// ----------------------------------------------------------------------

#define NSMSTAT2_VERSION   1995

// -- include files -----------------------------------------------------
// ----------------------------------------------------------------------

// -- include files -----------------------------------------------------
// ----------------------------------------------------------------------
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <signal.h>

#include "nsm2.h"
#include "nsmsys2.h"

// -- global variables --------------------------------------------------
// ----------------------------------------------------------------------
#ifdef NSMD2STAT
extern NSMsys *nsmd_sysp;
static int xnumeric = 1; // 1 for nsmd2, set to 0 at main of nsmstat2
#else /* ! NSMD2STAT */
NSMsys *nsmd_sysp = 0;
static int xnumeric = 0; // 1 for nsmd2, set to 0 at main of nsmstat2
#endif /* NSMD2STAT */

static int xfqdn = 0;

const int STAT_REMOTE = 1; // bit-0
const int STAT_LOCAL  = 2; // bit-1
const int STAT_UDP    = 4; // bit-2
const int STAT_ALL    = 7; // REMOTE | LOCAL | UDP

// -- macros ------------------------------------------------------------
// ----------------------------------------------------------------------
#define lengthof(a) (sizeof(a)/sizeof((a)[0]))
#ifdef NSMD2STAT
extern void nsmd_print0(const char *fmt, ...);
#define P nsmd_print0
#else /* ! NSMD2STAT */
#define P printf
#endif /* NSMD2STAT */
#define S sprintf /* to avoid printf search */

#define ADDR_IP(a)    ((uint32)((a)->sin_addr.s_addr))
#define AddrSelf()     AddrConn(NSMCON_TCP)
#define AddrConn(conn) ADDR_IP(&nsmd_sysp->con[conn].sockad)
#define ItsLocal(conn) (AddrConn(conn) == AddrSelf())

// -- atoi --------------------------------------------------------------
// (copied from nsminfo2.cc)
static int
nsmd_atoi(const char *a, int def=0)
{
  if (! a || ! *a) return def;
  if (! (isdigit(*a) || (*a == '-' && isdigit(*(a+1))))) {
    return def;
  } else {
    return (int)strtol(a,0,0);
  }
}
// -- hoststr -----------------------------------------------------------
static const char *
nsminfo_hoststr(int ip, int iponly=0) // ip: network byte order
{
  if (xnumeric) iponly = 1;

  if (iponly) {
    static char host[16][256];
    static int ihost = 0;
    
    ihost = (ihost + 1) % (lengthof(host));
    memset(host[ihost], 0, sizeof(host[ihost]));
    int iph = ntohl(ip);

    S(host[ihost], "%d.%d.%d.%d",
      (iph>>24)&255,(iph>>16)&255,(iph>>8)&255,(iph>>0)&255);
    
    return host[ihost];
    
  } else {
    static char host[64][256];
    static int cache[64];
    static int ihost = -1;
    static char *databuf = 0;
    static int datalen = 256;
    
    for (int i=0; i<64; i++) {
      if (cache[i] == ip) return host[i];
    }
    
    ihost = (ihost + 1) % (lengthof(host));
    memset(host[ihost], 0, sizeof(host[ihost]));
    
    struct hostent hostentbuf;
    struct hostent *hostentptr;
    int ret;
    int err;
    memset((char *)&hostentbuf, 0, sizeof(hostentbuf));
    if (! databuf) databuf = (char *)malloc(datalen);
    if (! databuf) { perror("malloc"); exit(1); }
    // from https://stackoverflow.com/questions/6517478/how-to-use-gethostbyname-r-in-linux
    while ((ret = gethostbyaddr_r((char *)&ip, 4, AF_INET,
                                  &hostentbuf, databuf, datalen,
                                  &hostentptr, &err)) == ERANGE) {
      datalen *= 2;
      char *tmp = (char *)realloc(databuf, datalen);
      if (! tmp) { perror("realloc"); free(databuf); exit(1); }
      databuf = tmp;
    }
    if (! hostentptr || ! hostentptr->h_name) {
      strcpy(host[ihost], nsminfo_hoststr(ip, 1));
    } else {
      snprintf(host[ihost], sizeof(host[0]), "%s", hostentptr->h_name);
      if (! xfqdn) {
        char *p = strchr(host[ihost], '.');
        if (p) *p = 0;
      }
    }
    cache[ihost] = ip;
    return host[ihost];
  }
}
// -- init --------------------------------------------------------------
// (copied from nsminfo2_init of nsminfo2.cc)
static void
nsmstat2_init(int nsmd_shmkey)
{
  int id;
  if ((id = shmget(nsmd_shmkey, sizeof(*nsmd_sysp), 0444)) < 0) {
    if (errno = ENOENT) {
      printf("nsmd2 is not running at port %d\n", nsmd_shmkey);
    } else {
      printf("shmkey (sys) = %d\n", nsmd_shmkey);
      perror("shmget (sys):");
    }
    exit(1);
  }
  nsmd_sysp = (NSMsys *)shmat(id, 0, SHM_RDONLY);
  if (nsmd_sysp == (NSMsys *)-1) {
    printf("shmkey (sys) = %d\n", nsmd_shmkey);
    perror("shmat (sys):");
    exit(1);
  }
}
// -- nsmstat2 ----------------------------------------------------------
void
nsmstat2(int mode, int eachcon, int json)
{
  long long int icnt = 0; // use long long int instead of int64_t
  long long int ocnt = 0; // to make printf handling easier
  long long int isiz = 0;
  long long int osiz = 0;
  long long int otim = 0;
  
  NSMsys &sys = *nsmd_sysp;
  int ncon = sys.ncon;
  
  for (int icon=NSMCON_UDP; icon < ncon; icon++) {
    NSMcon &con = sys.con[icon];
    char name[256];
    char jname[256];

    if (icon == NSMCON_TCP) {
      continue; // this is a socket for listen
    } else if (icon == NSMCON_UDP) {
      if ((mode & STAT_UDP) == 0) continue;
      strcpy(name, "name=[BCAST]");
      strcpy(jname, "bcast");
    } else if (ItsLocal(icon)) {
      if ((mode & STAT_LOCAL) == 0) continue;
      if (con.nid < 0) {
        strcpy(name, "name=[BROKEN]");
        strcpy(jname, "broken");
      } else {
        NSMnod &nod = sys.nod[con.nid];
        if (! nod.name[0]) {
          S(name, "(node=%d)", con.nid);
          S(jname, "node_%d", con.nid);
        } else {
          S(name, "(%s)", nod.name);
          S(jname, "node_%s", nod.name);
        }
      }
    } else {
      if ((mode & STAT_REMOTE) == 0) continue;
      S(name, "host=%s", nsminfo_hoststr(AddrConn(icon)));
      S(jname, "host_%s", nsminfo_hoststr(AddrConn(icon)));
    }
    char nidbuf[32];
    if (con.nid == NSMSYS_MAX_NOD) {
      strcpy(nidbuf, "---");
    } else {
      S(nidbuf, "%-3.1d", con.nid);
    }

    isiz += con.isiz;
    icnt += con.icnt;
    osiz += con.osiz;
    ocnt += con.ocnt;
    otim += con.otim;

    if (eachcon) {
      if (json) {
        P("{\n");
        P("  \"%s_number_of_receives\": %lld,\n", jname, icnt);
        P("  \"%s_number_of_sends\": %lld,\n", jname, ocnt);
        P("  \"%s_bytes_received\": %lld,\n", jname, isiz);
        P("  \"%s_bytes_sent\": %lld,\n", jname, isiz);
        P("  \"%s_waiting_usec\": %lld\n", jname, otim);
        P("}\n");
      } else if (eachcon == 2) {
        P("CON %-3.1d %d in %lld Mbyte %d out %lld Mbyte %lld ms %s\n",
          icon,
          (int)con.icnt,
          (long long int)con.isiz / 1000000,
          (int)con.ocnt,
          (long long int)con.osiz / 1000000,
          (long long int)con.otim / 1000,
          name);
      } else {
        P("CON %-3.1d %d in %lld bytes %d out %lld bytes %lld us %s\n",
          (int)icon,
          (int)con.icnt,
          (long long int)con.isiz,
          (int)con.ocnt,
          (long long int)con.osiz,
          (long long int)con.otim,
          name);
      }
    }
  }

  if (eachcon) return;

  if (json) {
    P("{\n");
    P("  \"total_number_of_receives\": %lld,\n", icnt);
    P("  \"total_number_of_sends\": %lld,\n", ocnt);
    P("  \"total_bytes_received\": %lld,\n", isiz);
    P("  \"total_bytes_sent\": %lld,\n", isiz);
    P("  \"total_waiting_usec\": %lld\n", otim);
    P("}\n");
  } else {
    const char *modename;
    switch (mode) {
    case 1: modename = "REMOTE";       break;
    case 2: modename = "LOCAL";        break;
    case 3: modename = "REMOTE+LOCAL"; break;
    case 4: modename = "UDP";          break;
    case 5: modename = "UDP+REMOTE";   break;
    case 6: modename = "UDP+LOCAL";    break;
    case 7: modename = "ALL";          break;
    }
    P("CON %s in %lld bytes %lld times out %lld bytes %lld times\n",
      modename, isiz, icnt, osiz, ocnt);
  }
}
// -- main --------------------------------------------------------------
#ifndef NSMD2STAT
int
main(int argc, char **argv)
{
  int port = -1;
  int shmkey = -1;
  int interval = -1;
  int eachcon = 2;
  int json = 0;
  
  int mode = STAT_ALL;
  const char *modename;

  xnumeric = 0;
  
  // option loop
  while (argc > 1 && argv[1][0] == '-') {
    char opt = argv[1][1];
    char *ap = &argv[1][2];

    if (strchr("psi", argv[1][1]) && ! *ap && argc > 2 && argv[2][0] != '-') {
      argc--, argv++;
      ap = argv[1];
    }

    switch (opt) {
    case 'l': eachcon = 2; break;
    case 'v': eachcon = 1; break;
    case 'p': port    = nsmd_atoi(ap, -1); break;
    case 's': shmkey  = nsmd_atoi(ap, -1); break;
    case 'R':
      eachcon = 0;
      mode = (mode == STAT_ALL) ? STAT_REMOTE : (mode | STAT_REMOTE);
      break;
    case 'L':
      eachcon = 0;
      mode = (mode == STAT_ALL) ? STAT_LOCAL : (mode | STAT_LOCAL);
      break;
    case 'U':
      eachcon = 0;
      mode = (mode == STAT_ALL) ? STAT_UDP : (mode | STAT_UDP);
      break;
    case 'S':
      eachcon = 0;
      mode     = STAT_ALL;
      break;
    case 'j': json      = 1; break;
    case 'n': xnumeric  = 1; break;
    case 'h': xnumeric  = 0; break;
    case 'q': xfqdn     = 1; break;
    default:
      printf("nsmstat2 version %d.%d.%d\n",
             NSMSTAT2_VERSION / 1000,
             (NSMSTAT2_VERSION / 100) % 10,
             NSMSTAT2_VERSION % 100);
      printf("usage: nsmstat2 [options]\n");
      printf(" -p <port>   set port number.\n");
      printf(" -s <shmkey> set shmkey number.\n");
      printf(" -l   statistics for each connection (Mbyte/msec) [default]\n");
      printf(" -v   statistics for each connection (byte/usec)\n");
      printf(" -S   sum of remote+local+broadcast\n");
      printf(" -R   remote TCP network transactions only\n");
      printf(" -L   local TCP network transactions only\n");
      printf(" -U   UDP broadcast transactions only\n");
      printf(" -n   numeric IP address\n");
      printf(" -h   resolved hostname [default]\n");
      printf(" -q   FQDN for hostname\n");
      printf(" -j   JSON-like output format (byte/usec only)\n");
      exit(1);
    }
    argc--, argv++;
  }
  
  if (port < 0)   port   = nsmd_atoi(getenv(NSMENV_PORT), -1);
  if (port < 0)   port   = NSM2_PORT;
  if (shmkey < 0) shmkey = nsmd_atoi(getenv(NSMENV_SHMKEY), -1);
  if (shmkey < 0) shmkey = port;

  nsmstat2_init(shmkey);

  nsmstat2(mode, eachcon, json);
}
#endif /* NSMD2STAT */
// ----------------------------------------------------------------------
// -- (emacs outline mode setup)
// Local Variables: ***
// mode:outline-minor ***
// outline-regexp:"^// --[+ ]" ***
// End: ***
