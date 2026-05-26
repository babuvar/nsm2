// ----------------------------------------------------------------------
//  client.cc  (b2nsm_wait version of client_sig.cc)
//
//  A simple-minded NSM2 client program which does:
//  - accept START and STOP request
//  - return OK request
//  - allocate a shared memory
//  - update run number and time on a shared memory
//  - periodically send INFO message
// ----------------------------------------------------------------------
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>

#include "belle2nsm.h"
#include "client_data.h"

// -- global variables --------------------------------------------------
struct client_data *datap = 0;  // shared memory

// -- external functions ------------------------------------------------
unsigned int calc_crc32(const char *p, int len);

// -- client_start ------------------------------------------------------
//    callback function for the start request
//
//    this is an example start function just to set a few variables
//    that are needed for run (is_running, run_number, etc)
// ----------------------------------------------------------------------
void
client_start(NSMmsg *msg, NSMcontext *nsmc)
{
  printf("START message received from %s\n",
         b2nsm_nodename(msg->node));

  if (! datap) {
    b2nsm_error(msg, "shared data is not allocated yet");
    return;
  }
  if (datap->is_running) {
    b2nsm_error(msg, "already running");
    return;
  }
  if (msg->npar < 1) {
    b2nsm_error(msg, "run number is missing");
    return;
  }
  datap->is_running = 1;
  datap->run_count++;
  datap->run_number = msg->pars[0];
  for (int i=0; i<4; i++) {
    datap->nodes[i].evt_number = 0;
  }
  datap->evt_total = 0;
  b2nsm_ok(msg, "RUNNING", "run %d started as %dth run",
	 datap->run_number, datap->run_count);
}
// -- client_stop -------------------------------------------------------
//    callback function for the stop request
//
//    this is an example stop function to stop the run started by the
//    start function
// ----------------------------------------------------------------------
void
client_stop(NSMmsg *msg, NSMcontext *nsmc)
{
  printf("STOP message received from %s\n",
         b2nsm_nodename(msg->node));

  if (! datap) {
    b2nsm_error(msg, "shared data is not allocated yet");
    return;
  }
  if (! datap->is_running) {
    b2nsm_error(msg, "not running");
    return;
  }
  b2nsm_ok(msg, "IDLE", "run %d started as %dth run",
	 datap->run_number, datap->run_count);
  datap->is_running = 0;
  datap->run_number = -1;
}
// -- client_data -------------------------------------------------------
//    callback function for the data request
//
//    this is an example code to send a random byte stream and calculate
//    a 32-bit cyclic redundancy check code, then throw it away
// ----------------------------------------------------------------------
void
client_data(NSMmsg *msg, NSMcontext *nsmc)
{
  printf("DATA message received from %s\n",
         b2nsm_nodename(msg->node));

  if (msg->npar < 1) {
    b2nsm_error(msg, "DATA has no crc");
    return;
  }
  
  if (! msg->len || ! msg->datap) {
    b2nsm_error(msg, "DATA has no data");
    return;
  }

  unsigned crc32_given = (unsigned)msg->pars[0];
  unsigned crc32_calc  = calc_crc32(msg->datap, msg->len);

  if (crc32_calc != crc32_given) {
    b2nsm_error(msg, "DATA crc (%08x) does not match with (%08x)",
		crc32_calc, crc32_given);
  } else {
    b2nsm_ok(msg, 0, "DATA received");
  }
}
// -- main --------------------------------------------------------------
//    main does everything except callback functions
// ----------------------------------------------------------------------
int
main(int argc, char **argv)
{
  const char *program  = argv[0];
  const char *nodename = argv[1]; // need to check before using
  const char *datname = nodename;
  const char *fmtname = "client_data";
  int ret;
  
  // ARGV check
  if (argc < 2) {
    printf("usage: %s <nodename>\n", program);
    return 1;
  }

  // debug level
  if (argc > 2 && strncmp(argv[2], "-d", 2) == 0) {
    b2nsm_debuglevel(isdigit(argv[2][2]) ? atoi(&argv[2][2]) : 1);
  }

  // INIT
  if (! b2nsm_init2(nodename, 0, 0, 0, 0)) {
    printf("%s(b2nsm_init): %s\n", program, b2nsm_strerror());
    return 1;
  }
  printf("init done\n");

  // log message to standard output
  b2nsm_logging(stdout);

  // ALLOCATE shared memory
  // (datap has to be allocated before callback registration
  datap = (struct client_data *)
    b2nsm_allocmem(datname, fmtname, client_data_revision, 1);
  if (! datap) {
    printf("%s(allocmem): %s\n", program, b2nsm_strerror());
    return 1;
  }
  
  // REGISTER callback functions
  if (b2nsm_callback("START", client_start) < 0) {
    return 1; /* error message is already printed by b2nsm_logging */
  }
  if (b2nsm_callback("STOP", client_stop) < 0) {
    return 1; /* error message is already printed by b2nsm_logging */
  }
  if (b2nsm_callback("DATA", client_data) < 0) {
    return 1; /* error message is already printed by b2nsm_logging */
  }

  static const char *nodes[] = { "aaa", "bbb", "ccc", "ddd" };
  for (int i=0; i<4; i++) {
    strcpy(datap->nodes[i].nodename, nodes[i]);
  }

  // INFINITE-LOOP
  while (1) {
    int ret;

    // wait for a message for up to 1 second
    ret = b2nsm_wait(1);
    if (ret < 0) {
      printf("%s: wait failure\n", program);
      break;
    } else if (ret == 0) { // timeout
      // and update the shared memory when it is not busy
      if (datap->is_running) {
	datap->nodes[datap->evt_total % 4].evt_number++;
	datap->evt_total++;
      }
    }
  }

  return 0; // never reached
}
// ----------------------------------------------------------------------
// -- (emacs outline mode setup)
// Local Variables: ***
// mode:outline-minor ***
// outline-regexp:"^// --[+ ]" ***
// End: ***
