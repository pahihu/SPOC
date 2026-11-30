/*{{{  File banner*/
/*@(#)=====================================================*\
||@(#)  Project : GPMIMD ESPRIT P5404
||@(#)  Authors : Mark Debbage, Mark Hill, Denis Nicole and Sean Wykes
||@(#)            University of Southampton
||  
||@(#)    Title : Prototype Source File for generated C
||@(#)   System : Occam 2 C
||@(#)  Version : 1.3
||@(#) Filename : Occam2C.c
||@(#)     Date : 3/4/97
\*@(#)====================================================*/
/*}}}*/

/*{{{  Insert SWITCHES*/
#define BYTES_PER_WORD 8
#define TERMINATE_ON_ERROR
#define CHECK_CONVERSIONS
#define CHECK_ARRAYS
#define CHECK_RANGES
#define NO_DEBUG
#define FASTGOTOS
#define SOURCE LITTLE

/*}}}*/
/*{{{  defines*/
#define DEFAULT_MEMSIZE_IN_INTS 1000
#define OCCAM_MAIN

/*}}}*/
/*{{{  includes*/
#include <stdio.h>
#include <errno.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#endif

#if defined(darwin)||defined(linux)
#include <unistd.h>
#endif

#if  (defined USESIGTIMER) || (defined USE_NONBLOCKING_SOCKETS)
#include <signal.h>
#include <sys/time.h>
#endif

#ifdef USE_NONBLOCKING_SOCKETS
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#ifdef darwin
#include <ulimit.h>
#endif
#ifdef solaris
#include <stropts.h>
#include <sys/file.h>
#include <sys/conf.h>
#endif
#endif

#ifdef CALL_NAG_F90
#include <f90.h>
#endif

#include "Occam2C.h"

#ifdef USE_NONBLOCKING_SOCKETS
  #ifdef solaris
  #define SOCKET_SIGNAL SIGPOLL
  #else
  #define SOCKET_SIGNAL SIGIO
  #endif
#endif
/*}}}*/
/*{{{  Insert HEADER*/
typedef struct SF_P_receive_parallel tSF_P_receive_parallel;
typedef struct SF_P_65 tSF_P_65;
typedef struct SF_P_66 tSF_P_66;
typedef struct SF_P_67 tSF_P_67;
typedef struct SF_P_71 tSF_P_71;
typedef struct SF_P_72 tSF_P_72;
typedef struct SF_P_73 tSF_P_73;
typedef struct SF_P_74 tSF_P_74;
typedef struct SF_P_main_parallel tSF_P_main_parallel;
void P_main_parallel (tSF_P_main_parallel *FP);
struct SF_P_receive_parallel
{
  tHeader _Header;
  void *Chain;
  CHAN *channel_51;
  INT32 *result_52;
};
struct SF_P_65
{
  tHeader _Header;
  tSF_P_67 *Chain;
};
struct SF_P_66
{
  tHeader _Header;
  tSF_P_67 *Chain;
  tSF_P_receive_parallel _C1;
};
struct SF_P_67
{
  tHeader _Header;
  tSF_P_main_parallel *Chain;
  INT i_63;
  tTask _T0;
  tSF_P_65 _C0;
  tTask _T1;
  tSF_P_66 _C2;
};
struct SF_P_71
{
  tHeader _Header;
  tSF_P_main_parallel *Chain;
  INT i_68;
};
struct SF_P_72
{
  tHeader _Header;
  tSF_P_main_parallel *Chain;
};
struct SF_P_73
{
  tHeader _Header;
  tSF_P_main_parallel *Chain;
};
struct SF_P_74
{
  tHeader _Header;
  tSF_P_main_parallel *Chain;
};
struct SF_P_main_parallel
{
  tHeader _Header;
  void *Chain;
  CHAN wires_55_CHAN[4];
  CHAN *wires_55[4];
  INT32 results_56[4];
  INT segments_57[4];
  CHAN first_59_CHAN;
  CHAN *first_59;
  CHAN second_61_CHAN;
  CHAN *second_61;
  INT32 chosen_62;
  union
  {
    struct
    {
      tTask _T2[4];
      tSF_P_67 _C3[4];
    } _S0;
    struct
    {
      tTask _T3[2];
      tSF_P_71 _C4[2];
    } _S1;
    struct
    {
      tTask _T4;
      tSF_P_72 _C5;
      tTask _T5;
      tSF_P_73 _C6;
      tTask _T6;
      tSF_P_74 _C7;
    } _S2;
  } _U0;
};

/*}}}*/

#if (defined GENPROTO) || !(defined LIBRARY_UNIT)
/*{{{  statics*/
#ifdef SPOC_PTHREADS
_Thread_local jmp_buf STOPP_env;
_Thread_local tTask *CURTASK;
#else
jmp_buf STOPP_env;
tTask *QFP[NUM_PRIORITY_LEVELS],*QBP[NUM_PRIORITY_LEVELS],*CURTASK,*QTM;
#ifndef _WIN32
static volatile int TimerEvent = false;
static volatile int SocketEvent = false;
#endif
#ifdef USESIGTIMER
tTimer TIMER;
#endif
#endif
int MAIN_ARGC;
char **MAIN_ARGV;
static int process_count;


/*}}}*/
#endif

#ifdef GENPROTO
/*{{{  seterr*/
void seterr(char *M,int L,char *F) {}
/*}}}*/
/*{{{  struct Prototypes*/
struct Prototypes
{
  char *Proto;
  char *Define;
  int Space;
};
/*}}}*/
/*{{{  static struct Prototypes Table[] =*/
static struct Prototypes Table[] =
{

 {NULL,NULL,0}
} ;
/*}}}*/
/*{{{  int main(int argc, char**argv)*/
int main(int argc, char**argv)
{
  char *name;
  FILE *f;
  int fcnt;
  
  CheckPrimitiveSizes();

  if (argc<2)
  {
    name="parallel.hdr";
    f=fopen(name,"w");
  }
  else
  {
    name = argv[argc-1];
    if (name[0]=='-')
    {
      name = "stdout";
      f=stdout;
    }
    else
    {
      f=fopen(name,"w");
    }
  }
  fcnt=argc-1;
  
  if (f==NULL)
    { fprintf(stderr,"Error - could not open file %s\n",name);exit(-1); }
  else
  {
    int arg;
    int i;
    fprintf(f,"#ifndef __parallel_INCLUDES__\n");
    fprintf(f,"#define __parallel_INCLUDES__\n");
    
    for(arg = 1; arg < fcnt; ++arg)
    {
      FILE *fh = fopen(argv[arg],"r");
      if (fh == NULL) { fprintf(stderr,"Error - could not read file %s\n",name); exit(-1); }
      while(!feof(fh))
      {
	char line[256];

	if (fgets(line,256,fh) == NULL) break;
	if (line[0] == '#')
	  if (strncmp(line,"#define WS",10)!=0) continue;
	fputs(line,f);
      }
      fclose(fh);
    }      
      
    i = 0;
    while (Table[i].Proto!=NULL)
    {
      if (Table[i].Define != NULL)
      {
	fprintf(f,"typedef struct SF_%s tSF_%s;\n",Table[i].Define,Table[i].Define);
	fprintf(f,"#define WS_%s (%d)\n",Table[i].Define,Table[i].Space);
      }
      fprintf(f,"%s\n",Table[i].Proto);
      i++;
    }
    fprintf(f,"#endif\n");

    if (f!=stdout) fclose(f);
  }
  return(0);
}     
/*}}}*/
#endif

#ifndef LIBRARY_UNIT
/*{{{  seterr*/
static void DONE_SETERR() {}

void seterr(char *M,int L,char *F)
{
  if (M!=NULL) fputs(M,stderr);
  fprintf(stderr,MSG_EFROL,L,F);
  DONE_SETERR();
  SETERR_PROCEED;
}
/*}}}*/
/*{{{  DEBUGDONE,MARK_SCHEDULE*/
#ifndef NO_DEBUG
void DEBUGDONE(void) {}
void MARK_SCHEDULE(void) {}
#endif

/*}}}*/
#ifdef _WIN32
static TIMECAPS timer_caps;

static void ReleaseMultimediaTimer(void)
{
  timeEndPeriod(timer_caps.wPeriodMin);
}

static void InitMultimediaTimer(void)
{
  if (timeGetDevCaps(&timer_caps, sizeof(timer_caps)) != TIMERR_NOERROR ||
      timeBeginPeriod(timer_caps.wPeriodMin) != TIMERR_NOERROR)
  {
    fputs("SPOC: could not initialize the Windows multimedia timer\n", stderr);
    exit(1);
  }
  atexit(ReleaseMultimediaTimer);
}
#endif

#ifdef SPOC_PTHREADS
#include "OccamPthreads.c"
#else
/*{{{  timer*/
#ifdef _WIN32
static LARGE_INTEGER timer_frequency;
static LARGE_INTEGER timer_start;

uint64_t WindowsTimerMicros(void)
{
  LARGE_INTEGER counter;
  uint64_t ticks, frequency;

  QueryPerformanceCounter(&counter);
  ticks = counter.QuadPart - timer_start.QuadPart;
  frequency = timer_frequency.QuadPart;
  return (ticks / frequency) * 1000000 + (ticks % frequency) * 1000000 / frequency;
}

static void Init_Timer(void)
{
  InitMultimediaTimer();
  QueryPerformanceFrequency(&timer_frequency);
  QueryPerformanceCounter(&timer_start);
  QTM = NoTask;
}

static void WaitForWindowsTimer(void)
{
  tTimer remaining = (tTimer)((uintptr_t)QTM->comms.timer.time -
                             (uintptr_t)TimerQueueNow());
  uint64_t milliseconds;
  UINT delay;
  HANDLE event;

  if (remaining < 0)
    return;

  /* Wait past the deadline and check the microsecond clock again on wakeup. */
  milliseconds = (uint64_t)remaining / 1000 + 1;
  if (milliseconds < timer_caps.wPeriodMin)
    milliseconds = timer_caps.wPeriodMin;
  if (milliseconds > timer_caps.wPeriodMax)
    milliseconds = timer_caps.wPeriodMax;
  delay = (UINT)milliseconds;
  event = CreateEventW(NULL, FALSE, FALSE, NULL);
  if (event != NULL)
  {
    MMRESULT timer = timeSetEvent(delay, timer_caps.wPeriodMin, (LPTIMECALLBACK)event,
                                 0, TIME_ONESHOT | TIME_CALLBACK_EVENT_SET);
    if (timer != 0)
    {
      DWORD result = WaitForSingleObject(event, INFINITE);
      timeKillEvent(timer);
      CloseHandle(event);
      if (result == WAIT_OBJECT_0)
        return;
    }
    else
      CloseHandle(event);
  }
  Sleep(delay);
}
#elif defined(USESIGTIMER)
static struct timeval tv_start;
/*{{{  static void TimerSignalHandler(int sig)*/
static void TimerSignalHandler(int sig)
{
  switch(sig)
  {
    case SIGALRM:
      {
	struct timeval tv;
	tTask *task;

	gettimeofday(&tv,NULL);
	TIMER = ((tv.tv_usec - tv_start.tv_usec)>>6) + (1000000>>6) * (tv.tv_sec - tv_start.tv_sec);
	if (QTM != NoTask && AFTER(TIMER,QTM->comms.timer.time))
	  TimerEvent = true;
      }
      break;

    default:
      fprintf(stderr,"Error - Caught signal %d - Exiting\n",sig);
      fflush(stderr);
      exit(20);
  }
}
/*}}}*/
/*{{{  static void Init_Timer()*/
static void Init_Timer()
{
  struct itimerval itv;
#ifndef solaris
  struct sigaction sa;
#endif

  TIMER = 0;
  gettimeofday(&tv_start,NULL);
  TimerSignalHandler(SIGALRM);
  
#ifndef solaris
  memset((char*)&sa,0,sizeof(sa));
  sa.sa_handler = TimerSignalHandler;

#ifdef SA_RESTART
  sa.sa_flags = SA_RESTART;
#endif

  sigaction(SIGALRM,&sa,NULL);
#else
  sigset(SIGALRM,TimerSignalHandler);
#endif

  itv.it_interval.tv_usec = 1000;
  itv.it_interval.tv_sec = 0;
     
  itv.it_value.tv_usec = 1;
  itv.it_value.tv_sec = 0;

  if (setitimer(ITIMER_REAL,&itv,NULL)) 
    fprintf(stderr,"Error - setitimer failed\n");

  QTM = NoTask;
  TimerEvent = false;
}

/*}}}*/

#else
static void Init_Timer() { (void)clock(); TimerEvent = false; }
#endif
/*}}}*/
/*{{{  sockets*/
#ifdef USE_NONBLOCKING_SOCKETS
static int io_limit;
static struct timeval io_zerotime;

static int    io_socket;
static tTask *io_task = NoTask;

/*{{{  void SocketHandler (int sig)*/
void SocketHandler (int sig)
{
  switch (sig)
  {
    case SOCKET_SIGNAL:
    {
      #ifdef MD_DEBUG
      fprintf(stderr,"Caught signal %d\n",sig);
      #endif
      
      SocketEvent = true;
      
      #ifdef solaris
      signal (SOCKET_SIGNAL, SocketHandler);
      #endif
      
      break;
    }
    default:
      fprintf(stderr,"Error - Caught unexpected signal %d - exiting\n",sig);
      fflush(stderr);
      exit(20);
  }  
}
/*}}}*/
 
/*{{{  void WaitSocket (int socket)*/
void WaitSocket (int socket)
{
  fd_set io_set;

  io_socket = socket;

  FD_ZERO (&io_set);
  FD_SET  (socket,&io_set);
  
  errno = 0;
  while (select (io_limit, &io_set, NULL, NULL, &io_zerotime) < 0)
    if (errno != EINTR)
    {
      fprintf(stderr, "Error - Socket select failed\n");
      exit(-1);
    }
    else
      errno = 0;
  
  if (!FD_ISSET(socket,&io_set))
  {
    if (io_task == NoTask)
      io_task = CURTASK;
    else
    {
      fprintf(stderr, "Error - Implementation restriction, only one signaling socket\n");
      exit(-1);
    }
    DeSchedule(TSOCK_p);
  }
}
/*}}}*/

/*{{{  void EnableSocket (int socket)*/
void EnableSocket (int socket)
{
  errno = 0;
  
  #ifdef solaris
  if (ioctl(socket,I_SETSIG,S_RDNORM) < 0)
  {
    fprintf(stderr,"Error - could not set signal handler for socket (errno %d)\n",errno);
    exit(-1);
  }
  #else
  if (fcntl(socket, F_SETOWN, getpid()) < 0)
  {
    fprintf(stderr,"Error - could not set owner on socket (errno %d)\n",errno);
    exit(-1);
  }
  if (fcntl(socket, F_SETFL, FASYNC)    < 0)
  {
    fprintf(stderr,"Error - could not set asynchronous socket (errno %d)\n",errno);
    exit(-1);
  }
  #endif
}
/*}}}*/

/*{{{  void DisableSocket (int socket)*/
void DisableSocket (int socket)
{
  #ifdef sun4
  if (fcntl(socket, F_SETFL, FSYNC) < 0)
  {
    fprintf(stderr,"Error - could not set synchronous socket\n");
    exit(-1);
  }
  #endif
  #if defined(linux)||defined(darwin)
  if (fcntl(socket, F_SETFL, FASYNC) < 0)
  {
    fprintf(stderr,"Error - could not set synchronous socket\n");
    exit(-1);
  }
  #endif
}
/*}}}*/

/*{{{  void ServeSocket (void)*/
void ServeSocket (void)
{
  fd_set io_set;
  int res;

  /* In the general case there's a timing hazard here since a new signal
     could arrive and we can lose it. Really need test-and-set or a
     semaphore. For hostio, however, there's only ever one outstanding 
     communication and this thread is serving it. Hence, no problem here. */

  SocketEvent = false; 

  FD_ZERO (&io_set);
  FD_SET  (io_socket,&io_set);
  
  errno = 0;
  while ((res = select (io_limit, &io_set, NULL, NULL, &io_zerotime)) < 0)
    if (errno != EINTR)
    {
      fprintf(stderr, "Error - Socket select failed\n");
      exit(-1);
    }
    else
      errno = 0;
      
  if (res == 0)
  {
    /*fprintf(stderr,"Could not locate socket signal source, ignoring select\n");*/
    return;
  }
  
  if (!FD_ISSET(io_socket,&io_set))
  {
    fprintf(stderr,"Error - socket is not ready\n");
    exit(-1);
  }

  if (io_task != NoTask)
  {
    ReSchedule(io_task);
    io_task = NoTask;
  }
}
/*}}}*/

/*{{{  void Init_Sockets()*/
void Init_Sockets()
{
  #ifdef darwin
  struct rlimit rl;
  if (getrlimit(RLIMIT_NOFILE, &rl) < 0)
  {
    fprintf(stderr,"Error - getrlimit failed (%s).\n", strerror(errno));
    return 1;
  }
  io_limit = rl.rlim_cur;
  #else
  io_limit = ulimit (4,0);
  #endif

  timerclear (&io_zerotime);

  signal (SOCKET_SIGNAL, SocketHandler);
  #if defined(linux)||defined(darwin)
  {
    struct sigaction action;
    sigaction(SIGIO,NULL,&action);
    action.sa_flags = (action.sa_flags & (~SA_RESETHAND));
    sigaction(SIGIO,&action,NULL);
  }
  #endif
}
/*}}}*/
#else
void WaitSocket (int socket)
{ 
  fprintf(stderr, "Error - No SIGSOCKETS\n"); 
}
#endif
/*}}}*/

/*{{{  static void Init_Scheduler()*/
static void Init_Scheduler()
{
  int i;

  for(i = 0; i < NUM_PRIORITY_LEVELS; ++i)
    QFP[i] = QBP[i] = NoTask;

  CURTASK = NoTask;

  Init_Timer();

  #ifdef USE_NONBLOCKING_SOCKETS
  Init_Sockets();  
  #endif
}
/*}}}*/
/*{{{  static void Scheduler()*/
static void Scheduler()
{
  if (setjmp(STOPP_env)) DeSchedule(0);
  
#ifdef _WIN32
  while (CURTASK != NoTask || QTM != NoTask)
#else
  while(CURTASK != NoTask || TimerEvent || SocketEvent)
#endif
  {
    int pri;

#ifdef _WIN32
    if (QTM != NoTask)
    {
      tTimer now = TimerQueueNow();
      while (QTM != NoTask && AFTER(now, QTM->comms.timer.time))
      {
        if (QTM->AltMode == Waiting_p) QTM->AltMode = TReady_p;
        ReSchedule(QTM);
      }
    }
#elif defined(USESIGTIMER)
    /*{{{  if (TimerEvent)*/
    if (TimerEvent)
    {
    #ifdef DEBUG
	fprintf(stderr,"Timer = %d\n",TIMER);
    #endif
      TimerEvent = false;
      while(QTM != NoTask && AFTER(TIMER,QTM->comms.timer.time))
      {
    #ifdef DEBUG
	{  
	  tTask *task = QTM;
    
	  fprintf(stderr,"Timer Queue contains:");
	  if (task == NoTask) fprintf(stderr,"No Tasks");
	  else while(task != NoTask) { fprintf(stderr,"%d(%d) ",task->TaskId,task->comms.timer.time); task = task->Next; }
	  fprintf(stderr,"\n");
	}  
    #endif
	if (QTM->AltMode == Waiting_p) QTM->AltMode = TReady_p;
	ReSchedule(QTM);
      }
    }
    /*}}}*/
#endif

#ifdef USE_NONBLOCKING_SOCKETS
    if (SocketEvent)
      ServeSocket();
#endif

    for(pri = 0; pri < NUM_PRIORITY_LEVELS; ++pri)
    {
#ifdef DEBUG
  {
    tTask *task = QFP[pri];
    fprintf(stderr,"Task Queue %d contains:",pri);
    if (task == NoTask) fprintf(stderr,"No Tasks");
    else while(task != NoTask) { fprintf(stderr,"%d ",task->TaskId); task = task->Next; }
    fprintf(stderr,"\n");
  }
#endif

      if ((CURTASK=QFP[pri]) != NoTask)
      {
	/*{{{  #ifdef SHOWTASKING*/
	#ifdef SHOWTASKING
		fprintf(stderr,"Scheduler - Current task is %c%d (%s) IP=%d\n",(CURTASK->TaskPriority)?'L':'H',CURTASK->TaskId,((tHeader *)CURTASK->FP)->ProcName,((tHeader *)CURTASK->FP)->IP); fflush(stderr); 
	#endif
	/*}}}*/
	/*{{{  #ifndef NO_DEBUG*/
	#ifndef NO_DEBUG
	MARK_SCHEDULE() ;
	#endif
	/*}}}*/
	CURTASK->Func (CURTASK->FP);
	break;
      }
    }

    /*{{{  catch any signals*/
    #if defined(_WIN32)
        if (CURTASK == NoTask && QTM != NoTask)
          WaitForWindowsTimer();
    #elif (defined USESIGTIMER && defined USE_NONBLOCKING_SOCKETS)
	if (CURTASK == NoTask && (QTM != NoTask || io_task != NoTask))
	  while(!TimerEvent && !SocketEvent)
	    pause();
    #else
      #if (defined USESIGTIMER)
	  if (CURTASK == NoTask && QTM != NoTask)
	    while(!TimerEvent)
	      pause();
      #endif
      
      #if (defined USE_NONBLOCKING_SOCKETS)
	  if (CURTASK == NoTask && io_task != NoTask)
	    while(!SocketEvent)
	      pause();
      #endif
    #endif
    /*}}}*/

  }

#ifdef DEBUG
  fprintf(stderr,"Scheduling Queue empty\n");
#endif
}

/*}}}*/
/*{{{  void Start_Process(register tTask *task, register tFuncPtr Func, register void *FP, register char *name,int Priority)*/
void Start_Process(register tTask *task, register tFuncPtr Func, register void *FP, register char *name,int Priority)
{
  static int NextTaskId = 0;
  process_count++;
  
  task->FP = FP;
  task->Func = Func;
  task->state = EXEC_p;
  task->name = name;
  task->Parent = CURTASK;
  task->Children = 0;
  task->Next = NoTask;
  task->AltMode = NotAlting_p;
  task->TaskId = NextTaskId++;
  task->TaskPriority = (CURTASK != NoTask && CURTASK->TaskPriority == HighPriority) ? HighPriority : Priority;
  ((tHeader *)FP)->ProcName = name;
  
  if (Priority < 0 || Priority >= NUM_PRIORITY_LEVELS) SETERR(MSG_PRI);
  
  if (QFP[task->TaskPriority])
    QBP[task->TaskPriority]->Next = task;
  else
    QFP[task->TaskPriority] = task;

  QBP[task->TaskPriority] = task;

  if (CURTASK != NoTask) CURTASK->Children++;
  else CURTASK = task;
  
#ifdef SHOWTASKING
  fprintf(stderr,"  New Task %c%d (%s) FP=%x\n",(task->TaskPriority)?'L':'H',task->TaskId,name,FP);
#endif
}
/*}}}*/
/*{{{  void Start_Placed(register tTask *task, register tFuncPtr Func, register void *FP, register char *name,int Priority)*/
void Start_Placed(register tTask *task, register tFuncPtr Func, register void *FP, register char *name,int Processor)
{
  static int NextTaskId = 0;
  process_count++;

  task->FP = FP;
  task->Func = Func;
  task->state = EXEC_p;
  task->name = name;
  task->Parent = CURTASK;
  task->Children = 0;
  task->Next = NoTask;
  task->AltMode = NotAlting_p;
  task->TaskId = NextTaskId++;
  task->TaskPriority = LowPriority;

  ((tHeader *)FP)->ProcName = name;

  SETERR("PLACED PAR is not supported in this implementation");

  if (QFP[task->TaskPriority])
    QBP[task->TaskPriority]->Next = task;
  else
    QFP[task->TaskPriority] = task;

  QBP[task->TaskPriority] = task;

  if (CURTASK != NoTask) CURTASK->Children++;
  else CURTASK = task;
  
#ifdef SHOWTASKING
  fprintf(stderr,"  New Task %c%d (%s) FP=%x\n",(task->TaskPriority)?'L':'H',task->TaskId,name,FP);
#endif
}
/*}}}*/
/*{{{  void End_Process()*/
void End_Process()
{
  register tTask *task = CURTASK;
  process_count--;
    
  QFP[task->TaskPriority] = task->Next;
  if (QFP[task->TaskPriority] == NoTask) QBP[task->TaskPriority] = NoTask;
  task->Next = NoTask;
  if (task->Parent)
  {
    if (--(task->Parent->Children) == 0) ReSchedule(task->Parent);
  }
}
/*}}}*/

#endif /* SPOC_PTHREADS */

/*{{{  SPOC iserver definitions*/
#ifdef USE_SPOC_ISERVER
extern int CocoPops;
#include "spserver.hdr"

struct SF_P_spoc_iserver_spserver
{
  tHeader _Header;
  void *Chain;
  CHAN *Param0;
  CHAN *Param1;
  char WS[WS_P_spoc_iserver_spserver];
};

typedef struct
{
  tHeader _Header;
  void *Chain;
  CHAN *fs;
  CHAN *ts;
  tSF_P_spoc_iserver_spserver spserver;
} tSF_P_spoc_iserver_caller;

static tSF_P_spoc_iserver_caller spoc_iserver_data;
static tTask spoc_iserver_task;

static tFuncPtr P_spoc_iserver_caller (tSF_P_spoc_iserver_caller *FP)
{
  while(true)
  {
    switch(FP->_Header.IP)
    {
      case  0:
		FP->spserver.Param0=FP->fs;
		FP->spserver.Param1=FP->ts;
		FP->spserver.Chain = NULL;
		CALL(P_spoc_iserver_spserver,&FP->spserver,1,"P_spoc_iserver_spserver");
      case  1:
		ENDP();
    }
  }
}
#endif
/*}}}*/
/*{{{  SPOC aserver definitions*/
#ifdef USE_SPOC_ASERVER
#include "spserver.hdr"

struct SF_P_spoc_aserver_spserver
{
  tHeader _Header;
  void *Chain;
  CHAN *Param0;
  CHAN *Param1;
  char WS[WS_P_spoc_aserver_spserver];
};

typedef struct
{
  tHeader _Header;
  void *Chain;
  CHAN *fs;
  CHAN *ts;
  tSF_P_spoc_aserver_spserver spserver;
} tSF_P_spoc_aserver_caller;

static tSF_P_spoc_aserver_caller spoc_aserver_data;
static tTask spoc_aserver_task;

static tFuncPtr P_spoc_aserver_caller (tSF_P_spoc_aserver_caller *FP)
{
  while(true)
  {
    switch(FP->_Header.IP)
    {
      case  0:
		FP->spserver.Param0=FP->fs;
		FP->spserver.Param1=FP->ts;
		FP->spserver.Chain = NULL;
		CALL(P_spoc_aserver_spserver,&FP->spserver,1,"P_spoc_aserver_spserver");
      case  1:
		ENDP();
    }
  }
}
#endif
/*}}}*/

/*{{{  int main(int argc, char **argv)*/
int main(int argc, char **argv)
{
  void *FP=NULL;
  tSF_P_main_parallel *MAINFP=(tSF_P_main_parallel *)malloc(sizeof(tSF_P_main_parallel));
  tTask main_t;
  INT32 mem_size = (argc>1 && atoi(argv[1])>0)?atoi(argv[1]):DEFAULT_MEMSIZE_IN_INTS;
  INT *mem=(INT*)malloc(mem_size*sizeof(INT));
  CHAN fs,ts;
  
  if (MAINFP==NULL)
  {
    fprintf(stderr,"Error - Malloc of %lu bytes for occam workspace failed\n",sizeof(tSF_P_main_parallel));
    exit(-1);
  }
  if (mem_size>0 && mem==NULL)
  {
    fprintf(stderr,"Error - Malloc of %d INTs for occam memory array failed\n",mem_size);
    exit(-1);
  }
  (void) clock();
  MAIN_ARGC = argc ;
  MAIN_ARGV = argv ;
  process_count = 0;
 
  CheckPrimitiveSizes();
  INITCH(&fs);
  INITCH(&ts);
  Init_Scheduler();
  

  STARTP(&main_t,P_main_parallel,MAINFP,"P_main_parallel",LowPriority);

  /*{{{  #ifdef USE_SPOC_ISERVER*/
  #ifdef USE_SPOC_ISERVER
  #ifdef SHOWTASKING
  CocoPops=true;
  #endif
  spoc_iserver_data.fs = &fs;
  spoc_iserver_data.ts = &ts;
  CURTASK = NoTask;  /* needed because don't want this a child of main_t */
  STARTP(&spoc_iserver_task, P_spoc_iserver_caller, &spoc_iserver_data, "P_spoc_iserver_spserver",LowPriority);
  #endif
  /*}}}*/
  /*{{{  #ifdef USE_SPOC_ASERVER*/
  #ifdef USE_SPOC_ASERVER
  spoc_aserver_data.fs = &fs;
  spoc_aserver_data.ts = &ts;
  CURTASK = NoTask;  /* needed because don't want this a child of main_t */
  STARTP(&spoc_aserver_task, P_spoc_aserver_caller, &spoc_aserver_data, "P_spoc_aserver_spserver",LowPriority);
  #endif
  /*}}}*/
/*{{{  #ifdef CALL_NAG_F90*/
#ifdef CALL_NAG_F90
  f90_init(argc,argv);
#endif
/*}}}*/
  
  Scheduler();

/*{{{  #ifdef CALL_NAG_F90*/
#ifdef CALL_NAG_F90
  f90_finish(0);
#endif
/*}}}*/
  if (process_count == 0)
    return 0;
  else
  {
    fprintf(stderr,"Deadlock: %d stopped process%s.\n", process_count,(process_count>1)?"es":"");
    return 1;
  }
}     
/*}}}*/
#endif

#ifndef GENPROTO
/*{{{  Insert DEBUG*/

/*}}}*/
/*{{{  Insert CODE*/
void P_receive_parallel (tSF_P_receive_parallel *FP)
#line    1 "parallel.occ"
{
#line    1 "parallel.occ"
  while(true)
#line    1 "parallel.occ"
  {
#line    1 "parallel.occ"
    switch(FP->_Header.IP)
#line    1 "parallel.occ"
    {
#line    1 "parallel.occ"
      CASE(0):  
#line    2 "parallel.occ"
        INPUT4(FP->channel_51,FP->result_52,1);
#line    2 "parallel.occ"
      CASE(1):  
#line    2 "parallel.occ"
        RETURN();
#line    2 "parallel.occ"
      default: SETERR(MSG_IP);
#line    2 "parallel.occ"
    }
#line    2 "parallel.occ"
  }
#line    2 "parallel.occ"
}

#line   13 "parallel.occ"
static void P_65 (tSF_P_65 *FP)
#line   13 "parallel.occ"
{
#line   13 "parallel.occ"
  while(true)
#line   13 "parallel.occ"
  {
#line   13 "parallel.occ"
    switch(FP->_Header.IP)
#line   13 "parallel.occ"
    {
#line   13 "parallel.occ"
      CASE(0):  
#line   14 "parallel.occ"
        FP->_Header.Temp.VINT32 = (INT32INT(FP->Chain->i_63) + 10);
#line   14 "parallel.occ"
        OUTPUT4(*((CHAN**)(((BYTE*)FP->Chain->Chain->wires_55)+(FP->Chain->i_63*sizeof(CHAN *)))),&FP->_Header.Temp.VINT32,1);
#line   14 "parallel.occ"
      CASE(1):  
#line   14 "parallel.occ"
        ENDP();
#line   14 "parallel.occ"
      default: SETERR(MSG_IP);
#line   14 "parallel.occ"
    }
#line   14 "parallel.occ"
  }
#line   14 "parallel.occ"
}

#line   13 "parallel.occ"
static void P_66 (tSF_P_66 *FP)
#line   13 "parallel.occ"
{
#line   13 "parallel.occ"
  while(true)
#line   13 "parallel.occ"
  {
#line   13 "parallel.occ"
    switch(FP->_Header.IP)
#line   13 "parallel.occ"
    {
#line   13 "parallel.occ"
      CASE(0):  
#line   15 "parallel.occ"
        FP->_C1.channel_51=*((CHAN**)(((BYTE*)FP->Chain->Chain->wires_55)+(FP->Chain->i_63*sizeof(CHAN *))));
#line   15 "parallel.occ"
        FP->_C1.result_52=((INT32*)(((BYTE*)FP->Chain->Chain->results_56)+(FP->Chain->i_63*sizeof(INT32))));
#line   15 "parallel.occ"
        FP->_C1.Chain = NULL;
#line   15 "parallel.occ"
        CALL(P_receive_parallel,&FP->_C1,1,"P_receive_parallel");
#line   15 "parallel.occ"
      CASE(1):  
#line   15 "parallel.occ"
        ENDP();
#line   15 "parallel.occ"
      default: SETERR(MSG_IP);
#line   15 "parallel.occ"
    }
#line   15 "parallel.occ"
  }
#line   15 "parallel.occ"
}

#line   12 "parallel.occ"
static void P_67 (tSF_P_67 *FP)
#line   12 "parallel.occ"
{
#line   12 "parallel.occ"
  while(true)
#line   12 "parallel.occ"
  {
#line   12 "parallel.occ"
    switch(FP->_Header.IP)
#line   12 "parallel.occ"
    {
#line   12 "parallel.occ"
      CASE(0):  
#line   13 "parallel.occ"
        STARTP(&FP->_T0,P_65,&FP->_C0,"P_65",1);
#line   13 "parallel.occ"
        STARTP(&FP->_T1,P_66,&FP->_C2,"P_66",1);
#line   13 "parallel.occ"
        WAITP(1);
#line   13 "parallel.occ"
      CASE(1):  
#line   13 "parallel.occ"
        ENDP();
#line   13 "parallel.occ"
      default: SETERR(MSG_IP);
#line   13 "parallel.occ"
    }
#line   13 "parallel.occ"
  }
#line   13 "parallel.occ"
}

#line   16 "parallel.occ"
static void P_71 (tSF_P_71 *FP)
#line   16 "parallel.occ"
{
#line   17 "parallel.occ"
  {
#line   17 "parallel.occ"
    INT _V0_70[2];
#line   17 "parallel.occ"
    _V0_70[0] = FP->i_68;
#line   17 "parallel.occ"
    _V0_70[1] = (FP->i_68 + 10);
#line   17 "parallel.occ"
    ASSIGN(((INT*)(((BYTE*)FP->Chain->segments_57)+(((2 * FP->i_68))*sizeof(INT)))),_V0_70,(2*sizeof(INT))); 
#line   17 "parallel.occ"
  }
#line   17 "parallel.occ"
  ENDP();
#line   17 "parallel.occ"
}

#line   18 "parallel.occ"
static void P_72 (tSF_P_72 *FP)
#line   18 "parallel.occ"
{
#line   18 "parallel.occ"
  while(true)
#line   18 "parallel.occ"
  {
#line   18 "parallel.occ"
    switch(FP->_Header.IP)
#line   18 "parallel.occ"
    {
#line   18 "parallel.occ"
      CASE(0):  
#line   19 "parallel.occ"
        FP->_Header.Temp.VINT32 = 9;
#line   19 "parallel.occ"
        OUTPUT4(FP->Chain->first_59,&FP->_Header.Temp.VINT32,1);
#line   19 "parallel.occ"
      CASE(1):  
#line   19 "parallel.occ"
        ENDP();
#line   19 "parallel.occ"
      default: SETERR(MSG_IP);
#line   19 "parallel.occ"
    }
#line   19 "parallel.occ"
  }
#line   19 "parallel.occ"
}

#line   18 "parallel.occ"
static void P_73 (tSF_P_73 *FP)
#line   18 "parallel.occ"
{
#line   18 "parallel.occ"
  while(true)
#line   18 "parallel.occ"
  {
#line   18 "parallel.occ"
    switch(FP->_Header.IP)
#line   18 "parallel.occ"
    {
#line   18 "parallel.occ"
      CASE(0):  
#line   20 "parallel.occ"
        FP->_Header.Temp.VINT32 = 8;
#line   20 "parallel.occ"
        OUTPUT4(FP->Chain->second_61,&FP->_Header.Temp.VINT32,1);
#line   20 "parallel.occ"
      CASE(1):  
#line   20 "parallel.occ"
        ENDP();
#line   20 "parallel.occ"
      default: SETERR(MSG_IP);
#line   20 "parallel.occ"
    }
#line   20 "parallel.occ"
  }
#line   20 "parallel.occ"
}

#line   18 "parallel.occ"
static void P_74 (tSF_P_74 *FP)
#line   18 "parallel.occ"
{
#line   18 "parallel.occ"
  while(true)
#line   18 "parallel.occ"
  {
#line   18 "parallel.occ"
    switch(FP->_Header.IP)
#line   18 "parallel.occ"
    {
#line   18 "parallel.occ"
      CASE(0):  
#line   22 "parallel.occ"
        ALT();
#line   22 "parallel.occ"
        ENBC(true,FP->Chain->first_59);
#line   22 "parallel.occ"
        ENBC(true,FP->Chain->second_61);
#line   22 "parallel.occ"
        ALTWT(1);
#line   22 "parallel.occ"
      CASE(1):  
#line   22 "parallel.occ"
        {
#line   22 "parallel.occ"
          BOOL TMP = false;
#line   22 "parallel.occ"
          TMP |= DISC(2,true,FP->Chain->first_59);
#line   22 "parallel.occ"
          TMP |= DISC(3,true,FP->Chain->second_61);
#line   22 "parallel.occ"
        }
#line   22 "parallel.occ"
        ALTEND();
#line   22 "parallel.occ"
      CASE(2):  
#line   22 "parallel.occ"
        INPUT4(FP->Chain->first_59,&FP->Chain->chosen_62,5);
#line   22 "parallel.occ"
      CASE(5):  
#line   25 "parallel.occ"
        if (!(FP->Chain->chosen_62 == 9)) GOTO(7);
#line   26 "parallel.occ"
        INPUT4(FP->Chain->second_61,&FP->Chain->chosen_62,8);
#line   26 "parallel.occ"
      CASE(8):  
#line   26 "parallel.occ"
        GOTO(6);
#line   26 "parallel.occ"
      CASE(7):  
#line   27 "parallel.occ"
        if (!true) GOTO(9);
#line   28 "parallel.occ"
        SETERR(MSG_STOP);
#line   28 "parallel.occ"
        GOTO(6);
#line   28 "parallel.occ"
      CASE(9):  
#line   28 "parallel.occ"
        SETERR(MSG_IF);
#line   28 "parallel.occ"
      CASE(6):  
#line   28 "parallel.occ"
        GOTO(4);
#line   28 "parallel.occ"
      CASE(3):  
#line   28 "parallel.occ"
        INPUT4(FP->Chain->second_61,&FP->Chain->chosen_62,10);
#line   28 "parallel.occ"
      CASE(10):  
#line   31 "parallel.occ"
        if (!(FP->Chain->chosen_62 == 8)) GOTO(12);
#line   32 "parallel.occ"
        INPUT4(FP->Chain->first_59,&FP->Chain->chosen_62,13);
#line   32 "parallel.occ"
      CASE(13):  
#line   32 "parallel.occ"
        GOTO(11);
#line   32 "parallel.occ"
      CASE(12):  
#line   33 "parallel.occ"
        if (!true) GOTO(14);
#line   34 "parallel.occ"
        SETERR(MSG_STOP);
#line   34 "parallel.occ"
        GOTO(11);
#line   34 "parallel.occ"
      CASE(14):  
#line   34 "parallel.occ"
        SETERR(MSG_IF);
#line   34 "parallel.occ"
      CASE(11):  
#line   34 "parallel.occ"
        GOTO(4);
#line   34 "parallel.occ"
      CASE(4):  
#line   34 "parallel.occ"
        ENDP();
#line   34 "parallel.occ"
      default: SETERR(MSG_IP);
#line   34 "parallel.occ"
    }
#line   34 "parallel.occ"
  }
#line   34 "parallel.occ"
}

#line    5 "parallel.occ"
void P_main_parallel (tSF_P_main_parallel *FP)
#line    5 "parallel.occ"
{
#line    5 "parallel.occ"
  while(true)
#line    5 "parallel.occ"
  {
#line    5 "parallel.occ"
    switch(FP->_Header.IP)
#line    5 "parallel.occ"
    {
#line    5 "parallel.occ"
      CASE(0):  
#line    6 "parallel.occ"
        {
#line    6 "parallel.occ"
          int TMP0;
#line    6 "parallel.occ"
          for (TMP0=0;TMP0<4;TMP0++)
#line    6 "parallel.occ"
          {
#line    6 "parallel.occ"
            FP->wires_55[TMP0] = &FP->wires_55_CHAN[TMP0];
#line    6 "parallel.occ"
            INITCH(FP->wires_55[TMP0]);
#line    6 "parallel.occ"
          }
#line    6 "parallel.occ"
        }
#line    9 "parallel.occ"
        FP->first_59 = &FP->first_59_CHAN;
#line    9 "parallel.occ"
        INITCH(FP->first_59);
#line    9 "parallel.occ"
        FP->second_61 = &FP->second_61_CHAN;
#line    9 "parallel.occ"
        INITCH(FP->second_61);
#line   11 "parallel.occ"
        {
#line   11 "parallel.occ"
          INT i_64;
#line   12 "parallel.occ"
          for (i_64 = 0; i_64 != 0 + 4; i_64++)
#line   12 "parallel.occ"
            {
#line   12 "parallel.occ"
              FP->_U0._S0._C3[i_64-0].i_63=i_64;
#line   12 "parallel.occ"
              STARTP(&FP->_U0._S0._T2[i_64-0],P_67,&FP->_U0._S0._C3[i_64-0],"P_67",1);
#line   12 "parallel.occ"
            }
#line   12 "parallel.occ"
          }
#line   12 "parallel.occ"
          WAITP(1);
#line   12 "parallel.occ"
        CASE(1):  
#line   12 "parallel.occ"
          {
#line   12 "parallel.occ"
            INT i_69;
#line   16 "parallel.occ"
            for (i_69 = 0; i_69 != 0 + 2; i_69++)
#line   16 "parallel.occ"
              {
#line   16 "parallel.occ"
                FP->_U0._S1._C4[i_69-0].i_68=i_69;
#line   16 "parallel.occ"
                STARTP(&FP->_U0._S1._T3[i_69-0],P_71,&FP->_U0._S1._C4[i_69-0],"P_71",1);
#line   16 "parallel.occ"
              }
#line   16 "parallel.occ"
            }
#line   16 "parallel.occ"
            WAITP(2);
#line   16 "parallel.occ"
          CASE(2):  
#line   18 "parallel.occ"
            STARTP(&FP->_U0._S2._T4,P_72,&FP->_U0._S2._C5,"P_72",1);
#line   18 "parallel.occ"
            STARTP(&FP->_U0._S2._T5,P_73,&FP->_U0._S2._C6,"P_73",1);
#line   18 "parallel.occ"
            STARTP(&FP->_U0._S2._T6,P_74,&FP->_U0._S2._C7,"P_74",1);
#line   18 "parallel.occ"
            WAITP(3);
#line   18 "parallel.occ"
          CASE(3):  
#line   35 "parallel.occ"
            ALT();
#line   35 "parallel.occ"
            ENBS(true);
#line   35 "parallel.occ"
            ENBS(true);
#line   35 "parallel.occ"
            ALTWT(4);
#line   35 "parallel.occ"
          CASE(4):  
#line   35 "parallel.occ"
            {
#line   35 "parallel.occ"
              BOOL TMP = false;
#line   35 "parallel.occ"
              TMP |= DISS(5,true);
#line   35 "parallel.occ"
              TMP |= DISS(6,true);
#line   35 "parallel.occ"
            }
#line   35 "parallel.occ"
            ALTEND();
#line   35 "parallel.occ"
          CASE(5):  
#line   37 "parallel.occ"
            GOTO(7);
#line   37 "parallel.occ"
          CASE(6):  
#line   39 "parallel.occ"
            SETERR(MSG_STOP);
#line   39 "parallel.occ"
            GOTO(7);
#line   39 "parallel.occ"
          CASE(7):  
#line   44 "parallel.occ"
            if (((((((((*((INT32*)(((BYTE*)FP->results_56)+(0*sizeof(INT32)))) == 10) && (*((INT32*)(((BYTE*)FP->results_56)+(1*sizeof(INT32)))) == 11)) && (*((INT32*)(((BYTE*)FP->results_56)+(2*sizeof(INT32)))) == 12)) && (*((INT32*)(((BYTE*)FP->results_56)+(3*sizeof(INT32)))) == 13)) && (*((INT*)(((BYTE*)FP->segments_57)+(0*sizeof(INT)))) == 0)) && (*((INT*)(((BYTE*)FP->segments_57)+(1*sizeof(INT)))) == 10)) && (*((INT*)(((BYTE*)FP->segments_57)+(2*sizeof(INT)))) == 1)) && (*((INT*)(((BYTE*)FP->segments_57)+(3*sizeof(INT)))) == 11)))
#line   44 "parallel.occ"
            {
#line   45 "parallel.occ"
              puts("ok parallel");
#line   45 "parallel.occ"
            }
#line   45 "parallel.occ"
            else
#line   46 "parallel.occ"
            if (true)
#line   46 "parallel.occ"
            {
#line   47 "parallel.occ"
              SETERR(MSG_STOP);
#line   47 "parallel.occ"
            }
#line   47 "parallel.occ"
            else
#line   47 "parallel.occ"
            {
#line   47 "parallel.occ"
              SETERR(MSG_IF);
#line   47 "parallel.occ"
            }
#line   47 "parallel.occ"
            ENDP();
#line   47 "parallel.occ"
          default: SETERR(MSG_IP);
#line   47 "parallel.occ"
        }
#line   47 "parallel.occ"
      }
#line   47 "parallel.occ"
    }


/*}}}*/
#endif
