// ----------------------------------------------------------------------
//  readdat.cc
//
//  A simple-minded NSM2 client program which does:
//  - open a shared memory data of client dat
//  - periodically printout updated info
//
// -- revision
//  20180731 0.01 first version
//  20180903 0.02 to read simplest_data, too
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
#include "client_data.h"
#include "simplest_data.h"

// -- NSM2::Client class ------------------------------------------------
namespace NSM2 {
  class READDAT : public Node {
  public:
    // -- constructors
    READDAT()
      : m_datap(0) {}
    READDAT(const READDAT &x)
      : Node(x),
        m_datap(x.m_datap) {}
    READDAT(const std::string &nodename, int port=0)
      : Node(nodename, port),
        m_datap(0)  { m_myclass = "READDAT"; }
    
    // -- init function to define callback
    int init(const char *dataname, const std::string datatype);
    
    // functions to access private members
    const client_data &clientdata() {
      return *(const client_data *)m_datap; }
    const simplest_data &simplestdata() {
      return *(const simplest_data *)m_datap; }
    
  private:
    // -- pointer to the NSM2 shared data
    const void *m_datap;
  };
}    

// -- NSM2::READDAT::init ------------------------------------------------
int
NSM2::READDAT::init(const char *dataname, const std::string datatype)
{
  // dataname is the same as my nodename
  if (datatype == "client_data") {
    m_datap = (const void *)openmem(dataname, "client_data",
                                           client_data_revision);
  } else if (datatype == "simplest_data") {
    m_datap = (const void *)openmem(dataname, "simplest_data",
                                           simplest_data_revision);
  }
  if (! m_datap) {
    printf("openmem(%s): %s\n", dataname, strerror());
    return -1;
  }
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
  std::string datatype = "client_data";
  
  // option check
  while (argc > 1 && argv[1][0] == '-') {
    std::string opt(argv[1]);
    if (opt == "-d") {
      debuglevel = 1;
    } else if (opt == "-s") {
      datatype = "simplest_data";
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
  if (argc < 3) {
    printf("usage: %s [-p<port>] [-I<incpath>] [-d] <nodename> <dataname>\n",
           program);
    return 1;
  }

  // nsm2 initialization
  NSM2::READDAT readdat(argv[1], port);
  if (! readdat.ready()) {
    printf("%s: nsm2 %s\n", program, readdat.strerror());
    return 1;
  }
  if (debuglevel) readdat.debuglevel(debuglevel);
  if (incpath)    readdat.addincpath(incpath);
  if (readdat.init(argv[2], datatype) < 0) {
    return 1; // error message inside init()
  }

  // loop forever
  if (datatype == "client_data") {
    while (1) {
      static client_data databuf;
      const client_data &data = readdat.clientdata();
      if (memcmp(&databuf, &data, sizeof(data)) != 0) {
        printf("%s run=%d (total %d) evt=%s:%d/%s:%d/%s:%d/%s:%d (total %d)\n",
               data.is_running ? "RUNNING" : "IDLE",
               data.run_number,
               data.run_count,
               data.nodes[0].nodename,
               data.nodes[0].evt_number,
               data.nodes[1].nodename,
               data.nodes[1].evt_number,
               data.nodes[2].nodename,
               data.nodes[2].evt_number,
               data.nodes[3].nodename,
               data.nodes[3].evt_number,
               data.evt_total);
        
        databuf = data; // update the local copy
      }
      readdat.wait(1);
    }
  } else if (datatype == "simplest_data") {
    while (1) {
      static simplest_data databuf;
      const simplest_data &data = readdat.simplestdata();
      if (memcmp(&databuf, &data, sizeof(data)) != 0) {
        printf("%s run=%d event=%d\n",
               data.is_running ? "RUNNING" : "IDLE",
               data.run_number, data.evt_number);
        databuf = data; // update the local copy
      }
      readdat.wait(1);
    }
  } else {  // should not reach here
    printf("unknown data type %s\n", datatype.c_str());
  }
  return 0;
}
// ----------------------------------------------------------------------
// -- (emacs outline mode setup)
// -- outline-regexp:"^// --[+ ]" 
// Local Variables: ***
// mode:outline-minor ***
// outline-regexp:"^\\(#define VERSION\\|// --[+ ]\\)" ***
// End: ***
