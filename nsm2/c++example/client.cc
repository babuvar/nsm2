// ----------------------------------------------------------------------
//  client.cc
//
//  A simple-minded NSM2 client program which does:
//  - accept START and STOP request
//  - return OK request
//  - allocate a shared memory
//  - update run number and time on a shared memory
//  - periodically send INFO message
//
// -- revision
//  20180731 0.01 first version
//  20180822 0.02 general "msg" handler added
//  20180907 0.03 argument handling bug fix
// ----------------------------------------------------------------------

#define VERSION 3

// -- includes ----------------------------------------------------------

// C includes
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// C++ includes
#include <string>

// local includes
#include "NSM2Node.h"
#include "client_data.h"

// -- NSM2::Client class ------------------------------------------------
namespace NSM2 {
  class CLIENT : public Node {
  public:
    // -- constructors
    CLIENT()
      : m_datap(0), m_state(0) {}
    CLIENT(const CLIENT &x)
      : Node(x),
        m_datap(x.m_datap),
        m_state(x.m_state) {}
    CLIENT(const std::string &nodename, int port=0)
      : Node(nodename, port),
        m_datap(0),
        m_state("UNKNOWN") { m_myclass = "CLIENT"; }
    
    // -- init function to define callback
    int init();
    
    // functions to access private members
    const std::string state(const char *newstate) {
      if (newstate) m_state = newstate; return m_state; }
    client_data &data() { return *m_datap; }
    
  private:
    // -- callback functions
    void start(NSMmsg &);
    void stop(NSMmsg &);
    void msg(NSMmsg &);

    // -- send function wrappers
    void errormsg(const std::string fmt, ...) {
      va_list ap; va_start(ap, fmt); reply("ERROR", null_par, ap, fmt); }
    void okmsg(const std::string fmt, ...) {
      va_list ap; va_start(ap, fmt); reply("OK", null_par, ap, fmt); }

    // -- pointer to the NSM2 shared data
    client_data *m_datap;
    std::string m_state;
  };
}    

// -- NSM2::CLIENT::start -----------------------------------------------
void
NSM2::CLIENT::start(NSMmsg &msg)
{
  printf("START message received from %s\n", from());
  client_data &data = *m_datap;

  if (! m_datap) {
    errormsg("shared data is not allocated yet");
  } else if (data.is_running) {
    errormsg("already running");
  } else if (msg.npar < 1) {
    errormsg("run number is missing");
  } else {
    data.is_running = 1;
    data.run_count++;
    data.run_number = msg.pars[0];
    for (int i=0; i<4; i++) data.nodes[i].evt_number = 0;
    data.evt_total = 0;
    state("RUNNING");

    static const char *sth[] = { "th", "st", "nd" };
    unsigned ith = data.run_count % 100;
    if (ith == 11 || ith == 12) ith = 0; // eleventh or twelfth
    okmsg("run %d started as %d%s run",
          data.run_number, data.run_count, sth[ith % 10]);
  }
}
// -- NSM2::CLIENT::stop ------------------------------------------------
void
NSM2::CLIENT::stop(NSMmsg &msg)
{
  printf("STOP message received from %s\n", from());
  client_data &data = *m_datap;

  if (! m_datap) {
    errormsg("shared data is not allocated yet");
  } else if (! data.is_running) {
    errormsg("not running");
  } else {
    okmsg("run %d is stopped", data.run_number);
    data.is_running = 0;
    data.run_number = -1;
    state("IDLE");
  }
}
// -- NSM2::CLIENT::msg -------------------------------------------------
void
NSM2::CLIENT::msg(NSMmsg &msg)
{
  printf("MSG message received from %s\n", from());

  printf("npar = %d\n", msg.npar);
  for (int i=0; i<msg.npar; i++) {
    printf("pars[%d] = 0x%08x / %d\n", i, msg.pars[i], msg.pars[i]);
  }
  printf("len = %d\n", msg.len);
  if (msg.len) {
    int printable = 1;
    int printlen = 0;
    int nullterm = 0;
    int len = msg.len;
    const char *p = msg.datap;
    
    if (p[len-1] == 0) {
      nullterm = 1;
      len--;
    }
    for (int i=0; i<len; i++) {
      if (p[i] == 0) {
        printlen = i;
        break;
      }
      if (! isprint(p[i]) && p[i] != '\n') {
        printlen = i;
        printable = 0;
        break;
      }
    }
    printf("datap = ");
    if (! printable) {
      for (int i=0; i<8 && i<msg.len; i++) {
        printf("%02x ", p[i]);
      }
      printf("(first %d bytes)\n", msg.len < 8 ? msg.len : 8);
    } else if (printlen) {
      printf("%s (printlen = %d / %d)\n", p, printlen, len);
    } else if (nullterm) {
      printf("%s (null terminated)\n", p);
    } else {
      for (int i=0; i<msg.len; i++) putchar(p[i]);
      printf(" (no null termination)\n");
    }
  }
}
// -- NSM2::CLIENT::init ------------------------------------------------
int
NSM2::CLIENT::init()
{
  // dataname is the same as my nodename
  m_datap = (client_data *)allocmem(m_mynode, "client_data",
                                    client_data_revision, 1);
  if (! m_datap) {
    printf("alocmem: %s\n", strerror());
    return -1;
  }
  
  static const char *nodes[] = { "aaa", "bbb", "ccc", "ddd" };
  for (int i=0; i<4; i++) {
    strcpy(m_datap->nodes[i].nodename, nodes[i]);
  }
  
  add_callback("START", (fnptr_t)&NSM2::CLIENT::start);
  add_callback("STOP",  (fnptr_t)&NSM2::CLIENT::stop);
  add_callback("MSG",   (fnptr_t)&NSM2::CLIENT::msg);
  return 0;
}
// -- main --------------------------------------------------------------
int
main(int argc, char **argv)
{
  const char *program = argv[0];
  int port = 0;
  int debuglevel = 0;
  const char *incpath = 0;
  
  // option check
  while (argc > 1 && argv[1][0] == '-') {
    std::string opt(argv[1]);
    if (opt == "-d") {
      debuglevel = 1;
    } else if (opt.substr(0, 2) == "-p" && isdigit(opt[2])) {
      port = atoi(&argv[1][2]);
    } else if (opt == "-p" && argc > 2) {
      port = atoi(argv[2]);
      argc--, argv++;
    } else if (opt.substr(0, 2) == "-I" && opt[2]) {
      incpath = &argv[1][2];
    } else if (opt == "-I" && argc > 2) {
      incpath = argv[2];
      argc--, argv++;
    } else {
      argc = -1; // to show usage
    }
    argc--, argv++;
  }
  
  // argv check
  if (argc < 2) {
    printf("usage: %s [-p<port>] [-I<incpath>] [-d] <nodename>\n", program);
    return 1;
  }

  // nsm2 initialization
  NSM2::CLIENT client(argv[1], port);
  if (! client.ready()) {
    printf("%s: nsm2 %s\n", program, client.strerror());
    return 1;
  }
  if (debuglevel) client.debuglevel(debuglevel);
  if (incpath)    client.addincpath(incpath);
  if (client.init() < 0) {
    return 1; // error message inside init()
  }

  // loop forever
  while (1) {
    client_data &data = client.data();
    if (data.is_running) {
      data.nodes[data.evt_total % 4].evt_number++;
      data.evt_total++;
    }
    client.wait(1);
  }
  return 0; // never reached
}
// ----------------------------------------------------------------------
// -- (emacs outline mode setup)
// -- outline-regexp:"^// --[+ ]" 
// Local Variables: ***
// mode:outline-minor ***
// outline-regexp:"^\\(#define VERSION\\|// --[+ ]\\)" ***
// End: ***
