// ----------------------------------------------------------------------
// -- killnsm2.cc
//
//    kill all NSM2 clients on this host first, and then kill nsmd2
//    and clean up shared memory if it remains
//
// -- [revisions]
//    20200415 first version
//    20200416 removing stale shared memory
//    20200422 removing NSMmem shared memory too
//    20200424 add: -<sig> option
//    20200522 add: return code, verbose as a separate flag
//    20200615 add: RET_EPERM
//    20200617 add: RET_EACCESS
//
// strerror or strerror_r(POSIX) or strerror_r(GNU)?
// - decided to use strerror, even though it is not MT safe
// - SL7 default seems to be strerror_r(GNU), but it is not so easy to
//   use since provided buf is not always used
//
// ----------------------------------------------------------------------

const char *VERSION = "killnsm2 version 20200617";

// -- [include files] ---------------------------------------------------
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <errno.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <string>
#include <vector>

#include "nsm2.h"
#include "nsmsys2.h"

// -- [typedefs] --------------------------------------------------------
typedef std::vector<int> ilist;

#define RET_SUCCESS     0
#define RET_NOTFOUND    1
#define RET_STALESHM    2
#define RET_FAILED      3
#define RET_EPERM       4
#define RET_EACCES      5

// -- killnsm2() --------------------------------------------------------
int
killnsm2(int port, int signo, int verbose, int dryrun)
{
  int id;

  // shmget NSMsys
  if ((id = shmget(port, sizeof(NSMsys), 0444)) < 0) {
    if (errno == ENOENT) {
      if (verbose > 0) {
        printf("no nsmd2 system shared memory for port %d\n", port);
      }
      return RET_NOTFOUND;
    } else {
      printf("shmget error for shmkey %d: %s\n", port, strerror(errno));
      return RET_FAILED;
    }
  }
  
  // shmat NSMsys
  NSMsys *sysp = (NSMsys *)shmat(id, 0, SHM_RDONLY);
  NSMsys &sys = *sysp;
  if (sysp == (NSMsys *)-1) {
    printf("shmat error for shmkey %d shmid %d: %s\n",
           port, id, strerror(errno));
    return RET_FAILED;
  }
  
  // nsmd2 and process info
  int32_t ipaddr = sys.ipaddr;
  int32_t pid    = sys.pid;
  ilist   pidlist;
  int     nnode;
  for (int i=0; i < NSMSYS_MAX_NOD; i++) {
    NSMnod &nod = sys.nod[i];
    if (nod.ipaddr == ipaddr) pidlist.push_back(ntohl(nod.nodpid));
  }

  // shmdt
  shmdt(sysp);

  // shmget NSMmem
  if ((id = shmget(port+1, sizeof(NSMmem), 0664)) < 0) {
    if (errno == EACCES) {
      if (verbose > 0) {
        printf("no access to nsmd2 running at port %d\n", port);
      }
      return RET_EACCES;
    } else {
      printf("shmget error for shmkey(mem) %d: %s\n", port+1, strerror(errno));
      return RET_FAILED;
    }
  }
  
  // dry run
  if (dryrun) {
    if (kill(pid, 0) == 0) {
      if (verbose > 0) printf("nsmd2 %d is running\n", port);
      return RET_SUCCESS;
    } else if (errno == EPERM) {
      if (verbose > 0) printf("nsmd2 %d is running by somebody else\n", port);
      return RET_EPERM;
    } else {
      printf("nsmd2 %d not running, stale shared memory\n", port);
      return RET_STALESHM;
    }
  }

  // send specific signo
  if (signo > 0) {
    if (kill(pid, signo) < 0 && verbose > 0) {
      if (errno == EPERM) {
        printf("no permission to kill -%d nsmd2 %d\n", signo, port);
        return RET_EPERM;
      } else {
        printf("kill -%d nsmd2 %d failed: %s\n", signo, port, strerror(errno));
      }
      return RET_FAILED;
    }
    return RET_SUCCESS;
  }
  
  // remove stale shared memory
  if (kill(pid, 0) < 0 and errno != EPERM) {
    // try to kill processes in a very rough way
    for (ilist::iterator it = pidlist.begin(); it != pidlist.end(); it++) {
      kill(*it, SIGKILL);
    }

    // shmget NSMmem
    int id2 = shmget(port+1, sizeof(NSMmem), 0444);
    if (verbose > 1 and id2 < 0) {
      if (errno == ENOENT) {
        printf("no nsmd2 shared memory for shmkey+1 %d (ignored)\n", port+1);
        return RET_FAILED;
      } else {
        printf("shmget error for shmkey+1 %d: %s (ignored)\n",
               port, strerror(errno));
        return RET_FAILED;
      }
    }

    // remove shared memory
    int ret1 = shmctl(id, IPC_RMID, 0);
    int errn = errno;
    int ret2 = (id2 >= 0) ? shmctl(id2, IPC_RMID, 0) : 0;
    
    if (ret1 < 0 or ret2 < 0) {
      if (ret1 >= 0) errn = errno;
      printf("nsmd2 %d not running, cannot remove stale shared memory: %s\n",
             port, strerror(errn));
      return RET_FAILED;
    } else if (verbose > 0) {
      printf("nsmd2 %d not running, stale shared memory removed\n", port);
    }
    
    return RET_STALESHM;
  }
  
  // kill -TERM nsmd2
  if (kill(pid, SIGTERM) < 0) {
    if (errno == EPERM) {
      if (verbose > 1) printf("no permission to kill nsmd2 %d\n", port);
      return RET_EPERM;
    }
    return RET_FAILED;
  }
  
  // wait up to 6 seconds (0.1s * 60)
  for (int j=0; j<60; j++) {
    if (kill(pid, 0) < 0 and errno == ESRCH) break;
    usleep(100*1000); // 0.1s
  }

  // check shm again
  if ((id = shmget(port, sizeof(NSMsys), 0444)) < 0) {
    if (errno == ENOENT) {
      if (verbose > 0) printf("nsmd2 %d is killed\n", port);
      return RET_SUCCESS;
    }
  }

  // if nsmd2 is still running, report it
  if (kill(pid, 0) == 0 or errno != ESRCH) {
    printf("failed to kill nsmd2:%d pid %d\n", port, pid);
    return RET_FAILED;
  }

  // try to kill processes in a bit rough way
  for (ilist::iterator it = pidlist.begin(); it != pidlist.end(); it++) {
    if (verbose > 1) {
      printf("killing process pid %d for NSM2 port %d\n", *it, port);
    }
    kill(*it, SIGINT);
  }
  sleep(1);
  for (ilist::iterator it = pidlist.begin(); it != pidlist.end(); it++) {
    kill(*it, SIGKILL);
  }
  sleep(1);
  for (ilist::iterator it = pidlist.begin(); it != pidlist.end(); ) {
    if (kill(*it, 0) < 0 and errno == ESRCH) {
      it = pidlist.erase(it); // note the way to handle it
      continue;
    }
    it++;
  }
  
  // check shm again
  if ((id = shmget(port, sizeof(NSMsys), 0444)) < 0) {
    if (errno == ENOENT) {
      if (verbose > 0) printf("nsmd2 %d is killed\n", port);
      return RET_SUCCESS;
    }
  }

  // finally give up
  printf("shm %d is not cleared\n", port);
  return RET_FAILED;
}
// -- get_nsm2_ports() --------------------------------------------------
ilist
get_nsm2_ports()
{
  FILE *fp = fopen("/proc/sysvipc/shm", "r");
  if (! fp) {
    printf("cannot open /proc/sysvipc/shm\n");
    exit(1);
  }

  ilist ports;
  char buf[256];
  int tmpkey = 0;
  while(fgets(buf, sizeof(buf), fp)) {
    // 1:key 2:shmid 3:perms 4:size 5:cpid 6:pid 7:nattch 8:uid 9:gid
    // 10:cuid 11:cgid 12:atime 13:dtime 14:ctime 15:rss 16:swap
    // (15-16 not in SL5)
    int key = 0;
    int shmid = 0;
    int perms = 0;
    int size = 0;
    sscanf(buf, "%d %d %o %d", &key, &shmid, &perms, &size);
    if (perms == 0644 and size == sizeof(NSMsys)) {
      tmpkey = key;
    } else if (perms == 0664 and
               size == sizeof(NSMmem) and
               key == tmpkey + 1) {
      ports.push_back(tmpkey);
      tmpkey = 0;
    }
  }

  return ports;
}
// -- main() ------------------------------------------------------------
int
main(int argc, char **argv)
{
  int show_usage = 0;
  int doall   = 0;
  int verbose = 1;  // 0: quiet, 1: typical, 2: verbose
  int dryrun  = 0;
  ilist ports;
  int signo = 0;

  // go over args
  for (int i=1; i < argc; i++) {
    std::string arg = argv[i];
    int port = atoi(argv[i]);

    if (arg == "-a" or arg == "all") {
      doall = 1;
    } else if (arg == "-n") {
      dryrun = 1;
    } else if (arg == "-q") {
      verbose = 0;
    } else if (arg == "-v") {
      verbose = 2;
    } else if (port < 0) {
      signo = -port;
    } else if (arg == "-HUP") {
      signo = SIGHUP; // 1
    } else if (arg == "-INT") {
      signo = SIGINT; // 2
    } else if (arg == "-ABRT") {
      signo = SIGABRT; // 6
    } else if (arg == "-KILL") {
      signo = SIGKILL; // 9
    } else if (arg == "-USR1") {
      signo = SIGUSR1; // 10
    } else if (arg == "-USR2") {
      signo = SIGUSR2; // 12
    } else if (arg == "-TERM") {
      signo = SIGTERM; // 15
    } else if (arg == "-CONT") {
      signo = SIGCONT; // 18
    } else if (arg == "-STOP") {
      signo = SIGSTOP; // 19
    } else if (port > 0 && port < 65536) {
      ports.push_back(port);
    } else {
      show_usage = 1;
    }
  }

  // overwrite ports if doall
  if (doall) {
    ports = get_nsm2_ports();
    if (ports.size() == 0) {
      if (verbose != 0) {
        printf("no nsmd2 is running.\n");
      }
      return RET_SUCCESS;
    }
  }

  // check NSM2_PORT
  if (! show_usage and ports.size() == 0) {
    const char *env = getenv("NSM2_PORT");
    int port = env ? atoi(env) : 0;
    if (port) ports.push_back(port);
  }

  // show usage if no arg or invalid arg
  if (show_usage or ports.size() == 0) {
    printf("%s\n", VERSION);
    printf("usage: %s [-{n,q,v}] [-<sig>] [-a|all|<port>] [<more-port>...]}\n",
           argv[0]);
    printf(" -n  dryrun\n");
    printf(" -q  quiet\n");
    printf(" -v  verbose\n");
    printf(" -a  all ports\n");
    printf(" -<sig> send signal <sig>, where sig can be a number or\n");
    printf("        one of HUP INT ABRT KILL USR1 USR2 TERM CONT STOP\n");
    printf("<port> can be omitted if NSM2_PORT environment variable is set\n");
    printf("return 0 for successful kill (or process found if dry-run)\n");
    printf("       1 process not found\n");
    printf("       2 stale shared memory removed (not removed if dry-run)\n");
    printf("       3 failed to kill\n");
    printf("       4 no permission (most likely run by other uid)\n");
    return RET_SUCCESS;
  }

  // go over ports
  int ret_max = 0;
  for (ilist::iterator it=ports.begin(); it != ports.end(); it++) {
    int port = *it;
    int ret = killnsm2(port, signo, verbose, dryrun);
    if (ret > ret_max) ret_max = ret;
  }
  return ret_max;
}
// ----------------------------------------------------------------------
// -- [emacs outline mode setup]
// Local Variables: ***
// mode:outline-minor ***
// outline-regexp:"^// --[+ ]" ***
// End: ***
