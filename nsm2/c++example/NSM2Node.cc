// ----------------------------------------------------------------------
//  NSM2Node.cc
//
//  2018.0702.1252 0.01 first version
//  2018.0702.1622 0.02 somewhat better error handling
//  2018.0704.0431 0.03 map as non-static member, friend "C" with ::
//  2018.0704.1121 0.04 pointer to non-static members
//  2018.0705.0557 0.05 no more using pointer to this in callback
//  2018.0706.1043 0.06 fix send(d,r,std::string)
//  2018.0706.1155 0.07 wait changed from void to int
//  2018.0709.1053 0.08 nsm2 update to avoid nsmlib_reqid
//  2018.0711.0703 0.09 send returns int instead of void
//  2018.0731.0837 0.10 send/reply with vasprintf
//  2018.0731.1210 0.11 almost all b2nsm functions are implemented
//  2018.0824.0402 0.12 send valist version with par
//  2018.0824.1838 0.13 send null terminated string
//  2019.0422.1523 0.14 switch nsm2_context before b2nsm calls
//  2019.0913.1641 0.15 add: logging()
//  2019.1002.1730 0.16 add: reply_state()
// ----------------------------------------------------------------------

// -- includes ----------------------------------------------------------

// C includes
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// local includes
#include "NSM2Node.h"
#include "belle2nsm.h"

// -- static members ----------------------------------------------------
int NSM2::Node::m_waitbeforedie = 0;

// -- NSM2::Node::Node --------------------------------------------------
//
// Constructor does the NSM2 initialization.  Error handling should be
// done by a calling function, not here.
//
NSM2::Node::Node(cstr_t &nodename, int port, int shmkey)
{
  m_waitbeforedie = 0;
  m_nsmc = b2nsm_init2(nodename.c_str(),
                       0 /* usesig */,
                       0 /* host */,
                       port,
                       shmkey);
  if (m_nsmc) {
    b2nsm_setwrapptr(this);
    m_mynode = nodename;
  }
}
// -- NSM2::Node::die ---------------------------------------------------
//
// This function should be called only when something unexpected
// happens, not by an external condition, but possibly by a coding
// error.  Therefore it is natural to leave necessary information and
// exit the program.  And this should not be called, for example, by
// an error in b2nsm_init2.
//
void // static
NSM2::Node::die(const char *fmt, ...)
{
  if (fmt) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
  }
  while (m_waitbeforedie) sleep(1);
  exit(1);
}
// -- NSM2::Node::dispatch ----------------------------------------------
//
// Actual callback functions are static member functions of the derived
// class object of NSM2::Node.  But even if functions are static, object
// members can be accessible through nsmc->wrapptr object which is a
// pointer to "this" object.
//
// One can use multiple NSM2 networks (i.e. contexts) with static (i.e.
// shared) callback functions, since map to the function is a non-static
// member.
//
void // static
NSM2::Node::dispatch(NSMmsg *msg, NSMcontext *nsmc)
{
  if (! msg)     die("NSM2::Node::dispatch msg == NULL");
  if (! nsmc)    die("NSM2::Node::dispatch nsmc == NULL");
  b2nsm_context(nsmc);
  const void *wrapptr = b2nsm_getwrapptr();
  if (! wrapptr) die("NSM2::Node::dispatch wrapptr == NULL");
  
  NSM2::Node &node = *(NSM2::Node *)wrapptr;
  if (! node.m_reqname.count(msg->req)) {
    die("NSM2::Node::dispatch no reqname for req=%x", msg->req);
    return;
  }
  if (! node.m_reqfunc.count(msg->req)) {
    die("NSM2::Node::dispatch no reqfunc for req=%x", msg->req);
    return;
  }

  // m_from to be used by reply()
  node.m_from = b2nsm_nodename(msg->node);
  (node.*(node.m_reqfunc[msg->req]))(*msg);
  node.m_from = 0;
}
// -- NSM2::Node::wait --------------------------------------------------
//
// With a positive argument, it will just wait for the given interval once.
// With a negative argument, it will wait forever, and actual work will be
// processed in callback functions.
//
int
NSM2::Node::wait(float sec)
{
  if (sec < 0) {
    while (1) {
      int ret = b2nsm_wait(1.0);
      if (ret < 0) return ret;
    }
  } else {
    return b2nsm_wait(sec);
  }
}
// -- NSM2Node_entrypoint -----------------------------------------------
//
// The callback function of a C code has to be extern "C", but the
// rest of the work can be done in a "static" member function.
//
extern "C" void
NSM2Node_entrypoint(NSMmsg *msg, NSMcontext *nsmc)
{
  NSM2::Node::dispatch(msg, nsmc);
}
// -- NSM2::Node::add_callback ------------------------------------------
//
// m_reqfunc is a "map" between reqid which is passed by the NSM2 library
// and the "static" member callback function of a C++ class.
//
// When NSM2::Node is not ready, it returns 0.  But instead of
// checking the return code of this function, it is better to check if
// NSM2::Node is ready before adding multiple callback functions.
//
int
NSM2::Node::add_callback(const char *reqname, fnptr_t reqfunc)
{
  if (! ready()) return 0;
  int reqid;

  // check reqid map to avoid double booking
  if (! m_reqid.count(reqname)) {
    b2nsm_context(m_nsmc);
    b2nsm_callback(reqname, NSM2Node_entrypoint);
    int reqid = b2nsm_reqid(reqname);
    m_reqid[reqname] = reqid;
    m_reqname[reqid] = reqname;
    m_reqfunc[reqid] = reqfunc;
  } else {
    reqid = m_reqid[reqname];
  }
  return reqid;
}
// -- NSM2::Node::strerror ----------------------------------------------
//
// internal error inside NSM::Node is stored in m_errc, since m_nsmc
// object is not accessible from NSM2::Node.  If there is no error inside
// NSM2::Node, the error in nsm2 library will be returned.
//
const char *
NSM2::Node::strerror()
{
  switch (m_errc) {
  case NSMEALLOC: return "malloc";
  }
  b2nsm_context(m_nsmc);
  return b2nsm_strerror();
}

// -- NSM2::Node::send (generic version) --------------------------------
int
NSM2::Node::send(cstr_t &dest, cstr_t &req,
                 cvec_t &par, int len, const char *data)
{
  int32_t p[256];
  for (int i=0; i<par.size(); i++) p[i] = par[i];
  m_errc = 0;
  //printf("send: %s %s np=%d len=%d\n",
  //       dest.c_str(), req.c_str(), (int)par.size(), (int)len);
  b2nsm_context(m_nsmc);
  return b2nsm_sendany(dest.c_str(), req.c_str(), par.size(), p,
                       len, data, m_myclass);
}

// -- NSM2::Node::send (va_list version) --------------------------------
int
NSM2::Node::send(cstr_t &d, cstr_t &r, cvec_t &par, va_list &ap, cstr_t &fmt)
{
  char *p;
  int siz = vasprintf(&p, fmt.c_str(), ap);
  if (siz < 0) return (m_errc = NSMEALLOC);
  int ret = send(d, r, par, siz+1, p); // siz not including '\0'
  free(p);
  return ret;
}

// -- NSM2::Node::reply_state (va_list version) -------------------------
int
NSM2::Node::reply_state(NSMmsg &m, const char *req, str_t &st,
                 va_list &ap, const char *fmt)
{
  char *p = (char *)"";
  int siz = 0;
  
  if (fmt) siz = vasprintf(&p, fmt, ap);
  if (siz < 0) return (m_errc = NSMEALLOC);

  state(st);
  
  int statelen = strlen(st.c_str());
  char *q = (char *)malloc(statelen + siz + 2);
  if (! q) return (m_errc = NSMEALLOC);
  strcpy(q, st.c_str());
  strcpy(q + statelen + 1, p);
  siz += statelen + 1;

  const char *node = b2nsm_nodename(m.node);

  cvec_t par;
  int ret = send(node, req, par, siz+1, q); // siz not including '\0'

  free(q);
  if (fmt) free(p);
  
  return ret;
}

// ----------------------------------------------------------------------
// -- (emacs outline mode setup)
// Local Variables: ***
// mode:outline-minor ***
// outline-regexp:"^// --[+ ]" ***
// End: ***
