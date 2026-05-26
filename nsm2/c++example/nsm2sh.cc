// ----------------------------------------------------------------------
//  nsm2sh.cc
//
// -- revisions
//  2018.0629.1609 0.01 first version
//  2018.0702.1022 0.02 RC class callback
//  2018.0702.1123 0.03 friend function
//  2018.0702.1137 0.04 wrapptr to make members non-static
//  2018.0702.1245 0.05 move more into NSM2::Node class
//  2018.0702.1305 0.06 split NSM2::Node into a separate file
//  2018.0702.1318 0.07 NSMcontext is no more explicitly needed
//  2018.0702.1627 0.08 better error handling
//  2018.0702.1922 0.09 readline trial
//  2018.0703.0457 0.10 xargs fix
//  2018.0703.1754 0.11 cleanup and code fix before another modification
//  2018.0704.0438 0.12 NSM2Node update, map as non-static member
//  2018.0704.1137 0.13 NSM2Node update, non-static member functions, too
//  2018.0705.0449 0.14 client option
//  2018.0705.0457 0.15 send, reply
//  2018.0705.0539 0.16 b2wait was forgotten when no input
//  2018.0705.0541 0.17 reuse cmd
//  2018.0705.0548 0.18 pointer to this object is no more used
//  2018.0705.0557 0.19 pointer to this object is left out
//  2018.0705.1205 0.20 some more commands for ttctrld debug
//  2018.0705.1915 0.21 working vset for resetft but not generic yet
//  2018.0705.1936 0.22 more generic vset, including vreply handler
//  2018.0706.1018 0.23 vset handler, too
//  2018.0706.1021 0.24 rename: RC => DUMRC, RUNCONTROL => DUMRC
//  2018.0706.1056 0.25 vget
//  2018.0706.1104 0.26 vget fix
//  2018.0706.1158 0.27 vset/vget more fix
//  2018.0706.1224 0.28 vset format change
//  2018.0709.1103 0.29 nsm2 1974 update
//  2018.0711.0739 0.30 NSM2Node update, renamed to dumui
//  2018.0712.1154 0.31 renamed to nsm2sh
//  2018.0731.1805 0.32 NSM2Node update, moved under c++example
//  2018.0818.0910 0.33 intelligent send_args to be able to handle pars
//  2018.0820.1205 0.34 USE_READLINE flag
//  2018.0822.1130 0.35 no special request other than vget/vset
//  2018.0907.1223 0.36 argument handling bug fix
//  2018.0912.1858 0.37 vget is not special either, fflush before prompt
//  2018.0916.0839 0.38 wait function
//  2019.0918.1507 0.39 mod: okerror, add: REJECT
//  2019.1123.0351 0.40 fix: send_vset
//  2026.0203.1046 0.41 fix: time() requires time.h
// ----------------------------------------------------------------------

#define VERSION 41
// -- includes ----------------------------------------------------------

// C includes
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <time.h>
#include <sys/time.h>
extern "C" {
#ifdef USE_READLINE
#include <readline/readline.h>
#undef CTRL /* also defined in sys/ioctl.h in solaris */
extern int add_history(char *);
#else
#include <string.h>
#endif
}

// C++ includes
#include <string>
#include <vector>

// local includes
#include "NSM2Node.h"

// -- macros ------------------------------------------------------------
#define S(str) ((str).c_str())  // shortcut
#define lengthof(a) (sizeof(a)/sizeof((a)[0]))

// -- typedefs ----------------------------------------------------------
// ...none...

// -- global variables --------------------------------------------------
static int xverbose = 0;

// -- die ---------------------------------------------------------------
//    printf and exit
void
die(const char *fmt = 0, ...)
{
  if (fmt) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
  }
  exit(1);
}
// -- usage -------------------------------------------------------------
//    usage and exit
void
usage(const char *program)
{
  printf("usage: %s [-v] [-p <port>] [<nsm-node-name>]\n", program);
  printf("options:\n");
  printf(" -v         verbose flag\n");
  printf(" -p <port>  NSM2_PORT\n");
  exit(1);
}
// -- xgetargs ----------------------------------------------------------
const std::vector<std::string>
xgetargs(const std::string s)
{
  std::vector<std::string> args;

  int i = 0;
  while (1) {
    while (s[i] && isspace(s[i])) i++;
    if (! s[i]) break;
    int j = i + 1;
    while (s[j] && ! isspace(s[j])) j++;
    args.push_back(s.substr(i, j-i));
    if (! s[j]) break;
    i = j + 1;
  }
  return args;
}
// -- NSM2::NSM2SH class -------------------------------------------------
namespace NSM2 {
  class NSM2SH : public Node {
  public:
    NSM2SH() {}
    NSM2SH(const NSM2SH &x)
      : Node(x),
        m_state(x.m_state),
        m_initialized(x.m_initialized),
        m_runno(x.m_runno) {}
    NSM2SH(const std::string &nodename, int port=0)
      : Node(nodename, port),
        m_state("UNKNOWN"),
        m_initialized(0),
        m_runno(0) { m_myclass = "NSM2SH"; }
    int init();
    int new_runno() { return ++m_runno; }

    // send function
    void send_vset(int ac, std::vector<std::string> av);
    void send_args(const std::vector<std::string> &args);

  private:
    // var type
    typedef enum { V_NONE=0, V_INT, V_FLOAT, V_TEXT } vtype_t;
    
    // callback functions
    void okerror(NSMmsg &);
    void vset(NSMmsg &);
    void vreply(NSMmsg &);

    // private members
    std::string m_state;
    int m_runno;
    int m_initialized;
  };
}
// -- NSM2::NSM2SH::init -------------------------------------------------
// 
int
NSM2::NSM2SH::init()
{
  if (! ready()) die("NSM2::NSM2SH::init not ready"); // NSM2::Node::die
  add_callback("OK",     (fnptr_t)&NSM2::NSM2SH::okerror);
  add_callback("ERROR",  (fnptr_t)&NSM2::NSM2SH::okerror);
  add_callback("REJECT", (fnptr_t)&NSM2::NSM2SH::okerror);
  add_callback("VSET",   (fnptr_t)&NSM2::NSM2SH::vset);
  add_callback("VREPLY", (fnptr_t)&NSM2::NSM2SH::vreply);
  return 0;
}
// -- NSM2::NSM2SH::okerror ----------------------------------------------
void
NSM2::NSM2SH::okerror(NSMmsg &msg)
{
  const std::string req = reqname(msg);
  if (msg.len == 0) {
    printf("%s from %s (no additional info)\n", req.c_str(), from());
  } else {
    int dirty = msg.datap[msg.len-1] ? 1 : 0;
    const char *q = 0;
    for (int i=0; i<msg.len && ! dirty; i++) {
      if (msg.datap[i] == 0) {
        if (! q && i < msg.len - 2) q = msg.datap + i + 1;
      } else {
        dirty = ! isprint(msg.datap[i]);
      }
    }
    if (q) {
      printf("%s from %s (%s) - %s\n",
             req.c_str(), from(), msg.datap, dirty ? "(not printable)" : q);
    } else {
      printf("%s from %s - %s\n",
             req.c_str(), from(), dirty ? "(not printable)" : msg.datap);
    }
  }
}
// -- NSM2::NSM2SH::vset -------------------------------------------------
void
NSM2::NSM2SH::vset(NSMmsg &msg)
{
  // check the number of parameters
  if (msg.npar != 6) {
    printf("VSET from %s with npar=%d\n", from(), msg.npar);
    return;
  }

  // check size
  int badsize = 0;
  if (msg.pars[2] + msg.pars[3] + 2 > msg.len) badsize = 1;
  if (xverbose || badsize) {
    printf("VSET from %s\n", from());
    printf("p[0] = %d (%s)\n", msg.pars[0], "getType");
    printf("p[1] = %d (%s)\n", msg.pars[1], "getLength");
    printf("p[2] = %d (%s)\n", msg.pars[2], "getNode.size");
    printf("p[3] = %d (%s)\n", msg.pars[3], "getName.size");
    printf("p[4] = %d (%s)\n", msg.pars[4], "getId");
    printf("p[5] = %d (%s)\n", msg.pars[5], "getRevision");
    printf("len = %d\n", msg.len);
  }
  if (badsize) {
    printf("bad size\n");
    return;
  }

  // data retrieval and storage
  const char *p = msg.datap + msg.pars[2] + 1; // temporary pointer to name
  std::string vnode(msg.datap);
  std::string vname(p);
  p += msg.pars[3] + 1; // move pointer to data
  vtype_t vtyp = (vtype_t)msg.pars[0];
  int vint;
  float vfloat;
  const char *vtext;
  
  printf("VSET from %s ", from()); // no newline
  if (vtyp == V_INT) {
    printf("%s.%s (int) %d\n", msg.datap, S(vname), *(int32_t *)p);
  } else if (vtyp == V_FLOAT) {
    printf("%s.%s (float) %f\n", msg.datap, S(vname), *(float *)p);
  } else if (vtyp == V_TEXT) {
    printf("%s.%s (text) %s (end of text)\n", msg.datap, S(vname), p);
  } else {
    printf("%s.%s (unknown type %d)\n", msg.datap, S(vname), vtyp);
  }

  /* debug code 
  {
    printf("vtyp = %d\n", vtyp);
    p = msg.datap;
    printf("ptr1 = %s\n", p);
    printf("len1 = %d\n", (int)strlen(p));
    p += strlen(p)+1;
    printf("ptr2 = %s\n", p);
    printf("len2 = %d\n", (int)strlen(p));
    p += strlen(p)+1;
    printf("ptr3 = %s\n", p);
    printf("len3 = %d\n", (int)strlen(p));
  }
  */
}
// -- NSM2::NSM2SH::vreply -----------------------------------------------
void
NSM2::NSM2SH::vreply(NSMmsg &msg)
{
  printf("VREPLY from %s\n", from());
}
// -- NSM2::NSM2SH::send_args --------------------------------------------
void
NSM2::NSM2SH::send_args(const std::vector<std::string> &args)
{
  const std::string &req  = args[0];
  const std::string &dest = args[1];
  std::vector<int> pars; // empty
  std::string arg;
  int ac = args.size();
  int isstr = 0;

  // args[i] is considered to be a signed integer and put into pars,
  // until the first non-integer args[i] is found.  A valid integer or
  // not is decided by strtol().  If the first non-integer args[i] is -,
  // it is ignored.  With this, one can pass an integer as a string, or
  // a zero-length string.
  
  for (int i=2; i<ac; i++) {
    if (! isstr) {
      const char *nptr = args[i].c_str();
      char *endptr;
      int val = strtol(nptr, &endptr, 0);
      if (endptr != nptr && *endptr == 0) {
        pars.push_back(val);
        continue;
      }
      
      isstr = 1;
      if (args[i] == "-") continue;
    }
    arg += args[i];
    if (i < ac - 1) arg += " ";
  }

  send(dest, req, pars, isstr ? arg.size() + 1 : 0, isstr ? arg.c_str() : 0);
}
// -- NSM2::NSM2SH::send_vset --------------------------------------------
//
// - daq_slc VSET variables have either pair<node,name> form or just name
// - for the former form, often it is dest == node
void
NSM2::NSM2SH::send_vset(int ac, std::vector<std::string> av)
{
  if (ac < 4) {
    printf("usage: vset <dest> [[<node>].]<name> <value>\n");
    return;
  }

  // space-separated values into one big text value
  for (int i=4; i<ac; i++) {
    av[3] = av[3] + " " + av[i];
  }
    
  // node as av[2] or blank if "-" or same as dest if "."
  int pos = av[2].find(".");
  std::string name = av[2].substr(pos + 1); // pos=-1 if not found
  std::string node;
  if (pos >  0) node = av[2].substr(0, pos);

  // vtyp detection:
  // (int) all digits or 0x<digits>, (float) just one '.', (text) others
  std::string vstr = av[3];
  int vtyp = V_INT;
  int vlen = av[3].size();
  for (int i=0; i<vlen; i++) {
    if (i == 0 && vlen >= 3 && vstr.substr(0, 2) == "0x") {
      i++; // skip 0x
    } else if (i == 0 && vstr[0] == '-') {
      // skip
    } else if (vtyp == V_INT && vstr[i] == '.') {
      vtyp = V_FLOAT;
    } else if (! isdigit(vstr[i])) {
      vtyp = V_TEXT;
      break;
    }
  }

  // removal of double quote
  if (vlen >= 2 && vstr[0] == '"' && vstr[vlen-1] == '"') {
    vlen -= 2;
    vstr = vstr.substr(1, vlen); // double-quoted text value
  }

  // vlen update
  if (vtyp != V_TEXT) vlen = 0; // checked by NSMVHandlerInt::handleSet()

  // parameters to send
  std::vector<int> pars;
  pars.push_back(vtyp);          // [0] type
  pars.push_back(vlen);          // [1] length
  pars.push_back(node.size());   // [2] node size
  pars.push_back(name.size());   // [3] name size
  pars.push_back(0);             // [4] id       (unused)
  pars.push_back((int)time(0));  // [5] time

  // packing node + name + value into len/data
  int datalen = node.size() + name.size() + vlen + 3;
  if (vtyp != V_TEXT) datalen += 4; // for sizeof(int32_t or float)
  char *datap = new char [datalen];
  char *p = datap;
  strcpy(p, S(node));
  p += node.size() + 1;
  strcpy(p, S(name));
  p += name.size() + 1;
  if (vtyp == V_INT) {
    *(int32_t *)p = strtol(S(vstr), 0, 0);
  } else if (vtyp == V_FLOAT) {
    *(float *)p = (float)atof(S(vstr));
  } else {
    strcpy(p, S(vstr));
  }

  // send and free the data pointer
  const std::string &req  = av[0];
  const std::string &dest = av[1];
  send(dest, req, pars, datalen, datap);
  /* debug code
  {
    printf("vtyp = %d\n", vtyp);
    p = datap;
    printf("ptr1 = %s\n", p);
    printf("len1 = %d\n", (int)strlen(p));
    p += strlen(p)+1;
    printf("ptr2 = %s\n", p);
    printf("len2 = %d\n", (int)strlen(p));
    p += strlen(p)+1;
    printf("ptr3 = %s\n", p);
    printf("len3 = %d\n", (int)strlen(p));
  }
  */
  delete datap;
}
// -- main --------------------------------------------------------------
//    main does everything except callback functions
int
main(int argc, char **argv)
{
  const char *program = argv[0];
  const char *mynode = "NSM2SH";
  int myport = 8120;
  int imclient = 0;

  // options
  while (argc > 1 && argv[1][0] == '-') {
    std::string opt(argv[1]);
    if (opt == "-v") {
      xverbose++;
    } else if (opt == "-c") {
      imclient = 1;
    } else if (opt.substr(0, 2) == "-p" && isdigit(opt[2])) {
      myport = atoi(&argv[1][2]);
    } else if (opt == "-p" && argc > 2) {
      myport = atoi(argv[2]);
      argc--, argv++;
    } else {
      myport = 0; // to show usage
      break;
    }
    argc--, argv++;
  }
  if (argc == 2) mynode = argv[1];

  // version
  printf("version %d.%02d\n", VERSION/100, VERSION%100);

  // usage
  if (myport <= 0) usage(program);

  // initialize NSM
  if (xverbose) b2nsm_logging(stdout);
  NSM2::NSM2SH nsm2sh(mynode, myport);
  if (! nsm2sh.ready()) die("%s: nsm2 %s\n", program, nsm2sh.strerror());

  // register callback functions
  nsm2sh.init();

  // client mode, no user input
  if (imclient) {
    nsm2sh.wait(); // never return until error
    die("wait failed");
  }
  
  // readline loop
  char *input = 0;
  std::string prev;
  const char *prompt = "nsm2sh>";

  // for-ever loop
  while (1) {

    fflush(stdout);
#ifdef USE_READLINE
    // command line input using GNU readline
    if (input) free(input);
    if (! (input = readline(prompt)))
      exit(1);
    std::string buf(input);
    if (prev.size() == 0 || *input && buf != prev) {
      add_history(input);
      prev = buf;
    }
#else
    static char str[1024];
    printf("%s", prompt);
    do {
      fgets(str, sizeof(str), stdin);
    } while (! str[0]); /* to cope with EINTR */
    std::string buf(str);
#endif
    // divide command line into ac/av
    std::vector<std::string> av = xgetargs(buf);
    int ac = av.size();
    const std::string &req  = av[0];
    const std::string &dest = av[1];

    // process the request
    if (ac == 0) {
      // do nothing
    } else if (req == "q" || req == "quit") {
      break;
    } else if (req == "wait") {
      float twait0 = (ac > 1) ? atof(av[1].c_str()) : 0;
      float twait = twait0;
      timeval tv0;
      int ret;
      gettimeofday(&tv0, 0);
      while (twait > 0 && (ret = nsm2sh.wait(twait)) > 0) {
        timeval tv;
        gettimeofday(&tv, 0);
        double dt = tv.tv_sec - tv0.tv_sec + (tv.tv_usec - tv0.tv_usec) / 1e6;
        twait = twait0 - dt;
      }
      if (ret < 0) die("wait failed");
    } else if (ac == 1) {
      printf("need destination for request %s\n", S(req));
      continue;
    } else if (req == "vset") {
      nsm2sh.send_vset(ac, av);
    } else {
      nsm2sh.send_args(av);
    }
    
    int ret;
    while ((ret = nsm2sh.wait(0.1)) > 0)
      ; // loop while there are messages to process
    if (ret < 0) die("wait failed");
  }
}

// ----------------------------------------------------------------------
// -- (emacs outline mode setup)
// Local Variables: ***
// mode:outline-minor ***
// outline-regexp:"^\\(#define VERSION\\|// --[+ ]\\)" ***
// End: ***
