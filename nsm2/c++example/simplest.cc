// ----------------------------------------------------------------------
//  simplest.cc
//
//  A simplest-minded NSM2 client program which does:
//  - accept START and STOP request
//  - return OK request
//  - allocate a shared memory
//  - update run and event number on a shared memory
//  - periodically send INFO message
//
// -- revision
//  20180827 0.01 first version
// ----------------------------------------------------------------------

#define VERSION 1

// -- includes ----------------------------------------------------------

// C includes
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// C++ includes
#include <string>

// local includes
#include "NSM2Node.h"
#include "simplest_data.h"

// -- NSM2::Client class ------------------------------------------------
namespace NSM2 {
  class SIMPLEST : public Node {
  public:
    // -- constructors
    SIMPLEST()
      : m_datap(0) {}
    SIMPLEST(const SIMPLEST &x)
      : Node(x),
        m_datap(x.m_datap) {}
    SIMPLEST(const std::string &nodename, int port=0)
      : Node(nodename, port),
        m_datap(0) { m_myclass = "SIMPLEST"; }
    
    // -- init function to define callback
    int init();
    
    // functions to access private members
    simplest_data &data() { return *m_datap; }
    
  private:
    // -- callback functions
    void start(NSMmsg &);
    void stop(NSMmsg &);

    // -- pointer to the NSM2 shared data
    simplest_data *m_datap;
  };
}    

// -- NSM2::SIMPLEST::start -----------------------------------------------
void
NSM2::SIMPLEST::start(NSMmsg &msg)
{
  printf("START message received from %s\n", from());
  simplest_data &data = *m_datap;

  if (! m_datap) {
    reply("ERROR", "shared data is not allocated yet");
  } else if (data.is_running) {
    reply("ERROR", "already running");
  } else if (msg.npar < 1) {
    reply("ERROR", "run number is missing");
  } else {
    data.is_running = 1;
    data.run_number = msg.pars[0];
    data.evt_number = 0;
    reply("OK", "run started");
  }
}
// -- NSM2::SIMPLEST::stop ------------------------------------------------
void
NSM2::SIMPLEST::stop(NSMmsg &msg)
{
  printf("STOP message received from %s\n", from());
  simplest_data &data = *m_datap;

  if (! m_datap) {
    reply("ERROR", "shared data is not allocated yet");
  } else if (! data.is_running) {
    reply("ERROR", "not running");
  } else {
    reply("OK", "run %d is stopped", data.run_number);
    data.is_running = 0;
    data.run_number = -1;
  }
}
// -- NSM2::SIMPLEST::init ------------------------------------------------
int
NSM2::SIMPLEST::init()
{
  // dataname is the same as my nodename
  m_datap = (simplest_data *)allocmem(m_mynode, "simplest_data",
                                      simplest_data_revision, 1);
  if (! m_datap) {
    printf("alocmem: %s\n", strerror());
    return -1;
  }
  
  add_callback("START", (fnptr_t)&NSM2::SIMPLEST::start);
  add_callback("STOP",  (fnptr_t)&NSM2::SIMPLEST::stop);
  return 0;
}
// -- main --------------------------------------------------------------
int
main(int argc, char **argv)
{
  const char *program = argv[0];
  
  // argv check
  if (argc < 2) {
    printf("usage: %s <nodename>\n", program);
    return 1;
  }

  // nsm2 initialization
  NSM2::SIMPLEST client(argv[1]);
  if (! client.ready()) {
    printf("%s: nsm2 %s\n", program, client.strerror());
    return 1;
  }
  if (client.init() < 0) {
    return 1;
  }

  // loop forever
  while (1) {
    simplest_data &data = client.data();
    if (data.is_running) {
      data.evt_number++; // "event number" updated every second
    }
    client.wait(1.0); // 1 second sleep if nothing coming in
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
