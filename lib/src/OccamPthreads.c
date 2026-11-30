/* Included by the top-level generated C unit in Pthreads builds. */
#ifdef USE_NONBLOCKING_SOCKETS
#include <poll.h>
#endif

/*
 * The lock covers task state, parent/child counts and channel rendezvous.
 * Generated process code runs without the lock. The scheduler thread only
 * waits for completion or detects a deadlock.
 */
static pthread_mutex_t scheduler_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t scheduler_changed = PTHREAD_COND_INITIALIZER;
static pthread_attr_t worker_attributes;
static pthread_condattr_t wait_attributes;
static struct timespec timer_origin;
static int scheduler_started;
static int progress_count; /* Running tasks and tasks waiting for external events. */
static int next_task_id;

static void ThreadCheck(int error, const char *operation)
{
  if (error != 0)
  {
    fprintf(stderr, "SPOC: %s: %s\n", operation, strerror(error));
    exit(1);
  }
}

static void LockScheduler(void)
{
  ThreadCheck(pthread_mutex_lock(&scheduler_lock), "locking scheduler mutex");
}

static void UnlockScheduler(void)
{
  ThreadCheck(pthread_mutex_unlock(&scheduler_lock), "unlocking scheduler mutex");
}

static void SchedulerChanged(void)
{
  ThreadCheck(pthread_cond_signal(&scheduler_changed), "signaling scheduler");
}

static struct timespec MonotonicTime(void)
{
  struct timespec now;
  if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
    ThreadCheck(errno, "reading monotonic clock");
  return now;
}

static uint64_t ElapsedMicros(struct timespec now)
{
  int64_t secs = now.tv_sec - timer_origin.tv_sec;
  int64_t nsecs = now.tv_nsec - timer_origin.tv_nsec;
  return (uint64_t)((secs * INT64_C(1000000000) + nsecs) / 1000);
}

static unsigned TimerTick(void)
{
  return CURTASK->TaskPriority == HighPriority ? 1 : 64;
}

tTimer ReadTimer(void)
{
  return (tTimer)(ElapsedMicros(MonotonicTime()) / TimerTick());
}

/* AFTER is strict. A deadline equal to the current tick waits one more tick. */
static int TimerDeadline(tTimer when, struct timespec *deadline)
{
  struct timespec now = MonotonicTime();
  uint64_t micros = ElapsedMicros(now);
  unsigned tick = TimerTick();
  tTimer remaining = (tTimer)((uintptr_t)when - (uintptr_t)(micros / tick));
  uint64_t ticks;
  uint64_t extra_micros;

  if (remaining < 0)
    return false;

  ticks = (uint64_t)remaining;
  extra_micros = (ticks % 1000000) * tick + tick - micros % tick;
  deadline->tv_sec = now.tv_sec + (ticks / 1000000) * tick + extra_micros / 1000000;
  deadline->tv_nsec = now.tv_nsec + (extra_micros % 1000000) * 1000;
  if (deadline->tv_nsec >= 1000000000)
  {
    deadline->tv_sec++;
    deadline->tv_nsec -= 1000000000;
  }
  return true;
}

static int WaitUntil(pthread_cond_t *condition, const struct timespec *deadline)
{
#if defined(__APPLE__) || defined(_WIN32)
  struct timespec now = MonotonicTime();
  struct timespec remaining = {deadline->tv_sec - now.tv_sec,
                               deadline->tv_nsec - now.tv_nsec};
  if (remaining.tv_nsec < 0)
  {
    remaining.tv_sec--;
    remaining.tv_nsec += 1000000000;
  }
  if (remaining.tv_sec < 0)
    return ETIMEDOUT;
#ifdef _WIN32
  /* Winpthreads has a relative wait with millisecond granularity. */
  remaining.tv_nsec = ((remaining.tv_nsec + 999999) / 1000000) * 1000000;
  if (remaining.tv_nsec == 1000000000)
  {
    remaining.tv_sec++;
    remaining.tv_nsec = 0;
  }
  if (remaining.tv_sec > 86400)
    remaining = (struct timespec){86400, 0};

  int error = pthread_cond_timedwait_relative_np(condition, &scheduler_lock, &remaining);
  if (error == ETIMEDOUT)
  {
    now = MonotonicTime();
    if (now.tv_sec < deadline->tv_sec ||
        (now.tv_sec == deadline->tv_sec && now.tv_nsec < deadline->tv_nsec))
      return 0;
  }
  return error;
#else
  return pthread_cond_timedwait_relative_np(condition, &scheduler_lock, &remaining);
#endif
#else
  return pthread_cond_timedwait(condition, &scheduler_lock, deadline);
#endif
}

static int CanProgress(tTaskMode state)
{
  return state == EXEC_p || state == TWAIT_p || state == TALTING_p ||
         state == TSOCK_p;
}

/* The caller holds scheduler_lock throughout a state transition. */
static void SetTaskState(tTask *task, tTaskMode state)
{
  progress_count += CanProgress(state) - CanProgress(task->state);
  task->state = state;
  SchedulerChanged();
}

static void WakeTask(tTask *task)
{
#ifdef CHECK_INTERNALS
  if (task->state == EXEC_p || task->state == STOPPED_p)
    ThreadCheck(EINVAL, "waking a process that is not waiting");
#endif
  SetTaskState(task, EXEC_p);
  ThreadCheck(pthread_cond_signal(&task->ready), "waking process");
}

static void BlockTask(tTaskMode state, const struct timespec *deadline)
{
  tTask *task = CURTASK;
#ifdef CHECK_INTERNALS
  if (task->state != EXEC_p || state == EXEC_p)
    ThreadCheck(EINVAL, "blocking a process that is not running");
#endif
  SetTaskState(task, state);
  while (task->state != EXEC_p)
  {
    int error;
    if (deadline)
      error = WaitUntil(&task->ready, deadline);
    else
      error = pthread_cond_wait(&task->ready, &scheduler_lock);
    if (error == ETIMEDOUT)
    {
      if (task->state != EXEC_p)
        SetTaskState(task, EXEC_p);
      break;
    }
    ThreadCheck(error, "waiting for process");
  }
}

static void Init_Scheduler(void)
{
#ifdef _WIN32
  InitMultimediaTimer();
#endif
  timer_origin = MonotonicTime();
  ThreadCheck(pthread_condattr_init(&wait_attributes), "initializing condition attributes");
#if !defined(__APPLE__) && !defined(_WIN32)
  ThreadCheck(pthread_condattr_setclock(&wait_attributes, CLOCK_MONOTONIC),
              "selecting monotonic condition clock");
#endif
  ThreadCheck(pthread_attr_init(&worker_attributes), "initializing thread attributes");
  ThreadCheck(pthread_attr_setdetachstate(&worker_attributes, PTHREAD_CREATE_DETACHED),
              "selecting detached worker threads");
}

static void Scheduler(void)
{
  LockScheduler();
  scheduler_started = true;
  ThreadCheck(pthread_cond_broadcast(&scheduler_changed), "starting root processes");
  while (process_count != 0 && progress_count != 0)
    ThreadCheck(pthread_cond_wait(&scheduler_changed, &scheduler_lock), "waiting for scheduler");
  /*
   * At deadlock every remaining worker is parked. Keep the lock until exit
   * so main can report the stable process count and no frame is reused.
   */
  if (process_count == 0)
  {
    UnlockScheduler();
    ThreadCheck(pthread_attr_destroy(&worker_attributes), "destroying thread attributes");
    ThreadCheck(pthread_condattr_destroy(&wait_attributes), "destroying condition attributes");
  }
}

static void *RunProcess(void *argument)
{
  tTask *task = argument;
  tTask *parent = task->Parent;
  CURTASK = task;

  if (parent == NoTask)
  {
    LockScheduler();
    while (!scheduler_started)
      ThreadCheck(pthread_cond_wait(&scheduler_changed, &scheduler_lock), "waiting for startup");
    UnlockScheduler();
  }

  if (setjmp(STOPP_env) != 0)
  {
    /* STOP leaves a stopped process for the scheduler to report as deadlocked. */
    LockScheduler();
    BlockTask(STOPPED_p, NULL);
    UnlockScheduler();
    return NULL;
  }
  while (!task->finished)
  {
#ifdef SHOWTASKING
    fprintf(stderr, "Pthreads - Task %c%d (%s) IP=%d\n",
            task->TaskPriority == HighPriority ? 'H' : 'L', task->TaskId,
            ((tHeader *)task->FP)->ProcName, ((tHeader *)task->FP)->IP);
#endif
#ifndef NO_DEBUG
    MARK_SCHEDULE();
#endif
    task->Func(task->FP);
  }

  LockScheduler();
  ThreadCheck(pthread_cond_destroy(&task->ready), "destroying process condition");
  --process_count;
  --progress_count;
  if (parent != NoTask && --parent->Children == 0 && parent->state == WAIT_p)
    WakeTask(parent);
  SchedulerChanged();
  UnlockScheduler();
  /* A parent may reuse both the task and its frame after the unlock. */
  return NULL;
}

void Start_Process(tTask *task, tFuncPtr function, void *frame, char *name, int priority)
{
  pthread_t worker;
  tTask *parent = CURTASK;

  if (priority < 0 || priority >= NUM_PRIORITY_LEVELS)
  {
    SETERR(MSG_PRI);
    return;
  }

  task->FP = frame;
  task->Func = function;
  task->state = EXEC_p;
  task->name = name;
  task->Parent = parent;
  task->Children = 0;
  task->finished = false;
  task->AltMode = NotAlting_p;
  task->TaskPriority = parent != NoTask && parent->TaskPriority == HighPriority
                       ? HighPriority : priority;
  ((tHeader *)frame)->ProcName = name;
  ThreadCheck(pthread_cond_init(&task->ready, &wait_attributes), "initializing process condition");

  LockScheduler();
  task->TaskId = next_task_id++;
  ++process_count;
  ++progress_count;
  if (parent != NoTask)
    ++parent->Children;
  ThreadCheck(pthread_create(&worker, &worker_attributes, RunProcess, task), "starting occam process");
  UnlockScheduler();
}

void Start_Placed(tTask *task, tFuncPtr function, void *frame, char *name, int processor)
{
  (void)processor;
  SETERR("PLACED PAR is not supported in this implementation");
  Start_Process(task, function, frame, name, LowPriority);
}

void End_Process(void)
{
  CURTASK->finished = true;
}

void WaitForChildren(void)
{
  LockScheduler();
  if (CURTASK->Children != 0)
    BlockTask(WAIT_p, NULL);
  UnlockScheduler();
}

static void Rendezvous(void *destination, const void *source, long len, long peer_len)
{
  if (len < 0 || len != peer_len)
  {
    fprintf(stderr, "SPOC: channel length mismatch (%ld and %ld)\n", len, peer_len);
    exit(1);
  }
  if (len != 0)
    memcpy(destination, source, (size_t)len);
}

static void ParkOnChannel(CHAN *chan, void *data, long len, tTaskMode state)
{
  chan->Task = CURTASK;
  CURTASK->comms.io.data = data;
  CURTASK->comms.io.len = len;
  BlockTask(state, NULL);
}

static void InvalidChannel(void)
{
  fprintf(stderr, "SPOC: concurrent use of the same channel end\n");
  exit(1);
}

int ChanIn(CHAN *chan, void *data, long len)
{
  LockScheduler();
  tTask *peer = chan->Task;
  if (peer != NoTask)
  {
    if (peer->state != OUT_p)
      InvalidChannel();
    Rendezvous(data, peer->comms.io.data, len, peer->comms.io.len);
    chan->Task = NoTask;
    WakeTask(peer);
  }
  else
    ParkOnChannel(chan, data, len, IN_p);
  UnlockScheduler();
  return 0;
}

int ChanOut(CHAN *chan, void *data, long len)
{
  LockScheduler();
  tTask *peer = chan->Task;
  if (peer != NoTask && peer->state == IN_p)
  {
    Rendezvous(peer->comms.io.data, data, len, peer->comms.io.len);
    chan->Task = NoTask;
    WakeTask(peer);
  }
  else
  {
    if (peer != NoTask)
    {
      if (peer->AltMode == NotAlting_p || peer->state == OUT_p)
        InvalidChannel();
      if (peer->AltMode == Enabling_p || peer->AltMode == Waiting_p)
        peer->AltMode = Ready_p;
      if (peer->state == ALTING_p || peer->state == TALTING_p)
        WakeTask(peer);
    }
    ParkOnChannel(chan, data, len, OUT_p);
  }
  UnlockScheduler();
  return 0;
}

void AltStart(void)
{
  LockScheduler();
#ifdef CHECK_INTERNALS
  if (CURTASK->AltMode != NotAlting_p)
    ThreadCheck(EINVAL, "starting an active ALT");
#endif
  CURTASK->AltMode = Enabling_p;
  CURTASK->comms.timer.TimerMode = TimeNotSet_p;
  UnlockScheduler();
}

void EnableChannel(CHAN *chan)
{
  LockScheduler();
  if (chan->Task == NoTask)
    chan->Task = CURTASK;
  else if (chan->Task != CURTASK)
  {
    if (chan->Task->state != OUT_p)
      InvalidChannel();
    CURTASK->AltMode = Ready_p;
  }
  UnlockScheduler();
}

void EnableSkip(void)
{
  LockScheduler();
  CURTASK->AltMode = Ready_p;
  UnlockScheduler();
}

void EnableTimer(tTimer when)
{
  /* Only this worker uses its timer fields during the ALT. */
  tTask *task = CURTASK;
  if (task->comms.timer.TimerMode == TimeNotSet_p || AFTER(task->comms.timer.time, when))
  {
    task->comms.timer.TimerMode = TimeSet_p;
    task->comms.timer.time = when;
  }
}

int AltWait(void)
{
  tTask *task = CURTASK;
  LockScheduler();
  if (task->AltMode == Enabling_p)
  {
    task->AltMode = Waiting_p;
    if (task->comms.timer.TimerMode == TimeSet_p)
    {
      struct timespec deadline;
      if (TimerDeadline(task->comms.timer.time, &deadline))
        BlockTask(TALTING_p, &deadline);
    }
    else
      BlockTask(ALTING_p, NULL);
  }
  task->alt_time = ReadTimer();
  UnlockScheduler();
  return 0;
}

BOOL DisableChannel(int label, CHAN *chan)
{
  BOOL selected = false;
  LockScheduler();
  if (chan->Task == CURTASK)
    chan->Task = NoTask;
  else if (chan->Task != NoTask && CURTASK->AltMode < 0)
  {
    if (chan->Task->state != OUT_p)
      InvalidChannel();
    CURTASK->AltMode = label;
    selected = true;
  }
  UnlockScheduler();
  return selected;
}

BOOL DisableSkip(int label)
{
  BOOL selected;
  LockScheduler();
  selected = CURTASK->AltMode < 0;
  if (selected)
    CURTASK->AltMode = label;
  UnlockScheduler();
  return selected;
}

BOOL DisableTimer(int label, tTimer when)
{
  return AFTER(CURTASK->alt_time, when) && DisableSkip(label);
}

int AltFinish(void)
{
  int label;
  LockScheduler();
  label = CURTASK->AltMode;
  if (label < 0)
    ThreadCheck(EINVAL, "finishing ALT without a selected guard");
  CURTASK->AltMode = NotAlting_p;
  UnlockScheduler();
  return label;
}

void WaitOnTimer(tTimer when)
{
  struct timespec deadline;
  LockScheduler();
  if (TimerDeadline(when, &deadline))
    BlockTask(TWAIT_p, &deadline);
  UnlockScheduler();
}

void WaitSocket(int socket)
{
#ifdef USE_NONBLOCKING_SOCKETS
  struct pollfd descriptor = {socket, POLLIN, 0};
  int result;

  if (socket < 0)
    ThreadCheck(EBADF, "waiting for socket");
  LockScheduler();
  SetTaskState(CURTASK, TSOCK_p);
  UnlockScheduler();
  do
    result = poll(&descriptor, 1, -1);
  while (result < 0 && errno == EINTR);
  if (result < 0 || (descriptor.revents & POLLNVAL))
    ThreadCheck(result < 0 ? errno : EBADF, "waiting for socket");
  LockScheduler();
  SetTaskState(CURTASK, EXEC_p);
  UnlockScheduler();
#else
  (void)socket;
  fprintf(stderr, "Error - No SIGSOCKETS\n");
#endif
}

/* poll needs no signal-based socket setup. */
#ifdef USE_NONBLOCKING_SOCKETS
void EnableSocket(int socket) { (void)socket; }
void DisableSocket(int socket) { (void)socket; }
#endif
