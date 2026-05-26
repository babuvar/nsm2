// ----------------------------------------------------------------------
//  NSM2Node.h
//
//  NSM2::Node class to wrap NSM2 to be used from a C++ class
//
//  Description:
//    Because of the heavy use of callback functions in NSM2, which
//    does not fit well with C++ classes where member functions are
//    rather volatile, an entry point for the callback function is
//    needed, and then dispatched through an internal table stored
//    as a member variable inside the class.
//
//  (all update histories are kept in NSM2Node.cc)
// ----------------------------------------------------------------------

// -- includes ----------------------------------------------------------

// C includes
#include <stdint.h>
#include <stdarg.h>

// C++ includes
#include <string>
#include <vector>
#include <map>

// local includes
#include "belle2nsm.h"

// -- NSM2::Node class --------------------------------------------------
extern "C" void NSM2Node_entrypoint(NSMmsg *msg, NSMcontext *nsmc);
namespace NSM2 {
  class Node {
  private:
    typedef       std::string str_t;
    typedef const std::string cstr_t;
    typedef       std::vector<int> vec_t;
    typedef const std::vector<int> cvec_t;
    
  public:
    // -- constructors and destructors
    Node() : m_myclass("Node"),
             m_nsmc(0),
             m_errc(0),
             m_logfp(0),
             m_from(0) {}
    Node(const Node &x) : m_myclass(x.m_myclass),
                          m_mynode(x.m_mynode),
                          m_nsmc(x.m_nsmc),
                          m_from(x.m_from),
                          m_errc(x.m_errc),
                          m_reqfunc(x.m_reqfunc),
                          m_reqname(x.m_reqname),
                          m_reqid(x.m_reqid) {}
    Node(cstr_t &nodename, int port=0, int shmkey=0);
    virtual ~Node() {}

    // -- init function to define callback (in derived classes)
    virtual int init() { return 0; }

    // -- functions to access private members
    int ready() { return m_nsmc ? 1 : 0; }
    static void waitbeforedie(int val=1) { m_waitbeforedie = val; }
    const char *from() const { return m_from ? m_from : "(nowhere)"; }
    const char *from(NSMmsg &msg) {
      const char *node = b2nsm_nodename(msg.node);
      if (! node) {
        static char unknown[32];
        sprintf(unknown, "unknown-nodeid=%d", msg.node);
        return unknown;
      }
      return node;
    }
    
    // -- public inline functions for NSM2 interface
    //  - for allocmem, openmem, readmem:
    //      dat as shown in nsminfo2
    //      <fmt>.h to define struct
    //      revision as defined in <fmt>.h
    //      cycle in unit of second and not necessarily be an integer
    //  - no interface for statmem() to be provided, since it is not
    //    a well designed function
    //
    int debuglevel(int d) {
      return b2nsm_debuglevel(d); }
    FILE *logging(FILE *fp, const char *prefix=0) {
      // after nsm2-1999, it can be just "return b2nsm_logging2(fp, prefix)"
      FILE *prev = m_logfp; m_logfp = fp; b2nsm_logging2(fp, prefix);
      return prev; }
    int addincpath(cstr_t path) {
      return b2nsm_addincpath(path.c_str()); }
    int nodeid(cstr_t nodename) {
      return b2nsm_nodeid(nodename.c_str()); }
    const char *nodename(int nodeid) {
      return b2nsm_nodename(nodeid); }
    int nodepid(cstr_t nodename) {
      return b2nsm_nodepid(nodename.c_str()); }
    int reqid(cstr_t reqname) {
      return b2nsm_reqid(reqname.c_str()); }
    void *allocmem(cstr_t dat, cstr_t fmt, int revision, float cycle = 1) {
      return b2nsm_allocmem(dat.c_str(), fmt.c_str(), revision, cycle); }
    void *openmem(cstr_t dat, cstr_t fmt, int revision) {
      return b2nsm_openmem(dat.c_str(), fmt.c_str(), revision); }
    int readmem(void *buf, cstr_t dat, cstr_t fmt, int revision) {
      return b2nsm_readmem(buf, dat.c_str(), fmt.c_str(), revision); }
    int flushmem(const void *ptr, int siz) {
      return b2nsm_flushmem(ptr, siz); }

    // -- public wrap functions for NSM2 interface
    const char *strerror();
    int wait(float sec = -1.0);
    
    // -- send and reply (generic version and inline variants)
    //    (va_list version is a protected function)
    int send(cstr_t &dest, cstr_t &req,
             cvec_t &par, int len=0, const char *data=0);
    int send(cstr_t &d, cstr_t &r, cstr_t &fmt, ...) {
      va_list ap; va_start(ap, fmt); return send(d, r, null_par, ap, fmt); }
    int send(cstr_t &d, cstr_t &r, int a, cstr_t &fmt, ...) {
      vec_t par; par.push_back(a);
      va_list ap; va_start(ap, fmt); return send(d, r, par, ap, fmt); }
    int send(cstr_t &d, cstr_t &r, int a, int b, cstr_t &fmt, ...) {
      vec_t par; par.push_back(a); par.push_back(b);
      va_list ap; va_start(ap, fmt); return send(d, r, par, ap, fmt); }
    int send(cstr_t &d, cstr_t &r) {
      return send(d, r, null_par); }
    int send(cstr_t &d, cstr_t &r, int a) {
      vec_t p; p.push_back(a); return send(d, r, p); }
    int send(cstr_t &d, cstr_t &r, int a, int b) {
      vec_t p; p.push_back(a); p.push_back(b);
      return send(d, r, p); }
    int reply(cstr_t &r, cstr_t &fmt, ...) {
      va_list ap; va_start(ap, fmt);
      return (m_from) ? send(m_from, r, null_par, ap, fmt) : 0; }
    int reply(cstr_t &r) {
      return (m_from) ? send(m_from, r, null_par) : 0; }
    int reply(NSMmsg &m, cstr_t &r, cstr_t &fmt, ...) {
      va_list ap; va_start(ap, fmt);
      const char *node = b2nsm_nodename(m.node);
      return (node) ? send(node, r, null_par, ap, fmt) : 0; }
    int reply(NSMmsg &m, cstr_t &r) {
      const char *node = b2nsm_nodename(m.node);
      return (node) ? send(node, r, null_par) : 0; }
    int reply(NSMmsg &m, cstr_t &r, int a) {
      const char *d = b2nsm_nodename(m.node);
      vec_t p; p.push_back(a); return send(d, r, p); }
    int reply(NSMmsg &m, cstr_t &r, int a, int b) {
      const char *d = b2nsm_nodename(m.node);
      vec_t p; p.push_back(a); p.push_back(b); return send(d, r, p); }
    int reply(NSMmsg &m, cstr_t &r, int n, int32_t *vec) {
      const char *d = b2nsm_nodename(m.node);
      vec_t p; for (int i=0; i<n; i++) p.push_back(vec[i]);
      return send(d, r, p); }
    
    int reply_ok(NSMmsg &m, str_t state, const char *fmt, ...) {
      va_list ap; va_start(ap, fmt);
      return reply_state(m, "OK", state, ap, fmt); }
    int reply_reject(NSMmsg &m, str_t state, const char *fmt, ...) {
      va_list ap; va_start(ap, fmt);
      return reply_state(m, "REJECT", state, ap, fmt); }
    int reply_error(NSMmsg &m, str_t state, const char *fmt, ...) {
      va_list ap; va_start(ap, fmt);
      return reply_state(m, "ERROR", state, ap, fmt); }

    str_t state() { return m_state; }
    str_t state(str_t s) { str_t prev = m_state; m_state = s; return prev; }
    
  protected:
    // -- protected members
    NSMcontext *m_nsmc;
    str_t m_mynode;   // my NSM2 node name
    str_t m_state;    // my state
    const char *m_myclass;  // name of this class (to be overloaded)
    
    typedef void (Node::*fnptr_t)(NSMmsg &);
    std::map<int,fnptr_t> m_reqfunc;
    std::map<int,str_t> m_reqname;
    std::map<str_t,int> m_reqid;
    
    const std::vector<int> null_par;
    
    static void die(const char *fmt, ...);
    int add_callback(const char *reqname, fnptr_t);
    int send(cstr_t &d, cstr_t &r, cvec_t &par, va_list &ap, cstr_t &fmt);
    int reply(cstr_t &r, cvec_t &par, va_list &ap, cstr_t &fmt) {
      return (m_from) ? send(m_from, r, par, ap, fmt) : 0; }
    int reply(NSMmsg &m, cstr_t &r, cvec_t &par, va_list &ap, cstr_t &fmt) {
      const char *node = b2nsm_nodename(m.node);
      return (node) ? send(node, r, par, ap, fmt) : 0; }
    int reply_state(NSMmsg &m, const char *req, str_t &st,
                    va_list &ap, const char *fmt);
    cstr_t reqname(int reqid) { return m_reqname[reqid]; }
    cstr_t reqname(const NSMmsg &msg) { return reqname(msg.req); }
    
  private:
    friend void ::NSM2Node_entrypoint(NSMmsg *msg, NSMcontext *nsmc);
    static void dispatch(NSMmsg *msg, NSMcontext *nsmc);

    FILE *m_logfp; // after nsm2-1999, this is not needed
    const char *m_from;
    static int m_waitbeforedie;
    int m_errc;
  };
}
// ----------------------------------------------------------------------
// -- (emacs outline mode setup)
// Local Variables: ***
// mode:outline-minor ***
// outline-regexp:"// --[+ ]" ***
// End: ***
